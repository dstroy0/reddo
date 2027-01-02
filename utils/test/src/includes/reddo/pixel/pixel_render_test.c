// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_render_test.c: the check of a frame drawn from its layers (pixel_render.c), and of a sheet cut into frames
// (pixel_sheet.c). Then come the exports that lose a part of the picture or write many files (pixel_file.c)
#include "reddo/reddo2d/blend_mode.h"
#include "studio_draws.h"

static char s_folder[PATH_MAX_LEN];
static char s_path[PATH_MAX_LEN];

static const char *path_of(const char *name)
{
    VerbaLinea line = mmgr_line_over(s_path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_folder);
    mmgr_line_put(&line, "/");
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
    return s_path;
}

// a sprite of one pixel with a layer of each color, the first one the lowest
static PixelSprite *stack_begun(const Color *colors, unsigned int layers)
{
    PixelSprite *const sprite = sprite_begun(1u, 1u, PIXEL_RGB, STUDIO_PENCIL);
    (void)pixel_layers_opened(sprite, 1u, layers - 1u);
    for (unsigned int at = 0u; at < layers; at += 1u)
    {
        PixelImage *const image = (colors[at] != 0u) ? pixel_image_made(1u, 1u, colors[at]) : EMBED_NULL;
        pixel_cel_put(sprite, at, 0u, image, 0, 0);
    }
    return sprite;
}

static void layer_looks(PixelSprite *sprite, unsigned int at, unsigned int blend, unsigned int opacity)
{
    PixelLayer layer = pixel_layer(sprite, at);
    layer.blend = blend;
    layer.opacity = opacity;
    pixel_layer_put(sprite, at, &layer);
}

static void blends_checked(void)
{
    check_that((pixel_over(WHITE, BLUE, REDDO2D_BLEND_MULTIPLY, 255u) == BLUE) &&
                   (pixel_over(RED, BLUE, REDDO2D_BLEND_MULTIPLY, 255u) == BLACK),
               "a color multiplied by white stays, and red by blue is black");
    check_that(pixel_over(0u, BLUE, REDDO2D_BLEND_MULTIPLY, 255u) == BLUE, "over an empty pixel a color stays too");
    PixelSprite *const sprite = stack_begun((const Color[2]){RED, BLUE}, 2u);
    layer_looks(sprite, 1u, REDDO2D_BLEND_MULTIPLY, 255u);
    rows_checked("k\n", "a layer draws with its blend mode");
}

// the layers 2 and 3 in the group 1, over the layer 0
static void groups_checked(void)
{
    PixelSprite *const sprite = stack_begun((const Color[4]){WHITE, 0u, RED, BLUE}, 4u);
    PixelLayer group = pixel_layer(sprite, 1u);
    group.type = PIXEL_LAYER_GROUP;
    pixel_layer_put(sprite, 1u, &group);
    for (unsigned int at = 2u; at < 4u; at += 1u)
    {
        PixelLayer inside = pixel_layer(sprite, at);
        inside.level = 1u;
        pixel_layer_put(sprite, at, &inside);
    }
    rows_checked("b\n", "a group with no look of its own shows its layers");
    layer_looks(sprite, 1u, REDDO2D_BLEND_NORMAL, 128u);
    check_that(flat_at(0u, 0, 0) == pixel_over(WHITE, BLUE, REDDO2D_BLEND_NORMAL, 128u),
               "the opacity of a group is for the picture of its layers, and the lower one does not show");
    layer_looks(sprite, 1u, REDDO2D_BLEND_MULTIPLY, 255u);
    layer_looks(sprite, 3u, REDDO2D_BLEND_MULTIPLY, 255u);
    rows_checked("k\n", "a group multiplies what its layers made");
    PixelImage *const alone = pixel_flat_layer(sprite, 0u, 2u);
    check_that(pixel_image_at(alone, 0, 0, 0u) == RED, "one layer draws alone");
    pixel_image_free(alone);
}

static void order_checked(void)
{
    PixelSprite *const sprite = stack_begun((const Color[3]){RED, GREEN, BLUE}, 3u);
    rows_checked("b\n", "the highest layer shows");
    PixelCel cel = pixel_cel(sprite, 0u, 0u);
    cel.z = 2;
    pixel_cel_changed(sprite, 0u, 0u, &cel);
    rows_checked("r\n", "a cel goes up by its own number, over the layer at that place");
    cel.z = 1;
    pixel_cel_changed(sprite, 0u, 0u, &cel);
    rows_checked("b\n", "and not past the layers above it");
    cel = pixel_cel(sprite, 2u, 0u);
    cel.z = -2;
    pixel_cel_changed(sprite, 2u, 0u, &cel);
    rows_checked("r\n", "a cel goes down by it too");
}

// the picture that a stroke shows in place of a cel
static void live_checked(void)
{
    const PixelSprite *const sprite = stack_begun((const Color[2]){RED, 0u}, 2u);
    PixelImage *const words = pixel_image_made(1u, 1u, GREEN);
    const PixelLive live = {.layer = 1u, .frame = 0u, .words = words};
    Color shown = 0u;
    Raster out = {.width = 1u, .height = 1u, .pixels = &shown};
    pixel_render(sprite, 0u, &live, PIXEL_NONE, &out, (Rect){0, 0, 1, 1});
    check_that(shown == GREEN, "a stroke shows on an empty cel before it ends");
    shown = 0u;
    pixel_render(sprite, 0u, EMBED_NULL, PIXEL_NONE, &out, (Rect){0, 0, 1, 1});
    check_that(shown == RED, "and not after it goes away");
    check_that(pixel_frame_occupied(sprite, 0u, &live, (Rect){0, 0, 1, 1}) != 0, "a part with a pixel has to draw");
    pixel_image_free(words);
}

// ---- a sheet cut into frames ----

static void cells_checked(void)
{
    begun(5u, 3u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    dragged(BUTTON_BACK, 2, 0, 2, 0, 0u);
    s_studio.fore = GREEN;
    dragged(BUTTON_FORE, 0, 2, 0, 2, 0u);
    const PixelSprite *const sheet = studio_sprite(&s_studio);
    PixelSprite *const rows = pixel_sheet_read(sheet, (Rect){0, 0, 1, 1}, 1, 1, 0u, 0u);
    PixelSprite *const columns = pixel_sheet_read(sheet, (Rect){0, 0, 1, 1}, 1, 1, 1u, 0u);
    PixelSprite *const partial = pixel_sheet_read(sheet, (Rect){0, 0, 2, 2}, 0, 0, 0u, 1u);
    PixelSprite *const whole = pixel_sheet_read(sheet, (Rect){0, 0, 2, 2}, 0, 0, 0u, 0u);
    check_that((rows->frames == 6u) && (columns->frames == 6u) && (partial->frames == 6u) && (whole->frames == 2u),
               "a sheet has its whole cells, and those that it cuts where the call asks for them");
    pixel_sprite_free(whole);
    pixel_sprite_free(partial);
    check_that(pixel_sheet_read(sheet, (Rect){0, 0, 0, 1}, 0, 0, 0u, 0u) == EMBED_NULL, "a cell with no width");
    check_that(pixel_sheet_read(sheet, (Rect){0, 0, 1, 1}, -1, 0, 0u, 0u) == EMBED_NULL, "and a gap below 0");
    while (s_studio.docs != 0u)
    {
        studio_closed(&s_studio, 0u);
    }
    (void)studio_opened(&s_studio, rows, "", "rows");
    check_that((flat_at(0u, 0, 0) == RED) && (flat_at(1u, 0, 0) == BLUE) && (flat_at(3u, 0, 0) == GREEN),
               "the frames go along the rows");
    (void)studio_opened(&s_studio, columns, "", "columns");
    check_that((flat_at(0u, 0, 0) == RED) && (flat_at(1u, 0, 0) == GREEN) && (flat_at(2u, 0, 0) == BLUE),
               "or down the columns");
}

// ---- the exports ----

static int near(Color one, Color other)
{
    int same = 1;
    for (unsigned int shift = 0u; shift < 32u; shift += 8u)
    {
        const int left = (int)((one >> shift) & 0xffu);
        const int right = (int)((other >> shift) & 0xffu);
        same = same && ((left - right) < 24) && ((right - left) < 24);
    }
    return same;
}

static void exports_checked(void)
{
    begun(16u, 8u, STUDIO_RECTANGLE_FILLED);
    dragged(BUTTON_FORE, 0, 0, 15, 7, 0u);
    PixelSprite *const sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    (void)pixel_frames_opened(sprite, 1u, 1u);
    pixel_cel_put(sprite, 0u, 1u, pixel_image_made(16u, 8u, BLUE), 0, 0);
    const PixelExport one = {.scale = 1u, .layer = PIXEL_NONE, .quality = 90u};
    check_that(pixel_file_written(sprite, path_of("red.jpg"), &one), "a frame goes out as a JPEG");
    PixelSprite *read = pixel_file_read(path_of("red.jpg"));
    PixelImage *flat = (read != EMBED_NULL) ? pixel_flat(read, 0u) : EMBED_NULL;
    check_that((flat != EMBED_NULL) && (flat->width == 16u) && near(pixel_image_at(flat, 8, 4, 0u), RED),
               "and its color comes back nearly the same");
    pixel_image_free(flat);
    pixel_sprite_free(read);
    check_that(pixel_file_written(sprite, path_of("red.ico"), &one), "a frame goes out as an icon");
    read = pixel_file_read(path_of("red.ico"));
    flat = (read != EMBED_NULL) ? pixel_flat(read, 0u) : EMBED_NULL;
    check_that((flat != EMBED_NULL) && (flat->width == 16u) && (flat->height == 16u) &&
                   (pixel_image_at(flat, 8, 8, 0u) == RED) && (pixel_image_at(flat, 8, 0, 1u) == 0u),
               "in the middle of a square");
    pixel_image_free(flat);
    pixel_sprite_free(read);
    const PixelExport both = {.to = 1u, .scale = 1u, .layer = PIXEL_NONE};
    check_that(pixel_file_written(sprite, path_of("walk.png"), &both), "two frames go out as pictures");
    PixelSprite *const first = pixel_file_read(path_of("walk1.png"));
    PixelSprite *const second = pixel_file_read(path_of("walk2.png"));
    check_that((first != EMBED_NULL) && (second != EMBED_NULL), "each has its number in its name");
    pixel_sprite_free(first);
    flat = (second != EMBED_NULL) ? pixel_flat(second, 0u) : EMBED_NULL;
    check_that((flat != EMBED_NULL) && (pixel_image_at(flat, 0, 0, 0u) == BLUE), "and the second has its own picture");
    pixel_image_free(flat);
    pixel_sprite_free(second);
    check_that(!pixel_file_written(sprite, path_of("walk.none"), &both), "an end that no writer has is refused");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    check_folder("pixel_render", s_folder);
    blends_checked();
    groups_checked();
    order_checked();
    live_checked();
    cells_checked();
    exports_checked();
    studio_ended(&s_studio);
    return check_ended();
}
