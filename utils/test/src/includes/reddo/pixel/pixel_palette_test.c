// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_palette_test.c: the check of the parts of a color and of the modes of a sprite (pixel_palette.c). It checks the
// sorts, the ramps and the files of a palette too
#include "studio_draws.h"

#define BLACK 0xff000000u
#define WHITE 0xffffffffu

static void tones_checked(void)
{
    check_that((pixel_light(WHITE) == 255u) && (pixel_light(BLACK) == 0u) && (pixel_light(GREEN) > pixel_light(RED)) &&
                   (pixel_light(RED) > pixel_light(BLUE)),
               "green is lighter than red, and red than blue");
    const Color color = 0x80204060u;
    check_that((pixel_tone(color, PIXEL_TONE_RED) == 0x20u) && (pixel_tone(color, PIXEL_TONE_GREEN) == 0x40u) &&
                   (pixel_tone(color, PIXEL_TONE_BLUE) == 0x60u) && (pixel_tone(color, PIXEL_TONE_ALPHA) == 0x80u),
               "the four bytes of a color");
    check_that((pixel_tone(color, PIXEL_TONE_HUE) == 210u) && (pixel_tone(color, PIXEL_TONE_SATURATION) == 67u) &&
                   (pixel_tone(color, PIXEL_TONE_VALUE) == 38u),
               "its hue, its saturation and its value");
    check_that((pixel_tone(0xffff0001u, PIXEL_TONE_HUE) == 0u) && (pixel_tone(0xff808080u, PIXEL_TONE_HUE) == 0u),
               "a hue past the last degree and the hue of a gray are 0");
    check_that((pixel_tone_most(PIXEL_TONE_HUE) == 359u) && (pixel_tone_most(PIXEL_TONE_VALUE) == 100u) &&
                   (pixel_tone_most(PIXEL_TONE_SATURATION) == 100u) && (pixel_tone_most(PIXEL_TONE_ALPHA) == 255u),
               "each part has its most");
    check_that((pixel_tone_put(color, PIXEL_TONE_GREEN, 0xffu) == 0x8020ff60u) &&
                   (pixel_tone_put(color, PIXEL_TONE_ALPHA, 0x10u) == 0x10204060u),
               "a byte of a color changes alone");
    check_that((pixel_tone_put(RED, PIXEL_TONE_HUE, 240u) == BLUE) &&
                   (pixel_tone_put(RED, PIXEL_TONE_SATURATION, 0u) == WHITE) &&
                   (pixel_tone_put(RED, PIXEL_TONE_VALUE, 0u) == BLACK),
               "and so do its hue, its saturation and its value");
    check_that((pixel_mixed(RED, BLUE, 0.0f) == RED) && (pixel_mixed(RED, 0u, 0.5f) == 0x80ff0000u) &&
                   (pixel_mixed(0u, 0u, 0.5f) == 0u),
               "a mix with an empty color loses alpha and no color");
}

// each of six colors through HSV and through HSL and back
static void models_checked(void)
{
    static const Color s_colors[6] = {0xffc08040u, 0xff80c040u, 0xff40c080u, 0xff4080c0u, 0xff8040c0u, 0xffc04080u};
    unsigned int same = 0u;
    for (unsigned int at = 0u; at < 6u; at += 1u)
    {
        same += (pixel_hsv_color(pixel_hsv(s_colors[at]), 255u) == s_colors[at]) ? 1u : 0u;
        same += (pixel_hsl_color(pixel_hsl(s_colors[at]), 255u) == s_colors[at]) ? 1u : 0u;
    }
    check_that(same == 12u, "a color of each sixth of the hues comes back from HSV and from HSL");
}

// ---- the order of a palette ----

static PixelSprite *palette_begun(const Color *colors, unsigned int count)
{
    PixelSprite *const sprite = sprite_begun(4u, 1u, PIXEL_INDEXED, STUDIO_PENCIL);
    sprite->colors = count;
    pixel_copy(sprite->palette, colors, count * EMBED_SIZEOF(Color));
    return sprite;
}

static void sorted_checked(unsigned int by, const unsigned int *order, const char *what)
{
    static const Color s_colors[4] = {0xff0000ffu, 0x40ff8080u, 0xff00c000u, 0x80202020u};
    PixelSprite *const sprite = palette_begun(s_colors, 4u);
    pixel_palette_sorted(sprite, 0u, 9u, by);
    int same = 1;
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        same = same && (sprite->palette[at] == s_colors[order[at]]);
    }
    check_that(same, what);
}

static void sorts_checked(void)
{
    sorted_checked(PIXEL_SORT_HUE, (const unsigned int[4]){1u, 3u, 2u, 0u}, "a sort by the hue");
    sorted_checked(PIXEL_SORT_SATURATION, (const unsigned int[4]){3u, 1u, 0u, 2u}, "by the saturation");
    sorted_checked(PIXEL_SORT_BRIGHTNESS, (const unsigned int[4]){3u, 2u, 0u, 1u}, "by the brightness");
    sorted_checked(PIXEL_SORT_LUMINANCE, (const unsigned int[4]){0u, 3u, 2u, 1u}, "by the light");
    sorted_checked(PIXEL_SORT_RED, (const unsigned int[4]){0u, 2u, 3u, 1u}, "by the red");
    sorted_checked(PIXEL_SORT_GREEN, (const unsigned int[4]){0u, 3u, 1u, 2u}, "by the green");
    sorted_checked(PIXEL_SORT_BLUE, (const unsigned int[4]){2u, 3u, 1u, 0u}, "by the blue");
    sorted_checked(PIXEL_SORT_ALPHA, (const unsigned int[4]){1u, 3u, 0u, 2u}, "by the alpha");
    sorted_checked(PIXEL_SORT_REVERSE, (const unsigned int[4]){3u, 2u, 1u, 0u}, "and the other way round");
    sorted_checked(PIXEL_SORT_REVERSE + 1u, (const unsigned int[4]){0u, 1u, 2u, 3u}, "a sort by nothing changes none");
    const Color colors[4] = {0u, BLUE, GREEN, RED};
    PixelSprite *const sprite = palette_begun(colors, 4u);
    PixelImage *const image = pixel_image_made(4u, 1u, 0u);
    pixel_image_row_put(image, 0u, 0u, 4u, (const embed_u32[4]){1u, 2u, 3u, 0u});
    pixel_cel_put(sprite, 0u, 0u, image, 0, 0);
    rows_checked("bgr.\n", "the pixels of an indexed sprite");
    pixel_palette_sorted(sprite, 1u, 3u, PIXEL_SORT_REVERSE);
    check_that((sprite->palette[0] == 0u) && (sprite->palette[1] == RED) && (sprite->palette[3] == BLUE),
               "a sort of a part leaves the rest of the palette");
    rows_checked("bgr.\n", "the pixels keep their colors after a sort");
}

static void ramps_checked(void)
{
    const Color colors[5] = {BLACK, 0u, 0u, 0u, WHITE};
    PixelSprite *sprite = palette_begun(colors, 5u);
    pixel_palette_ramp(sprite, 0u, 4u, 0u);
    check_that((sprite->palette[1] == 0xff404040u) && (sprite->palette[2] == 0xff808080u) &&
                   (sprite->palette[3] == 0xffbfbfbfu),
               "a ramp has even steps");
    const Color hues[3] = {RED, 0u, GREEN};
    sprite = palette_begun(hues, 3u);
    pixel_palette_ramp(sprite, 0u, 2u, 1u);
    check_that(sprite->palette[1] == 0xffffff00u, "a ramp of the hue goes through yellow");
    const Color round[3] = {BLUE, 0u, 0xffff0001u};
    sprite = palette_begun(round, 3u);
    pixel_palette_ramp(sprite, 0u, 2u, 1u);
    check_that((RED_OF(sprite->palette[1]) >= 254u) && (GREEN_OF(sprite->palette[1]) <= 1u) &&
                   (BLUE_OF(sprite->palette[1]) >= 254u),
               "and it takes the shorter way round");
    const Color back[3] = {RED, 0u, 0xff8000ffu};
    sprite = palette_begun(back, 3u);
    pixel_palette_ramp(sprite, 0u, 2u, 1u);
    check_that((RED_OF(sprite->palette[1]) == 255u) && (BLUE_OF(sprite->palette[1]) > 128u), "below the first hue too");
    sprite->palette[1] = GREEN;
    pixel_palette_ramp(sprite, 2u, 0u, 0u);
    pixel_palette_ramp(sprite, 0u, 3u, 0u);
    check_that(sprite->palette[1] == GREEN, "a ramp past the palette changes nothing");
    check_that(pixel_palette_sized(sprite, 5u) && (sprite->colors == 5u) && (sprite->palette[4] == BLACK) &&
                   !pixel_palette_sized(sprite, 0u) && !pixel_palette_sized(sprite, PIXEL_COLORS + 1u),
               "a palette has from 1 to 256 colors, and a new one is black");
}

static void presets_checked(void)
{
    begun(1u, 1u, STUDIO_PENCIL);
    PixelSprite *const sprite = studio_sprite(&s_studio);
    pixel_preset(sprite, PIXEL_PRESET_GRAY);
    check_that((sprite->colors == 256u) && (sprite->palette[0] == BLACK) && (sprite->palette[128] == 0xff808080u),
               "the preset of the grays");
    pixel_preset(sprite, PIXEL_PRESET_WEB);
    check_that((sprite->colors == 216u) && (sprite->palette[215] == WHITE) && (sprite->palette[1] == 0xff000033u) &&
                   (sprite->palette[36] == 0xff330000u),
               "and that of the web");
}

// ---- the files of a palette ----

static void file_checked(const char *path, const char *what)
{
    static const Color s_colors[3] = {RED, 0xff010203u, WHITE};
    begun(1u, 1u, STUDIO_PENCIL);
    PixelSprite *const sprite = studio_sprite(&s_studio);
    sprite->colors = 3u;
    pixel_copy(sprite->palette, s_colors, EMBED_SIZEOF(s_colors));
    const int written = pixel_palette_written(sprite, path);
    pixel_preset(sprite, PIXEL_PRESET_WEB);
    const int read = pixel_palette_read(sprite, path);
    unsigned int found = 0u;
    for (unsigned int color = 0u; color < 3u; color += 1u)
    {
        unsigned int at = 0u;
        while ((at < sprite->colors) && (sprite->palette[at] != s_colors[color]))
        {
            at += 1u;
        }
        found += (at < sprite->colors) ? 1u : 0u;
    }
    check_that(written && read && (found == 3u) && (sprite->colors <= 4u), what);
}

static int text_palette(const char *path, const char *text)
{
    return (platform_file_written(path, text, pixel_length(text)) != 0) &&
           pixel_palette_read(studio_sprite(&s_studio), path);
}

static void files_checked(void)
{
    file_checked("colors.hex", "a palette goes through a file of hex digits");
    file_checked("colors.gpl", "through one of GIMP");
    file_checked("colors.pal", "through one of JASC");
    file_checked("colors.act", "through one of Photoshop");
    file_checked("colors.png", "and through a picture of one row");
    PixelSprite *const sprite = studio_sprite(&s_studio);
    check_that(!pixel_palette_written(sprite, "colors.bmp"), "another type of file takes no palette");
    check_that(!pixel_palette_read(sprite, "nothing.gpl") && !pixel_palette_read(sprite, "nothing.png"),
               "a file that is not there has none");
    check_that(text_palette("clear.pal", "JASC-PAL\n0100\n2\n1 2 3 128\n4 5 6\n") && (sprite->colors == 2u) &&
                   (sprite->palette[0] == 0x80010203u) && (sprite->palette[1] == 0xff040506u),
               "a fourth number of a line is the alpha");
    check_that(text_palette("names.gpl", "GIMP Palette\nName: x\n#\n  1   2   3\tdark\n300 1 1\n1 2\n9 8 7\n") &&
                   (sprite->colors == 2u) && (sprite->palette[1] == 0xff090807u),
               "a line with no color goes by");
    check_that(!text_palette("empty.hex", "no colors\n") && (sprite->colors == 2u),
               "a file with no color leaves the palette");
    check_that(!text_palette("short.act", "too short"), "a short table of colors does not read");
}

// ---- the colors that a sprite shows ----

static void found_checked(void)
{
    begun(4u, 1u, STUDIO_PENCIL);
    PixelSprite *const sprite = studio_sprite(&s_studio);
    const unsigned int before = sprite->colors;
    check_that(pixel_palette_found(sprite, 8u, 1u) && (sprite->colors == before), "an empty sprite keeps its palette");
    PixelImage *const image = pixel_image_made(4u, 1u, 0u);
    pixel_image_row_put(image, 0u, 0u, 4u, (const embed_u32[4]){RED, 0x80ff0000u, BLUE, 0u});
    pixel_cel_put(sprite, 0u, 0u, image, 0, 0);
    check_that(pixel_palette_found(sprite, 8u, 1u) && (sprite->colors == 4u) && (sprite->palette[0] == 0u) &&
                   (sprite->palette[1] == RED) && (sprite->palette[2] == 0x80ff0000u) && (sprite->palette[3] == BLUE),
               "the palette of a sprite has each of its colors after the empty one");
    check_that(pixel_palette_found(sprite, 8u, 0u) && (sprite->colors == 3u) && (sprite->palette[2] == BLUE),
               "with no alpha two of them are one");
    PixelImage *const grays = pixel_image_made(4u, 1u, 0u);
    pixel_image_row_put(grays, 0u, 0u, 4u, (const embed_u32[4]){0xff000000u, 0xff100000u, 0xffe00000u, 0xfff00000u});
    pixel_cel_put(sprite, 0u, 0u, grays, 0, 0);
    check_that(pixel_palette_found(sprite, 3u, 1u) && (sprite->colors == 3u), "a small palette has a most of colors");
    const unsigned int one = RED_OF(sprite->palette[1]);
    const unsigned int other = RED_OF(sprite->palette[2]);
    check_that(((one == 0x08u) && (other == 0xe8u)) || ((one == 0xe8u) && (other == 0x08u)),
               "each is the mean of colors that are near");
}

// ---- the modes ----

// a row of 16 grays at one half, in a sprite of black and white with the dither `dither`
static unsigned int whites_counted(unsigned int dither)
{
    begun(16u, 16u, STUDIO_RECTANGLE_FILLED);
    s_studio.fore = 0xff808080u;
    dragged(BUTTON_FORE, 0, 0, 15, 15, 0u);
    PixelSprite *const sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    (void)pixel_palette_sized(sprite, 3u);
    sprite->palette[0] = 0u;
    sprite->palette[1] = BLACK;
    sprite->palette[2] = WHITE;
    if (!pixel_mode_changed(sprite, PIXEL_INDEXED, dither, 0u))
    {
        return ~0u;
    }
    unsigned int whites = 0u;
    for (int at = 0; at < 256; at += 1)
    {
        whites += (flat_at(0u, at % 16, at / 16) == WHITE) ? 1u : 0u;
    }
    return whites;
}

static void dithers_checked(void)
{
    check_that(whites_counted(PIXEL_DITHER_NONE) == 256u, "with no dither a gray takes its nearest color");
    unsigned int near = 0u;
    for (unsigned int dither = PIXEL_DITHER_BAYER2; dither <= PIXEL_DITHER_DIFFUSION; dither += 1u)
    {
        const unsigned int whites = whites_counted(dither);
        near += ((whites > 96u) && (whites < 160u)) ? 1u : 0u;
    }
    check_that(near == 4u, "with each dither about half of its pixels are white");
}

static void modes_checked(void)
{
    begun(3u, 1u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    dragged(BUTTON_BACK, 1, 0, 1, 0, 0u);
    PixelSprite *const sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    // a second frame with the same image, and a tilemap over both
    (void)pixel_frames_opened(sprite, 1u, 1u);
    PixelCel cel = pixel_cel(sprite, 0u, 0u);
    cel.image = pixel_image_held(cel.image);
    pixel_cel_changed(sprite, 0u, 1u, &cel);
    (void)pixel_layers_opened(sprite, 1u, 1u);
    PixelImage *const green = pixel_image_made(1u, 1u, GREEN);
    pixel_cel_put(sprite, 1u, 1u, green, 2, 0);
    check_that(pixel_layer_tiled(sprite, 1u, 1u, 1u), "a layer of tiles over a layer of pixels");
    check_that(pixel_mode_changed(sprite, PIXEL_RGB, PIXEL_DITHER_NONE, 0u), "the mode that a sprite has stays");
    check_that(pixel_mode_changed(sprite, PIXEL_INDEXED, PIXEL_DITHER_NONE, 16u) && (sprite->colors == 4u),
               "a change to places makes the palette of the sprite");
    frame_checked(0u, "rb.\n", "the first frame has the same colors");
    frame_checked(1u, "rbg\n", "and the second one, with its tile");
    check_that(pixel_cel(sprite, 0u, 0u).image == pixel_cel(sprite, 0u, 1u).image, "two equal cels stay one image");
    unsigned int places[PIXEL_COLORS];
    for (unsigned int at = 0u; at < PIXEL_COLORS; at += 1u)
    {
        places[at] = (at == 0u) ? 0u : (4u - at) & 0xffu;
    }
    const Color first = sprite->palette[1];
    sprite->palette[1] = sprite->palette[3];
    sprite->palette[3] = first;
    pixel_palette_mapped(sprite, places);
    frame_checked(0u, "rb.\n", "the pixels follow a palette that moves");
    frame_checked(1u, "rbg\n", "and so do the same pixels in the next frame, and the tiles");
    check_that(pixel_mode_changed(sprite, PIXEL_GRAY, PIXEL_DITHER_NONE, 0u), "a sprite changes to grays");
    const unsigned int light = pixel_light(RED);
    check_that(flat_at(0u, 0, 0) == RGBA(light, light, light, 255u), "a color becomes its light");
    pixel_palette_mapped(sprite, places);
    check_that(flat_at(0u, 0, 0) == RGBA(light, light, light, 255u), "a palette moves no pixel of a gray sprite");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    tones_checked();
    models_checked();
    sorts_checked();
    ramps_checked();
    presets_checked();
    files_checked();
    found_checked();
    dithers_checked();
    modes_checked();
    studio_ended(&s_studio);
    return check_ended();
}
