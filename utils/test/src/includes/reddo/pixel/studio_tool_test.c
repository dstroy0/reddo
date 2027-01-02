// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_tool_test.c: the check of the strokes of the tools (studio_tool.c) with their options, their keys and their
// inks. Each part draws on a small sprite and reads the picture
#include "studio_draws.h"

// ---- freehand ----

static void perfect_checked(void)
{
    begun(3u, 3u, STUDIO_PENCIL);
    s_studio.option[STUDIO_PENCIL].pixel_perfect = 1u;
    studio_pressed(&s_studio, BUTTON_FORE, 0, 0, 0u);
    studio_moved(&s_studio, 1, 0, 0u);
    studio_moved(&s_studio, 1, 1, 0u);
    studio_released(&s_studio, 2, 1, 0u);
    rows_checked("r..\n.rr\n...\n", "a pixel-perfect line has no corner");
    begun(3u, 3u, STUDIO_PENCIL);
    studio_pressed(&s_studio, BUTTON_FORE, 0, 0, 0u);
    studio_moved(&s_studio, 1, 0, 0u);
    studio_moved(&s_studio, 1, 1, 0u);
    studio_released(&s_studio, 2, 1, 0u);
    rows_checked("rr.\n.rr\n...\n", "a plain line has its corner");
}

static void joined_checked(void)
{
    begun(4u, 1u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    dragged(BUTTON_FORE, 3, 0, 3, 0, STUDIO_MOD_SHIFT);
    rows_checked("rrrr\n", "with Shift a line goes from the end of the last stroke");
    begun(4u, 3u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    dragged(BUTTON_FORE, 3, 2, 3, 2, STUDIO_MOD_SHIFT | STUDIO_MOD_CONTROL);
    rows_checked("rr..\n..rr\n....\n", "with Ctrl too a click draws a line of even steps alone");
    dragged(BUTTON_FORE, 0, 2, 0, 2, 0u);
    studio_pressed(&s_studio, BUTTON_FORE, 1, 2, STUDIO_MOD_SHIFT | STUDIO_MOD_CONTROL);
    studio_released(&s_studio, 2, 2, STUDIO_MOD_SHIFT | STUDIO_MOD_CONTROL);
    rows_checked("rr..\n..rr\nrrr.\n", "a stroke goes on from there where the pointer moves");
}

static void dynamics_checked(void)
{
    begun(60u, 17u, STUDIO_PENCIL);
    StudioOptions *const option = &s_studio.option[STUDIO_PENCIL];
    option->brush.type = PIXEL_BRUSH_SQUARE;
    option->brush.size = 5u;
    option->dynamics = STUDIO_DYNAMIC_SIZE;
    dragged(BUTTON_FORE, 2, 8, 42, 8, 0u);
    check_that((flat_at(0u, 2, 6) == RED) && (flat_at(0u, 2, 10) == RED), "a stroke begins at the size of its brush");
    check_that((flat_at(0u, 30, 6) == 0u) && (flat_at(0u, 30, 7) == RED) && (flat_at(0u, 30, 9) == RED) &&
                   (flat_at(0u, 30, 10) == 0u),
               "a fast stroke is thinner");
    begun(9u, 5u, STUDIO_PENCIL);
    s_studio.option[STUDIO_PENCIL].brush.type = PIXEL_BRUSH_LINE;
    s_studio.option[STUDIO_PENCIL].brush.size = 5u;
    s_studio.option[STUDIO_PENCIL].dynamics = STUDIO_DYNAMIC_ANGLE;
    dragged(BUTTON_FORE, 4, 0, 4, 4, 0u);
    rows_checked("..rrrrr..\n....r....\n....r....\n....r....\n....r....\n", "a line brush turns with the stroke");
    begun(6u, 1u, STUDIO_PENCIL);
    s_studio.option[STUDIO_PENCIL].stabilizer = 1u;
    dragged(BUTTON_FORE, 0, 0, 4, 0, 0u);
    rows_checked("rrrr..\n", "a steady stroke comes after the pointer");
}

static void repeats_checked(void)
{
    begun(4u, 4u, STUDIO_PENCIL);
    studio_doc(&s_studio)->symmetry = PIXEL_SYMMETRY_Y;
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    rows_checked("rr..\n....\n....\nrr..\n", "the symmetry of the other axis draws the foot too");
    begun(4u, 4u, STUDIO_PENCIL);
    studio_doc(&s_studio)->symmetry = PIXEL_SYMMETRY_DOWN | PIXEL_SYMMETRY_UP;
    dragged(BUTTON_FORE, 1, 0, 1, 0, 0u);
    rows_checked(".r..\nr...\n...r\n..r.\n", "the two diagonals draw four pixels");
    begun(4u, 4u, STUDIO_PENCIL);
    studio_doc(&s_studio)->tiled = PIXEL_TILED_X | PIXEL_TILED_Y;
    s_studio.option[STUDIO_PENCIL].brush.type = PIXEL_BRUSH_SQUARE;
    s_studio.option[STUDIO_PENCIL].brush.size = 3u;
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    rows_checked("rr.r\nrr.r\n....\nrr.r\n", "a stroke past a side comes back at the other one");
    begun(4u, 4u, STUDIO_PENCIL);
    s_studio.option[STUDIO_PENCIL].brush.size = 4u;
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    rows_checked("rr..\nr...\n....\n....\n", "with no tiles it ends at the side, and a round brush has no corners");
}

// a brush of two pixels, red and blue
static void image_brush_taken(unsigned int tool)
{
    PixelImage *const image = pixel_image_made(2u, 1u, 0u);
    pixel_image_put(image, 0, 0, RED);
    pixel_image_put(image, 1, 0, BLUE);
    check_that(pixel_brush_imaged(&s_studio.option[tool].brush, studio_sprite(&s_studio), image),
               "two pixels become a brush");
}

static void brushes_checked(void)
{
    begun(5u, 2u, STUDIO_PENCIL);
    image_brush_taken(STUDIO_PENCIL);
    dragged(BUTTON_FORE, 1, 0, 1, 0, 0u);
    dragged(BUTTON_FORE, 4, 1, 4, 1, 0u);
    rows_checked("rb...\n...rb\n", "a brush of pixels draws its own colors");
    begun(5u, 1u, STUDIO_PENCIL);
    image_brush_taken(STUDIO_PENCIL);
    s_studio.option[STUDIO_PENCIL].brush.pattern = 1u;
    dragged(BUTTON_FORE, 0, 0, 4, 0, 0u);
    rows_checked("rbrbr\n", "a pattern stands still under the stroke");
    PixelCover cover;
    s_studio.option[STUDIO_PENCIL].brush.pattern = 0u;
    check_that(studio_brush_cover(&s_studio, &cover, 2, 0) && (cover.box.x == 1) && (cover.box.width == 2) &&
                   (pixel_image_at(cover.paint, 2, 0, 0u) == BLUE),
               "the preview of the brush has its pixels");
    pixel_cover_free(&cover);
    // the pixels of the brush change into places of the palette of an indexed sprite
    PixelSprite *const sprite = sprite_begun(3u, 1u, PIXEL_INDEXED, STUDIO_PENCIL);
    sprite->palette[3] = RED;
    sprite->palette[4] = BLUE;
    PixelSprite *const colors = pixel_sprite_plain(2u, 1u, PIXEL_RGB, 1u);
    PixelImage *const image = pixel_image_made(2u, 1u, BLUE);
    pixel_image_put(image, 0, 0, RED);
    (void)pixel_brush_imaged(&s_studio.option[STUDIO_PENCIL].brush, colors, image);
    pixel_sprite_free(colors);
    dragged(BUTTON_FORE, 1, 0, 1, 0, 0u);
    rows_checked("rb.\n", "a brush of colors draws on a sprite with a palette");
}

// ---- the spray, the blur and the jumble ----

static void spray_checked(void)
{
    begun(21u, 21u, STUDIO_SPRAY);
    s_studio.option[STUDIO_SPRAY].spray_width = 8u;
    dragged(BUTTON_FORE, 10, 10, 10, 10, 0u);
    const PixelCel cel = pixel_cel(studio_sprite(&s_studio), 0u, 0u);
    unsigned int inside = 0u;
    unsigned int outside = 0u;
    for (int y = 0; y < 21; y += 1)
    {
        for (int x = 0; x < 21; x += 1)
        {
            const int far = ((x - 10) * (x - 10)) + ((y - 10) * (y - 10));
            const int put = pixel_image_at(cel.image, x - cel.x, y - cel.y, 0u) != 0u;
            inside += (put && (far <= 25)) ? 1u : 0u;
            outside += (put && (far > 25)) ? 1u : 0u;
        }
    }
    check_that((inside > 1u) && (outside == 0u), "the spray puts some pixels, and each inside its width");
}

static void blur_checked(void)
{
    begun(3u, 3u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 1, 1, 1, 1, 0u);
    s_studio.tool = STUDIO_BLUR;
    s_studio.option[STUDIO_BLUR].brush.type = PIXEL_BRUSH_SQUARE;
    s_studio.option[STUDIO_BLUR].brush.size = 3u;
    studio_pressed(&s_studio, BUTTON_FORE, 1, 1, 0u);
    studio_released(&s_studio, 1, 1, 0u);
    // the red pixel shares its alpha with the 9, the 6 or the 4 pixels round a place
    check_that((flat_at(0u, 1, 1) == 0x1cff0000u) && (flat_at(0u, 1, 0) == 0x2aff0000u) &&
                   (flat_at(0u, 0, 0) == 0x3fff0000u),
               "the blur takes the mean of the pixels round each pixel");
    begun(3u, 3u, STUDIO_BLUR);
    dragged(BUTTON_FORE, 0, 0, 2, 2, 0u);
    rows_checked("...\n...\n...\n", "the blur of empty pixels is empty");
}

static void jumble_checked(void)
{
    begun(6u, 6u, STUDIO_RECTANGLE_FILLED);
    dragged(BUTTON_FORE, 0, 0, 2, 5, 0u);
    dragged(BUTTON_BACK, 3, 0, 5, 5, 0u);
    s_studio.tool = STUDIO_JUMBLE;
    dragged(BUTTON_FORE, 1, 1, 4, 4, 0u);
    unsigned int changed = 0u;
    unsigned int other = 0u;
    for (int at = 0; at < 36; at += 1)
    {
        const Color color = flat_at(0u, at % 6, at / 6);
        const Color before = ((at % 6) < 3) ? RED : BLUE;
        changed += (color != before) ? 1u : 0u;
        other += ((color != RED) && (color != BLUE)) ? 1u : 0u;
    }
    check_that((changed != 0u) && (other == 0u), "the jumble moves pixels and makes no new color");
}

// ---- the gradient ----

static void gradient_drawn(int from_x, int to_x, unsigned int kind, unsigned int dither, unsigned int button)
{
    begun(5u, 1u, STUDIO_GRADIENT);
    s_studio.option[STUDIO_GRADIENT].gradient = kind;
    s_studio.option[STUDIO_GRADIENT].dither = dither;
    dragged(button, from_x, 0, to_x, 0, 0u);
}

static void gradient_checked(void)
{
    gradient_drawn(0, 4, PIXEL_GRADIENT_LINEAR, PIXEL_DITHER_NONE, BUTTON_FORE);
    check_that((flat_at(0u, 0, 0) == RED) && (flat_at(0u, 2, 0) == 0xff800080u) && (flat_at(0u, 4, 0) == BLUE),
               "a gradient goes from one color to the other");
    gradient_drawn(0, 4, PIXEL_GRADIENT_LINEAR, PIXEL_DITHER_BAYER2, BUTTON_FORE);
    rows_checked("rrbbb\n", "a dither has the two colors alone");
    gradient_drawn(0, 4, PIXEL_GRADIENT_LINEAR, PIXEL_DITHER_BAYER2, BUTTON_BACK);
    rows_checked("bbrrr\n", "the right button turns the gradient round");
    gradient_drawn(2, 4, PIXEL_GRADIENT_LINEAR, PIXEL_DITHER_BAYER2, BUTTON_FORE);
    rows_checked("rrrrb\n", "before its start a linear gradient has the first color");
    gradient_drawn(2, 4, PIXEL_GRADIENT_RADIAL, PIXEL_DITHER_BAYER2, BUTTON_FORE);
    rows_checked("brrrb\n", "a radial gradient goes out from its start");
    gradient_drawn(2, 2, PIXEL_GRADIENT_LINEAR, PIXEL_DITHER_NONE, BUTTON_FORE);
    rows_checked("bbbbb\n", "a gradient of no length has the last color");
}

// ---- the shapes ----

static void curve_checked(void)
{
    begun(7u, 5u, STUDIO_CURVE);
    dragged(BUTTON_FORE, 0, 0, 6, 0, 0u);
    clicked(2, 0);
    clicked(4, 0);
    rows_checked("rrrrrrr\n.......\n.......\n.......\n.......\n", "a curve with its points on the line is a line");
    begun(7u, 5u, STUDIO_CURVE);
    dragged(BUTTON_FORE, 0, 0, 6, 0, 0u);
    clicked(0, 4);
    check_that(s_studio.stroke.active != 0u, "a curve waits for its second point");
    clicked(6, 4);
    check_that((s_studio.stroke.active == 0u) && (flat_at(0u, 0, 0) == RED) && (flat_at(0u, 6, 0) == RED) &&
                   (flat_at(0u, 3, 3) == RED) && (flat_at(0u, 3, 0) == 0u),
               "the two points bend the curve");
}

static void polygon_checked(unsigned int tool)
{
    begun(5u, 5u, tool);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    clicked(4, 0);
    clicked(4, 4);
    clicked(4, 4);
}

static void free_shapes_checked(void)
{
    static const char s_filled[] = "rrrrr\n.rrrr\n..rrr\n...rr\n....r\n";
    static const char s_masked[] = "#####\n.####\n..###\n...##\n....#\n";
    begun(5u, 5u, STUDIO_LASSO);
    studio_pressed(&s_studio, BUTTON_FORE, 0, 0, 0u);
    studio_moved(&s_studio, 4, 0, 0u);
    studio_moved(&s_studio, 4, 0, 0u);
    studio_released(&s_studio, 4, 4, 0u);
    mask_checked(s_masked, "the lasso selects what it goes round");
    polygon_checked(STUDIO_LASSO_POLYGON);
    mask_checked(s_masked, "two clicks at one place end a polygonal lasso");
    polygon_checked(STUDIO_POLYGON);
    rows_checked(s_filled, "two clicks at one place end a polygon");
    begun(5u, 5u, STUDIO_POLYGON);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    clicked(4, 0);
    clicked(4, 4);
    clicked(0, 1);
    check_that(s_studio.stroke.active == 0u, "a click near the first point ends a polygon");
    rows_checked(s_filled, "the last click adds no point");
    begun(5u, 5u, STUDIO_CONTOUR);
    studio_pressed(&s_studio, BUTTON_FORE, 0, 0, 0u);
    studio_moved(&s_studio, 4, 0, 0u);
    studio_released(&s_studio, 4, 4, 0u);
    rows_checked(s_filled, "the contour fills what it goes round");
    begun(5u, 5u, STUDIO_CONTOUR);
    s_studio.option[STUDIO_CONTOUR].brush.size = 3u;
    s_studio.option[STUDIO_CONTOUR].brush.type = PIXEL_BRUSH_SQUARE;
    studio_pressed(&s_studio, BUTTON_FORE, 1, 2, 0u);
    studio_released(&s_studio, 3, 2, 0u);
    rows_checked(".....\nrrrrr\nrrrrr\nrrrrr\n.....\n", "a large brush goes along its side");
}

static void boxes_checked(void)
{
    begun(5u, 4u, STUDIO_RECTANGLE_FILLED);
    dragged(BUTTON_FORE, 0, 0, 3, 1, STUDIO_MOD_SHIFT);
    rows_checked("rrrr.\nrrrr.\nrrrr.\nrrrr.\n", "with Shift a rectangle has equal sides");
    begun(5u, 4u, STUDIO_RECTANGLE_FILLED);
    dragged(BUTTON_FORE, 3, 3, 1, 2, STUDIO_MOD_SHIFT);
    rows_checked(".....\n.rrr.\n.rrr.\n.rrr.\n", "and toward the left top too");
    begun(5u, 5u, STUDIO_RECTANGLE);
    dragged(BUTTON_FORE, 2, 2, 3, 3, STUDIO_MOD_CONTROL);
    rows_checked(".....\n.rrr.\n.r.r.\n.rrr.\n.....\n", "with Ctrl it grows from its middle");
    begun(5u, 4u, STUDIO_RECTANGLE_FILLED);
    studio_pressed(&s_studio, BUTTON_FORE, 0, 0, 0u);
    studio_moved(&s_studio, 1, 1, 0u);
    studio_moved(&s_studio, 3, 2, STUDIO_MOD_SPACE);
    studio_released(&s_studio, 3, 2, 0u);
    rows_checked(".....\n..rr.\n..rr.\n.....\n", "with Space the whole rectangle moves");
    begun(6u, 6u, STUDIO_RECTANGLE_FILLED);
    s_studio.option[STUDIO_RECTANGLE_FILLED].radius = 2u;
    dragged(BUTTON_FORE, 0, 0, 5, 5, 0u);
    rows_checked(".rrrr.\nrrrrrr\nrrrrrr\nrrrrrr\nrrrrrr\n.rrrr.\n", "a radius cuts the corners");
    begun(6u, 6u, STUDIO_RECTANGLE);
    s_studio.option[STUDIO_RECTANGLE].radius = 2u;
    dragged(BUTTON_FORE, 0, 0, 5, 5, 0u);
    rows_checked(".rrrr.\nr....r\nr....r\nr....r\nr....r\n.rrrr.\n", "and those of the sides alone");
    begun(6u, 4u, STUDIO_RECTANGLE_FILLED);
    studio_sprite(&s_studio)->grid = (Rect){0, 0, 2, 2};
    s_studio.show |= STUDIO_SHOW_SNAP;
    dragged(BUTTON_FORE, 3, 2, 1, 1, 0u);
    s_studio.show &= ~STUDIO_SHOW_SNAP;
    rows_checked("rrrr..\nrrrr..\nrrrr..\nrrrr..\n", "a box that snaps has whole cells of the grid");
}

// a box of 5 by 1 turned by a quarter with Alt
static void turned_checked(unsigned int tool, const char *what)
{
    begun(9u, 7u, tool);
    studio_pressed(&s_studio, BUTTON_FORE, 2, 3, 0u);
    studio_moved(&s_studio, 6, 3, 0u);
    studio_moved(&s_studio, 4, 5, STUDIO_MOD_ALT);
    studio_released(&s_studio, 4, 5, STUDIO_MOD_ALT);
    rows_checked(".........\n....r....\n....r....\n....r....\n....r....\n....r....\n.........\n", what);
}

static void held_lines_checked(void)
{
    begun(4u, 3u, STUDIO_LINE);
    dragged(BUTTON_FORE, 0, 0, 3, 2, STUDIO_MOD_SHIFT);
    rows_checked("rr..\n..rr\n....\n", "with Shift a line has even steps");
    begun(4u, 4u, STUDIO_LINE);
    dragged(BUTTON_FORE, 3, 3, 0, 1, STUDIO_MOD_SHIFT);
    rows_checked("....\n....\nrr..\n..rr\n", "and toward the left top too");
    begun(3u, 4u, STUDIO_LINE);
    dragged(BUTTON_FORE, 1, 0, 1, 3, STUDIO_MOD_SHIFT);
    rows_checked(".r.\n.r.\n.r.\n.r.\n", "a line down stays straight");
    begun(4u, 2u, STUDIO_LINE);
    studio_pressed(&s_studio, BUTTON_FORE, 0, 0, 0u);
    studio_moved(&s_studio, 3, 0, 0u);
    studio_stroke_dropped(&s_studio);
    studio_released(&s_studio, 3, 0, 0u);
    rows_checked("....\n....\n", "a stroke that goes away draws nothing");
    check_that(studio_doc(&s_studio)->count == 1u, "and the history has no state for it");
}

// ---- the fills and the selection ----

static void floods_checked(void)
{
    begun(4u, 3u, STUDIO_LINE);
    dragged(BUTTON_FORE, 1, 0, 1, 1, 0u);
    dragged(BUTTON_FORE, 0, 2, 0, 2, 0u);
    s_studio.tool = STUDIO_BUCKET;
    dragged(BUTTON_BACK, 0, 0, 0, 0, 0u);
    rows_checked("br..\nbr..\nr...\n", "a fill stops at a corner");
    (void)studio_walked(&s_studio, -1);
    s_studio.option[STUDIO_BUCKET].diagonal = 1u;
    dragged(BUTTON_BACK, 0, 0, 0, 0, 0u);
    rows_checked("brbb\nbrbb\nrbbb\n", "a fill that goes diagonal passes it");
    (void)studio_walked(&s_studio, -1);
    s_studio.option[STUDIO_BUCKET].contiguous = 0u;
    dragged(BUTTON_BACK, 1, 0, 1, 0, 0u);
    rows_checked(".b..\n.b..\nb...\n", "a fill of a color takes each of its pixels");
    begun(6u, 2u, STUDIO_BUCKET);
    studio_sprite(&s_studio)->grid = (Rect){0, 0, 2, 2};
    s_studio.option[STUDIO_BUCKET].stop_grid = 1u;
    dragged(BUTTON_FORE, 3, 0, 3, 0, 0u);
    rows_checked("..rr..\n..rr..\n", "a fill stops at the grid");
    s_studio.option[STUDIO_BUCKET].contiguous = 0u;
    dragged(BUTTON_BACK, 4, 1, 4, 1, 0u);
    rows_checked("..rrbb\n..rrbb\n", "and so does a fill of a color");
    dragged(BUTTON_BACK, -1, 0, -1, 0, 0u);
    dragged(BUTTON_BACK, 0, 2, 0, 2, 0u);
    rows_checked("..rrbb\n..rrbb\n", "a press past the sides fills nothing");
    begun(3u, 1u, STUDIO_PENCIL);
    s_studio.fore = 0xfff00000u;
    dragged(BUTTON_FORE, 1, 0, 1, 0, 0u);
    s_studio.fore = RED;
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    s_studio.tool = STUDIO_BUCKET;
    s_studio.option[STUDIO_BUCKET].tolerance = 14u;
    dragged(BUTTON_BACK, 0, 0, 0, 0, 0u);
    rows_checked("b?.\n", "a color past the tolerance stays");
    (void)studio_walked(&s_studio, -1);
    s_studio.option[STUDIO_BUCKET].tolerance = 15u;
    dragged(BUTTON_BACK, 0, 0, 0, 0, 0u);
    rows_checked("bb.\n", "a near color fills too");
}

// a fill on an empty layer over one with a line in the middle
static void refer_checked(void)
{
    begun(5u, 1u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 2, 0, 2, 0, 0u);
    check_that(pixel_layers_opened(studio_edit(&s_studio, STUDIO_EDIT_OPEN), 1u, 1u), "a layer over the first one");
    studio_doc(&s_studio)->layer = 1u;
    s_studio.tool = STUDIO_BUCKET;
    s_studio.option[STUDIO_BUCKET].refer_all = 1u;
    dragged(BUTTON_BACK, 0, 0, 0, 0, 0u);
    rows_checked("bbr..\n", "a fill that looks at each layer stops at the pixels of another");
    (void)studio_walked(&s_studio, -1);
    s_studio.option[STUDIO_BUCKET].refer_all = 0u;
    dragged(BUTTON_BACK, 0, 0, 0, 0, 0u);
    rows_checked("bbbbb\n", "a fill of its own layer does not");
}

static void selects_checked(void)
{
    begun(4u, 1u, STUDIO_MARQUEE);
    dragged(BUTTON_FORE, 0, 0, 2, 0, 0u);
    dragged(BUTTON_FORE, 2, 0, 3, 0, STUDIO_MOD_SHIFT | STUDIO_MOD_CONTROL);
    mask_checked("..#.\n", "with Shift and Ctrl two selections meet");
    dragged(BUTTON_FORE, 0, 0, 3, 0, 0u);
    dragged(BUTTON_BACK, 1, 0, 2, 0, 0u);
    mask_checked("#..#\n", "the right button takes a box out");
    s_studio.option[STUDIO_MARQUEE].select_how = PIXEL_SELECT_ADD;
    dragged(BUTTON_FORE, 1, 0, 1, 0, 0u);
    mask_checked("##.#\n", "the option of the tool adds a box, and one of a pixel too");
    begun(5u, 5u, STUDIO_MARQUEE_ELLIPSE);
    dragged(BUTTON_FORE, 0, 0, 4, 4, 0u);
    mask_checked(".###.\n#####\n#####\n#####\n.###.\n", "the elliptical marquee selects a circle");
    const unsigned int states = studio_doc(&s_studio)->count;
    dragged(BUTTON_FORE, 2, 2, 2, 2, 0u);
    dragged(BUTTON_FORE, 2, 2, 2, 2, 0u);
    check_that(studio_doc(&s_studio)->count == (states + 1u), "a click with no selection makes no state");
    // the keys that chose how a selection joins hold its shape after the user lets go of them
    begun(5u, 5u, STUDIO_MARQUEE);
    studio_pressed(&s_studio, BUTTON_FORE, 0, 0, STUDIO_MOD_SHIFT);
    studio_moved(&s_studio, 1, 0, 0u);
    studio_released(&s_studio, 1, 0, STUDIO_MOD_SHIFT);
    mask_checked("##...\n##...\n.....\n.....\n.....\n", "Shift pressed again makes the selection a square");
}

// ---- the eyedropper, the move and the slices ----

static void eyedropper_checked(void)
{
    begun(3u, 1u, STUDIO_PENCIL);
    dragged(BUTTON_BACK, 1, 0, 1, 0, 0u);
    s_studio.tool = STUDIO_EYEDROPPER;
    s_studio.option[STUDIO_EYEDROPPER].sample_all = 0u;
    dragged(BUTTON_FORE, 1, 0, 1, 0, 0u);
    check_that(s_studio.fore == BLUE, "the eyedropper takes the color of its layer");
    s_studio.fore = RED;
    dragged(BUTTON_FORE, 3, 0, 1, 5, 0u);
    dragged(BUTTON_FORE, -1, 0, 1, -1, 0u);
    check_that(s_studio.fore == RED, "a place past the sides has no color to take");
}

static void move_checked(void)
{
    begun(5u, 3u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    s_studio.tool = STUDIO_MOVE;
    dragged(BUTTON_FORE, 1, 1, 3, 2, 0u);
    rows_checked(".....\n..r..\n.....\n", "the move tool moves the cel");
    dragged(BUTTON_FORE, 0, 0, 2, 1, STUDIO_MOD_SHIFT);
    rows_checked(".....\n....r\n.....\n", "with Shift it moves along one axis");
    dragged(BUTTON_FORE, 0, 0, 0, 1, STUDIO_MOD_SHIFT);
    rows_checked(".....\n.....\n....r\n", "and along the other");
    const unsigned int states = studio_doc(&s_studio)->count;
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    check_that(studio_doc(&s_studio)->count == states, "a click with the move tool makes no state");
    PixelSprite *const sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    (void)pixel_layers_opened(sprite, 1u, 1u);
    studio_doc(&s_studio)->layer = 1u;
    s_studio.tool = STUDIO_PENCIL;
    dragged(BUTTON_BACK, 0, 0, 0, 0, 0u);
    s_studio.tool = STUDIO_MOVE;
    dragged(BUTTON_FORE, 4, 2, 3, 2, STUDIO_MOD_CONTROL);
    check_that(studio_doc(&s_studio)->layer == 0u, "with Ctrl it takes the layer under the pointer");
    rows_checked("b....\n.....\n...r.\n", "and moves that one alone");
    dragged(BUTTON_FORE, 2, 1, 2, 1, STUDIO_MOD_CONTROL);
    check_that(studio_doc(&s_studio)->layer == 0u, "an empty place leaves the active layer");
    pixel_layer_flagged(studio_sprite(&s_studio), 0u, PIXEL_LOCK_MOVE, 0u);
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    rows_checked("b....\n.....\n...r.\n", "a layer that does not move stays");
    studio_pressed(&s_studio, BUTTON_FORE, 0, 0, 0u);
    studio_moved(&s_studio, 1, 1, 0u);
    const unsigned int held = studio_doc(&s_studio)->count;
    studio_stroke_dropped(&s_studio);
    check_that(studio_doc(&s_studio)->count == (held - 1u), "a move that goes away takes its state with it");
}

static Rect slice_box(unsigned int at)
{
    return pixel_slice(studio_sprite(&s_studio), at).box;
}

static int rect_is(Rect rect, int x, int y, int width, int height)
{
    return (rect.x == x) && (rect.y == y) && (rect.width == width) && (rect.height == height);
}

static void slice_checked(void)
{
    begun(20u, 20u, STUDIO_SLICE);
    dragged(BUTTON_FORE, 1, 1, 4, 3, 0u);
    check_that((studio_sprite(&s_studio)->slices == 1u) && rect_is(slice_box(0u), 1, 1, 4, 3),
               "a drag of the slice tool makes a slice");
    dragged(BUTTON_FORE, 10, 10, 10, 10, 0u);
    check_that(studio_sprite(&s_studio)->slices == 1u, "a click beside it makes none");
    dragged(BUTTON_FORE, 2, 2, 3, 4, 0u);
    check_that(rect_is(slice_box(0u), 2, 3, 4, 3), "a drag inside a small slice moves it");
    dragged(BUTTON_FORE, 8, 8, 15, 15, 0u);
    check_that((studio_slice_at(studio_sprite(&s_studio), 0u, 12, 12) == 1u) &&
                   (studio_slice_at(studio_sprite(&s_studio), 0u, 0, 0) == PIXEL_NONE),
               "a slice is found by a place inside it");
    dragged(BUTTON_FORE, 15, 12, 17, 12, 0u);
    check_that(rect_is(slice_box(1u), 8, 8, 10, 8), "its right side moves alone");
    dragged(BUTTON_FORE, 8, 12, 10, 12, 0u);
    check_that(rect_is(slice_box(1u), 10, 8, 8, 8), "and its left side");
    dragged(BUTTON_FORE, 13, 8, 13, 6, 0u);
    check_that(rect_is(slice_box(1u), 10, 6, 8, 10), "and its top");
    dragged(BUTTON_FORE, 13, 15, 13, 11, 0u);
    check_that(rect_is(slice_box(1u), 10, 6, 8, 6), "and its foot");
    dragged(BUTTON_FORE, 17, 9, 0, 9, 0u);
    check_that(rect_is(slice_box(1u), 10, 6, 1, 6), "a side does not go past the other one");
}

// ---- the inks ----

// a red pixel under a stroke of blue with the ink `ink` at the opacity `opacity`, and the pixel beside it
static void ink_drawn(unsigned int ink, unsigned int opacity, Color fore)
{
    begun(2u, 1u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    s_studio.fore = fore;
    s_studio.option[STUDIO_PENCIL].ink = ink;
    s_studio.option[STUDIO_PENCIL].opacity = opacity;
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
}

static void inks_checked(void)
{
    const Color half = 0x800000ffu;
    ink_drawn(PIXEL_INK_SIMPLE, 255u, half);
    check_that((flat_at(0u, 0, 0) == pixel_over(RED, half, 0u, 255u)) && (flat_at(0u, 1, 0) == half),
               "the simple ink lays a clear color over the picture");
    ink_drawn(PIXEL_INK_ALPHA, 128u, BLUE);
    check_that(flat_at(0u, 0, 0) == pixel_over(RED, BLUE, 0u, 128u), "the opacity makes a stroke clearer");
    ink_drawn(PIXEL_INK_COPY, 255u, half);
    check_that((flat_at(0u, 0, 0) == half) && (flat_at(0u, 1, 0) == half), "the copy ink puts its color and its alpha");
    ink_drawn(PIXEL_INK_LOCK, 255u, BLUE);
    rows_checked("b.\n", "the lock of the alpha draws on pixels alone");
    ink_drawn(PIXEL_INK_SIMPLE, 255u, 0u);
    rows_checked("..\n", "a color with no alpha erases");
    begun(3u, 1u, STUDIO_PENCIL);
    PixelSprite *const sprite = studio_sprite(&s_studio);
    sprite->palette[4] = BLUE;
    sprite->palette[5] = RED;
    sprite->palette[6] = GREEN;
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    s_studio.option[STUDIO_PENCIL].ink = PIXEL_INK_SHADE;
    s_studio.color_from = 4u;
    s_studio.color_to = 6u;
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    dragged(BUTTON_BACK, 1, 0, 2, 0, 0u);
    rows_checked("gb.\n", "the shade goes up and down in the selected colors");
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    rows_checked("gb.\n", "it stays at the last one");
    s_studio.color_from = PIXEL_NONE;
    s_studio.color_to = PIXEL_NONE;
}

static void eraser_checked(void)
{
    begun(4u, 1u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    s_studio.fore = GREEN;
    dragged(BUTTON_FORE, 2, 0, 2, 0, 0u);
    s_studio.tool = STUDIO_ERASER;
    s_studio.option[STUDIO_ERASER].brush.size = 1u;
    dragged(BUTTON_BACK, 0, 0, 3, 0, 0u);
    rows_checked("rrb.\n", "the right button of the eraser changes one color into the other");
    s_studio.option[STUDIO_ERASER].opacity = 128u;
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    check_that(flat_at(0u, 0, 0) == 0x7fff0000u, "an eraser of half the opacity leaves half of the alpha");
    PixelSprite *const sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    pixel_layer_flagged(sprite, 0u, PIXEL_BACKGROUND, 0u);
    dragged(BUTTON_FORE, 1, 0, 1, 0, 0u);
    check_that(flat_at(0u, 1, 0) == BLUE, "on a background it puts the color of the background");
}

// ---- a stroke of tiles ----

static void tiles_checked(void)
{
    begun(6u, 2u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 1, 1, 0u);
    dragged(BUTTON_BACK, 2, 0, 3, 0, 0u);
    check_that(pixel_layer_tiled(studio_edit(&s_studio, STUDIO_EDIT_OPEN), 0u, 2u, 2u), "a layer of three tiles");
    StudioDoc *const doc = studio_doc(&s_studio);
    doc->tile_edit = 1u;
    s_studio.tool = STUDIO_EYEDROPPER;
    dragged(BUTTON_FORE, 3, 1, 3, 1, 0u);
    check_that(doc->tile == 2u, "the eyedropper takes a tile");
    s_studio.tool = STUDIO_PENCIL;
    dragged(BUTTON_FORE, 5, 1, 5, 1, 0u);
    rows_checked("r.bbbb\n.r....\n", "the pencil puts a whole tile");
    s_studio.tool = STUDIO_ERASER;
    dragged(BUTTON_FORE, 2, 0, 2, 0, 0u);
    rows_checked("r...bb\n.r....\n", "the eraser takes one away");
    s_studio.tool = STUDIO_RECTANGLE_FILLED;
    doc->tile = 1u;
    dragged(BUTTON_FORE, 1, 0, 2, 1, 0u);
    rows_checked("r.r.bb\n.r.r..\n", "a rectangle counts tiles");
    s_studio.tool = STUDIO_BUCKET;
    doc->tile = 2u;
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    rows_checked("bbbbbb\n......\n", "a fill of tiles takes those that are equal");
    s_studio.tool = STUDIO_MOVE;
    dragged(BUTTON_FORE, 0, 0, 3, 0, 0u);
    rows_checked("..bbbb\n......\n", "a tilemap moves by whole tiles");
}

// ---- the presses that draw nothing ----

static void refusals_checked(void)
{
    begun(2u, 1u, STUDIO_ZOOM);
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    s_studio.tool = STUDIO_HAND;
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    s_studio.tool = STUDIO_TEXT;
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    check_that((studio_doc(&s_studio)->count == 1u) && (s_studio.stroke.active == 0u),
               "the zoom, the hand and the text draw no stroke");
    PixelSprite *const sprite = studio_sprite(&s_studio);
    s_studio.tool = STUDIO_PENCIL;
    pixel_layer_flagged(sprite, 0u, 0u, PIXEL_EDITABLE);
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    refusal_checked(STUDIO_SAY_LAYER_LOCKED, "a locked layer takes no stroke");
    PixelLayer group = pixel_layer(sprite, 0u);
    group.type = PIXEL_LAYER_GROUP;
    pixel_layer_put(sprite, 0u, &group);
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    refusal_checked(STUDIO_SAY_LAYER_GROUP, "a group takes none");
    pixel_layers_closed(sprite, 0u, 1u);
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    refusal_checked(STUDIO_SAY_LAYER_NONE, "and a sprite with no layer takes none");
    studio_closed(&s_studio, 0u);
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    studio_stroke_ended(&s_studio);
    PixelCover cover = {0};
    check_that((s_studio.stroke.active == 0u) && !studio_brush_cover(&s_studio, &cover, 0, 0),
               "a press with no open sprite does nothing");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    perfect_checked();
    joined_checked();
    dynamics_checked();
    repeats_checked();
    brushes_checked();
    spray_checked();
    blur_checked();
    jumble_checked();
    gradient_checked();
    curve_checked();
    free_shapes_checked();
    boxes_checked();
    turned_checked(STUDIO_RECTANGLE_FILLED, "with Alt a filled rectangle turns");
    turned_checked(STUDIO_RECTANGLE, "and so do the sides of one");
    turned_checked(STUDIO_ELLIPSE_FILLED, "and a filled ellipse");
    turned_checked(STUDIO_ELLIPSE, "and the sides of an ellipse");
    held_lines_checked();
    floods_checked();
    refer_checked();
    selects_checked();
    eyedropper_checked();
    move_checked();
    slice_checked();
    inks_checked();
    eraser_checked();
    tiles_checked();
    refusals_checked();
    studio_ended(&s_studio);
    return check_ended();
}
