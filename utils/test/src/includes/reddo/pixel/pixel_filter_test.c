// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_filter_test.c: the check of the filters (pixel_filter.c) and of the changes of a selection (pixel_select.c)
#include "studio_draws.h"

#define RED_GREEN_BLUE (PIXEL_CHANNEL_RED | PIXEL_CHANNEL_GREEN | PIXEL_CHANNEL_BLUE)
#define EACH_CHANNEL (RED_GREEN_BLUE | PIXEL_CHANNEL_ALPHA)
// the matrix of an outline with the four pixels beside a pixel
#define BESIDE 0xaau

// the canvas that the filter of a part reads
static PixelImage *s_from;

// a filter on a canvas of its own. filter_ended gives both images back
static PixelFilter filter_of(const PixelSprite *sprite, unsigned int channels)
{
    s_from = pixel_cel_canvas_kept(sprite, 0u, 0u);
    return (PixelFilter){.sprite = sprite, .from = s_from, .to = pixel_image_copied(s_from), .channels = channels};
}

static void filter_ended(const PixelFilter *filter)
{
    pixel_image_free(s_from);
    pixel_image_free(filter->to);
}

static int filtered(const PixelFilter *filter, int x, Color color)
{
    return pixel_image_at(filter->to, x, 0, 1u) == color;
}

// a sprite of one row with the colors `colors`
static PixelSprite *row_begun(const Color *colors, unsigned int count)
{
    PixelSprite *const sprite = sprite_begun(count, 1u, PIXEL_RGB, STUDIO_PENCIL);
    PixelImage *const image = pixel_image_made(count, 1u, 0u);
    pixel_image_row_put(image, 0u, 0u, count, colors);
    pixel_cel_put(sprite, 0u, 0u, image, 0, 0);
    return sprite;
}

static void invert_checked(void)
{
    const Color colors[3] = {RED, 0u, 0x80102030u};
    PixelSprite *const sprite = row_begun(colors, 3u);
    PixelFilter filter = filter_of(sprite, RED_GREEN_BLUE);
    pixel_filter_inverted(&filter);
    check_that(filtered(&filter, 0, 0xff00ffffu) && filtered(&filter, 1, 0u) && filtered(&filter, 2, 0x80efdfcfu),
               "an inverse changes each color and leaves the alpha");
    filter_ended(&filter);
    filter = filter_of(sprite, PIXEL_CHANNEL_RED);
    pixel_filter_inverted(&filter);
    check_that(filtered(&filter, 0, 0xff000000u) && filtered(&filter, 2, 0x80ef2030u), "a filter of one channel");
    filter_ended(&filter);
    filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_inverted(&filter);
    check_that(filtered(&filter, 0, 0u) && filtered(&filter, 1, 0xffffffffu), "with the alpha an empty pixel fills");
    filter_ended(&filter);
    PixelImage *const mask = pixel_image_made(3u, 1u, 0u);
    pixel_image_put(mask, 2, 0, 1u);
    pixel_select_put(sprite, mask);
    filter = filter_of(sprite, RED_GREEN_BLUE);
    pixel_filter_inverted(&filter);
    check_that(filtered(&filter, 0, RED) && filtered(&filter, 2, 0x80efdfcfu), "a filter stays inside the selection");
    filter_ended(&filter);
}

static void bright_checked(void)
{
    const Color colors[4] = {0xff000000u, 0xff7f7f7fu, 0xff808080u, 0u};
    PixelSprite *const sprite = row_begun(colors, 4u);
    PixelFilter filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_bright(&filter, 100, 0);
    check_that(filtered(&filter, 0, 0xffffffffu) && filtered(&filter, 3, 0u), "the most brightness makes black white");
    filter_ended(&filter);
    filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_bright(&filter, 0, 100);
    check_that(filtered(&filter, 0, 0xff000000u) && filtered(&filter, 1, 0xff000000u) &&
                   filtered(&filter, 2, 0xffffffffu),
               "the most contrast has black and white alone");
    filter_ended(&filter);
    filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_bright(&filter, 0, -100);
    check_that(filtered(&filter, 0, 0xff808080u) && filtered(&filter, 2, 0xff808080u),
               "the least contrast has one gray");
    filter_ended(&filter);
}

static void hue_drawn(PixelSprite *sprite, const int *numbers, unsigned int value, Color required, const char *what)
{
    const PixelFilter filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_hue(&filter, numbers[0], numbers[1], numbers[2], numbers[3], value);
    check_that(filtered(&filter, 0, required) && filtered(&filter, 1, 0u), what);
    filter_ended(&filter);
}

static void hue_checked(void)
{
    const Color colors[2] = {RED, 0u};
    PixelSprite *const sprite = row_begun(colors, 2u);
    hue_drawn(sprite, (const int[4]){120, 0, 0, 0}, 0u, GREEN, "a third of a turn of the hue makes red green");
    hue_drawn(sprite, (const int[4]){-120, 0, 0, 0}, 1u, BLUE, "and the other way blue");
    hue_drawn(sprite, (const int[4]){0, -100, 0, 0}, 0u, 0xff808080u, "a red with no saturation is gray by HSL");
    hue_drawn(sprite, (const int[4]){0, -100, 0, 0}, 1u, 0xffffffffu, "and white by HSV");
    hue_drawn(sprite, (const int[4]){0, 0, 100, 0}, 0u, 0xffffffffu, "the most light is white");
    hue_drawn(sprite, (const int[4]){0, 0, -100, 0}, 1u, 0xff000000u, "and the least value is black");
    hue_drawn(sprite, (const int[4]){0, 0, 0, -50}, 0u, 0x80ff0000u, "half of the alpha goes");
}

static void curve_checked(void)
{
    const Color colors[3] = {0xff408020u, 0xffc04080u, 0u};
    PixelSprite *const sprite = row_begun(colors, 3u);
    PixelFilter filter = filter_of(sprite, RED_GREEN_BLUE);
    pixel_filter_curve(&filter, (const int[4]){0, 255, 255, 0}, 2u);
    check_that(filtered(&filter, 0, 0xffbf7fdfu) && filtered(&filter, 2, 0u), "a falling curve is the inverse");
    filter_ended(&filter);
    filter = filter_of(sprite, RED_GREEN_BLUE);
    pixel_filter_curve(&filter, (const int[4]){64, 10, 192, 250}, 2u);
    check_that(filtered(&filter, 0, 0xff0a820au) && filtered(&filter, 1, 0xfffa0a82u),
               "a curve is flat before its first point and after its last one");
    filter_ended(&filter);
    filter = filter_of(sprite, RED_GREEN_BLUE);
    pixel_filter_curve(&filter, EMBED_NULL, 0u);
    check_that(filtered(&filter, 0, colors[0]) && filtered(&filter, 1, colors[1]),
               "a curve of no points changes nothing");
    filter_ended(&filter);
}

static void replace_checked(void)
{
    const Color colors[3] = {RED, 0xffef1000u, 0xffee1000u};
    PixelSprite *const sprite = row_begun(colors, 3u);
    const PixelFilter filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_replaced(&filter, RED, BLUE, 16u);
    check_that(filtered(&filter, 0, BLUE) && filtered(&filter, 1, BLUE) && filtered(&filter, 2, 0xffee1000u),
               "a color inside the tolerance changes, and one past it stays");
    filter_ended(&filter);
}

static void matrix_checked(void)
{
    const Color colors[3] = {RED, 0u, 0u};
    static const int s_ones[9] = {1, 1, 1, 1, 1, 1, 1, 1, 1};
    static const int s_middle[9] = {0, 0, 0, 0, 1, 0, 0, 0, 0};
    PixelSprite *const sprite = row_begun(colors, 3u);
    PixelFilter filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_matrix(&filter, s_ones, 3u, 0, 0);
    // a pixel past a side is the last one before it, and an empty pixel takes the color of the middle
    check_that(filtered(&filter, 0, 0xaaff0000u) && filtered(&filter, 1, 0x55550000u) && filtered(&filter, 2, 0u),
               "a matrix of ones is a blur");
    filter_ended(&filter);
    filter = filter_of(sprite, RED_GREEN_BLUE);
    pixel_filter_matrix(&filter, s_ones, 3u, 0, 0);
    check_that(filtered(&filter, 0, RED) && filtered(&filter, 1, 0u), "with no alpha an empty pixel stays empty");
    filter_ended(&filter);
    filter = filter_of(sprite, RED_GREEN_BLUE);
    pixel_filter_matrix(&filter, s_middle, 3u, 2, 10);
    check_that(filtered(&filter, 0, 0xff890a0au), "the divisor and the bias change the sum");
    filter_ended(&filter);
    // the lines of a high picture go to the workers
    begun(2u, 300u, STUDIO_RECTANGLE_FILLED);
    dragged(BUTTON_FORE, 0, 0, 1, 299, 0u);
    filter = filter_of(studio_sprite(&s_studio), EACH_CHANNEL);
    pixel_filter_matrix(&filter, s_middle, 3u, 0, 16);
    unsigned int wrong = 0u;
    for (int y = 0; y < 300; y += 1)
    {
        wrong += (pixel_image_at(filter.to, 1, y, 0u) != 0xffff1010u) ? 1u : 0u;
    }
    check_that(wrong == 0u, "each line of a high picture goes through the matrix");
    filter_ended(&filter);
}

static void outline_checked(void)
{
    begun(5u, 5u, STUDIO_RECTANGLE_FILLED);
    dragged(BUTTON_FORE, 1, 1, 3, 3, 0u);
    const PixelSprite *const sprite = studio_sprite(&s_studio);
    PixelFilter filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_outline(&filter, BLUE, PIXEL_OUTLINE_INSIDE, BESIDE);
    pixel_image_free(s_from);
    (void)studio_canvas_put(&s_studio, studio_edit(&s_studio, STUDIO_EDIT_OPEN), 0u, 0u, filter.to);
    rows_checked(".....\n.bbb.\n.brb.\n.bbb.\n.....\n", "an outline inside goes along the pixels");
    (void)studio_walked(&s_studio, -1);
    filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_outline(&filter, BLUE, PIXEL_OUTLINE_OUTSIDE, 0x1ffu);
    pixel_image_free(s_from);
    (void)studio_canvas_put(&s_studio, studio_edit(&s_studio, STUDIO_EDIT_OPEN), 0u, 0u, filter.to);
    rows_checked("bbbbb\nbrrrb\nbrrrb\nbrrrb\nbbbbb\n", "one outside has its corners with the whole matrix");
}

static void despeckle_checked(void)
{
    const Color colors[5] = {RED, RED, BLUE, RED, RED};
    PixelSprite *const sprite = row_begun(colors, 5u);
    PixelFilter filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_despeckled(&filter, 1u, 1u);
    check_that(filtered(&filter, 2, BLUE), "a window of one pixel changes nothing");
    filter_ended(&filter);
    filter = filter_of(sprite, EACH_CHANNEL);
    pixel_filter_despeckled(&filter, 0u, 9u);
    check_that(filtered(&filter, 2, RED) && filtered(&filter, 0, RED), "a window with no side has the largest one");
    filter_ended(&filter);
}

// ---- the selection ----

static void grown_checked(void)
{
    begun(5u, 5u, STUDIO_MARQUEE);
    PixelSprite *const sprite = studio_sprite(&s_studio);
    pixel_select_grown(sprite, 1, 0);
    pixel_select_border(sprite, 1);
    pixel_select_moved(sprite, 1, 1);
    check_that(sprite->mask == EMBED_NULL, "a sprite with no selection has none to change");
    PixelImage *const mask = pixel_image_made(5u, 5u, 0u);
    pixel_image_put(mask, 2, 2, 1u);
    pixel_select_put(sprite, mask);
    pixel_select_grown(sprite, 2, 1);
    mask_checked(".###.\n#####\n#####\n#####\n.###.\n", "a round growth has no corners");
    pixel_select_border(sprite, 1);
    mask_checked(".###.\n##.##\n#...#\n##.##\n.###.\n", "the border is what a smaller selection leaves");
    pixel_select_all(sprite);
    mask_checked("#####\n#####\n#####\n#####\n#####\n", "each pixel selected");
    pixel_select_grown(sprite, -1, 0);
    mask_checked(".....\n.###.\n.###.\n.###.\n.....\n", "a selection gets smaller from the sides of the sprite too");
    pixel_select_moved(sprite, 2, -1);
    mask_checked("...##\n...##\n...##\n.....\n.....\n", "a selection moves with no pixels, and ends at the sides");
    const Rect box = pixel_select_box(sprite);
    check_that((box.x == 3) && (box.y == 0) && (box.width == 2) && (box.height == 3), "its box goes round it");
    pixel_select_grown(sprite, -2, 0);
    check_that(sprite->mask == EMBED_NULL, "a selection with no pixel left is none");
    pixel_select_all(sprite);
}

// a walk along the edges of a selection passes the blocks that have none
static void edges_checked(void)
{
    const int side = (int)PIXEL_BLOCK;
    PixelImage *const mask = pixel_image_made(PIXEL_BLOCK * 3u, PIXEL_BLOCK, 0u);
    pixel_image_put(mask, 1, 1, 1u);
    check_that(pixel_mask_edged(mask, (Rect){1, 1, 2, 2}) != 0, "a selected pixel has an edge");
    check_that(pixel_mask_edged(mask, (Rect){2 * side, 0, side, side}) == 0, "a block far from it has none");
    pixel_image_free(mask);
    PixelImage *const whole = pixel_image_made(PIXEL_BLOCK * 3u, PIXEL_BLOCK * 3u, 1u);
    check_that(pixel_mask_edged(whole, (Rect){side, side, side, side}) == 0,
               "the middle of a whole selection has no edge");
    check_that(pixel_mask_edged(whole, (Rect){0, side, side, side}) != 0, "and its side has one");
    pixel_image_free(whole);
}

static void colors_checked(void)
{
    const Color colors[4] = {RED, BLUE, 0xfff00000u, 0u};
    PixelSprite *const sprite = row_begun(colors, 4u);
    pixel_select_color(sprite, 0u, 0u, RED, 0u, PIXEL_SELECT_REPLACE);
    mask_checked("#...\n", "a color selects its pixels");
    pixel_select_color(sprite, 0u, 0u, BLUE, 0u, PIXEL_SELECT_ADD);
    mask_checked("##..\n", "another color adds its own");
    pixel_select_color(sprite, 0u, 0u, RED, 15u, PIXEL_SELECT_SUBTRACT);
    mask_checked(".#..\n", "a color takes its pixels out");
    pixel_select_color(sprite, 0u, 0u, RED, 15u, PIXEL_SELECT_REPLACE);
    mask_checked("#.#.\n", "a tolerance takes near colors too");
    pixel_select_color(sprite, 0u, 0u, RED, 0u, PIXEL_SELECT_MEET);
    mask_checked("#...\n", "and a second color meets the first selection");
    PixelImage *const canvas = pixel_image_made(4u, 1u, RED);
    pixel_mask_put(sprite->mask, canvas, BLUE);
    check_that((pixel_image_at(canvas, 0, 0, 0u) == BLUE) && (pixel_image_at(canvas, 1, 0, 0u) == RED),
               "a word goes into the selected pixels");
    pixel_unmasked_put(sprite->mask, canvas, GREEN);
    check_that((pixel_image_at(canvas, 0, 0, 0u) == BLUE) && (pixel_image_at(canvas, 1, 0, 0u) == GREEN),
               "and another into the rest");
    pixel_unmasked_put(EMBED_NULL, canvas, RED);
    check_that(pixel_image_at(canvas, 1, 0, 0u) == GREEN, "no selection has no rest");
    pixel_mask_put(EMBED_NULL, canvas, RED);
    check_that((pixel_image_at(canvas, 0, 0, 0u) == RED) && (pixel_image_at(canvas, 3, 0, 0u) == RED),
               "and it takes each pixel");
    pixel_image_free(canvas);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    invert_checked();
    bright_checked();
    hue_checked();
    curve_checked();
    replace_checked();
    matrix_checked();
    outline_checked();
    despeckle_checked();
    grown_checked();
    edges_checked();
    colors_checked();
    studio_ended(&s_studio);
    return check_ended();
}
