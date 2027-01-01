// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_studio_test.c: the check of the session of the pixel studio. Each tool draws on a small sprite, and the check
// reads the picture as rows of letters. Then come the history, the selection, the floating pixels, the filters, the
// modes, the tiles, and the layers and the frames
#include "../../../../../../includes/reddo/pixel/studio.h"
#include "../../../check/check.h"

#define RED 0xffff0000u
#define BLUE 0xff0000ffu

static Studio s_studio;
static char s_rows[4096];

// a new sprite of `width` by `height` open as the only one, with the tool `tool` in red over blue
static void begun(unsigned int width, unsigned int height, unsigned int tool)
{
    while (s_studio.docs != 0u)
    {
        studio_closed(&s_studio, 0u);
    }
    PixelSprite *const sprite = pixel_sprite_plain(width, height, PIXEL_RGB, 1u);
    pixel_preset(sprite, PIXEL_PRESET_DB32);
    (void)studio_opened(&s_studio, sprite, "", "check");
    s_studio.tool = tool;
    s_studio.fore = RED;
    s_studio.back = BLUE;
}

static void dragged(unsigned int button, int from_x, int from_y, int to_x, int to_y, unsigned int mods)
{
    studio_pressed(&s_studio, button, from_x, from_y, mods);
    studio_moved(&s_studio, to_x, to_y, mods);
    studio_released(&s_studio, to_x, to_y, mods);
}

// the active frame as rows: `.` for clear, `r` for red, `b` for blue, and `?` for another color
static const char *rows(void)
{
    const StudioDoc *const doc = studio_doc(&s_studio);
    PixelImage *const flat = pixel_flat(studio_sprite(&s_studio), doc->frame);
    unsigned int at = 0u;
    for (unsigned int y = 0u; y < flat->height; y += 1u)
    {
        for (unsigned int x = 0u; x < flat->width; x += 1u)
        {
            const Color color = pixel_image_at(flat, (int)x, (int)y, 0u);
            s_rows[at] = (color == 0u) ? '.' : ((color == RED) ? 'r' : ((color == BLUE) ? 'b' : '?'));
            at += 1u;
        }
        s_rows[at] = '\n';
        at += 1u;
    }
    pixel_image_free(flat);
    s_rows[at] = '\0';
    return s_rows;
}

static void rows_checked(const char *required, const char *what)
{
    const char *const text = rows();
    check_text(text, pixel_length(text), required, what);
}

// the selection as rows: `#` for a selected pixel
static void mask_checked(const char *required, const char *what)
{
    const PixelSprite *const sprite = studio_sprite(&s_studio);
    unsigned int at = 0u;
    for (unsigned int y = 0u; y < sprite->height; y += 1u)
    {
        for (unsigned int x = 0u; x < sprite->width; x += 1u)
        {
            s_rows[at] = ((sprite->mask != EMBED_NULL) && pixel_masked(sprite, (int)x, (int)y)) ? '#' : '.';
            at += 1u;
        }
        s_rows[at] = '\n';
        at += 1u;
    }
    check_text(s_rows, at, required, what);
}

static void tools_checked(void)
{
    begun(6u, 4u, STUDIO_PENCIL);
    dragged(0u, 0, 0, 3, 3, 0u);
    rows_checked("r.....\n.r....\n..r...\n...r..\n", "the pencil draws a line");
    dragged(2u, 5, 0, 5, 3, 0u);
    rows_checked("r....b\n.r...b\n..r..b\n...r.b\n", "the right button draws in the background color");
    s_studio.tool = STUDIO_ERASER;
    s_studio.option[STUDIO_ERASER].brush.size = 1u;
    dragged(0u, 0, 0, 1, 1, 0u);
    rows_checked(".....b\n.....b\n..r..b\n...r.b\n", "the eraser makes pixels clear");
    begun(6u, 4u, STUDIO_LINE);
    dragged(0u, 0, 1, 5, 1, 0u);
    rows_checked("......\nrrrrrr\n......\n......\n", "the line tool draws a line");
    begun(6u, 4u, STUDIO_RECTANGLE);
    dragged(0u, 1, 0, 4, 3, 0u);
    rows_checked(".rrrr.\n.r..r.\n.r..r.\n.rrrr.\n", "the rectangle has its sides");
    s_studio.tool = STUDIO_BUCKET;
    dragged(2u, 2, 1, 2, 1, 0u);
    rows_checked(".rrrr.\n.rbbr.\n.rbbr.\n.rrrr.\n", "the paint bucket fills up to the sides");
    begun(6u, 4u, STUDIO_RECTANGLE_FILLED);
    dragged(0u, 4, 2, 1, 1, 0u);
    rows_checked("......\n.rrrr.\n.rrrr.\n......\n", "a filled rectangle drawn from its last corner");
    begun(5u, 5u, STUDIO_ELLIPSE);
    dragged(0u, 0, 0, 4, 4, 0u);
    rows_checked(".rrr.\nr...r\nr...r\nr...r\n.rrr.\n", "the ellipse is round");
    begun(5u, 5u, STUDIO_ELLIPSE_FILLED);
    dragged(0u, 0, 0, 4, 4, 0u);
    rows_checked(".rrr.\nrrrrr\nrrrrr\nrrrrr\n.rrr.\n", "the filled ellipse is full");
    begun(5u, 5u, STUDIO_POLYGON);
    dragged(0u, 0, 0, 4, 0, 0u);
    dragged(0u, 4, 4, 4, 4, 0u);
    studio_stroke_ended(&s_studio);
    rows_checked("rrrrr\n.rrrr\n..rrr\n...rr\n....r\n", "the polygon is full");
    begun(5u, 3u, STUDIO_PENCIL);
    s_studio.option[STUDIO_PENCIL].brush.size = 3u;
    s_studio.option[STUDIO_PENCIL].brush.type = PIXEL_BRUSH_SQUARE;
    dragged(0u, 2, 1, 2, 1, 0u);
    rows_checked(".rrr.\n.rrr.\n.rrr.\n", "a square brush of 3 pixels");
    s_studio.option[STUDIO_PENCIL].brush.size = 1u;
    s_studio.tool = STUDIO_EYEDROPPER;
    dragged(2u, 2, 1, 2, 1, 0u);
    check_that(s_studio.back == RED, "the eyedropper takes the color into the background with the right button");
    begun(6u, 2u, STUDIO_PENCIL);
    studio_doc(&s_studio)->symmetry = 1u;
    dragged(0u, 0, 0, 1, 0, 0u);
    rows_checked("rr..rr\n......\n", "the symmetry draws the other side too");
}

static void history_checked(void)
{
    begun(3u, 1u, STUDIO_PENCIL);
    dragged(0u, 0, 0, 0, 0, 0u);
    dragged(0u, 1, 0, 1, 0, 0u);
    check_that(studio_changed(studio_doc(&s_studio)) && (studio_doc(&s_studio)->count == 3u),
               "each stroke is a state of the history");
    check_that(studio_walked(&s_studio, -1), "an undo has a state to go to");
    rows_checked("r..\n", "an undo takes the last stroke back");
    (void)studio_walked(&s_studio, 1);
    rows_checked("rr.\n", "a redo puts it back");
    studio_goto_state(&s_studio, 0u);
    rows_checked("...\n", "the first state has no stroke");
    dragged(0u, 2, 0, 2, 0, 0u);
    check_that((studio_doc(&s_studio)->count == 2u) && !studio_walked(&s_studio, 1),
               "a new stroke drops the states after it");
}

static void selection_checked(void)
{
    begun(6u, 3u, STUDIO_MARQUEE);
    dragged(0u, 1, 0, 2, 1, 0u);
    mask_checked(".##...\n.##...\n......\n", "the marquee selects a box");
    dragged(0u, 4, 1, 5, 2, STUDIO_MOD_SHIFT);
    mask_checked(".##...\n.##.##\n....##\n", "with Shift it adds one");
    dragged(0u, 2, 0, 4, 1, STUDIO_MOD_SHIFT | STUDIO_MOD_ALT);
    mask_checked(".#....\n.#...#\n....##\n", "with Shift and Alt it takes one out");
    s_studio.tool = STUDIO_PENCIL;
    dragged(0u, 0, 1, 5, 1, 0u);
    rows_checked("......\n.r...r\n......\n", "a stroke stays inside the selection");
    pixel_select_inverse(studio_sprite(&s_studio));
    mask_checked("#.####\n#.###.\n####..\n", "the inverse selects the others");
    begun(5u, 5u, STUDIO_MARQUEE);
    dragged(0u, 1, 2, 2, 2, 0u);
    pixel_select_grown(studio_sprite(&s_studio), 1, 0);
    mask_checked(".....\n####.\n####.\n####.\n.....\n", "a selection grows by a square");
    dragged(0u, 4, 4, 4, 4, 0u);
    check_that(studio_sprite(&s_studio)->mask == EMBED_NULL, "a click with the marquee takes the selection away");
    begun(4u, 2u, STUDIO_PENCIL);
    dragged(0u, 0, 0, 1, 0, 0u);
    s_studio.tool = STUDIO_WAND;
    dragged(0u, 0, 0, 0, 0, 0u);
    mask_checked("##..\n....\n", "the magic wand selects a color");
    check_that(studio_lifted(&s_studio, 0), "the selected pixels lift off the layer");
    s_studio.floating.turn.x += 2.0f;
    s_studio.floating.turn.y += 1.0f;
    studio_float_drawn(&s_studio);
    studio_float_landed(&s_studio);
    rows_checked("....\n..rr\n", "the pixels move");
    mask_checked("....\n..##\n", "the selection moves with them");
    check_that(studio_copied(&s_studio, 0) && studio_pasted(&s_studio, 0, 0, 1), "a copy pastes");
    studio_float_landed(&s_studio);
    rows_checked("rr..\n..rr\n", "the pasted pixels land at their place");
}

// a sprite of one pixel in the middle through a filter, and the picture after it
static void outline_checked(void)
{
    begun(5u, 3u, STUDIO_PENCIL);
    dragged(0u, 2, 1, 2, 1, 0u);
    const PixelSprite *const sprite = studio_sprite(&s_studio);
    PixelImage *const from = pixel_cel_canvas(sprite, 0u, 0u);
    PixelImage *const to = pixel_image_copied(from);
    const PixelFilter filter = {.sprite = sprite, .from = from, .to = to, .channels = 15u};
    pixel_filter_outline(&filter, BLUE, PIXEL_OUTLINE_OUTSIDE, 0xaau);
    (void)studio_canvas_put(&s_studio, studio_edit(&s_studio, STUDIO_EDIT_OPEN), 0u, 0u, to);
    rows_checked("..b..\n.brb.\n..b..\n", "an outline goes round the pixels");
    PixelImage *const turned = pixel_cel_canvas(studio_sprite(&s_studio), 0u, 0u);
    PixelImage *const other = pixel_image_copied(turned);
    const PixelFilter swap = {.sprite = studio_sprite(&s_studio), .from = turned, .to = other, .channels = 15u};
    pixel_filter_replaced(&swap, BLUE, RED, 0u);
    (void)studio_canvas_put(&s_studio, studio_edit(&s_studio, STUDIO_EDIT_OPEN), 0u, 0u, other);
    rows_checked("..r..\n.rrr.\n..r..\n", "one color takes the place of another");
    pixel_image_free(from);
    pixel_image_free(turned);
}

// a picture of 5 by 5 with one pixel of another color in it: the median takes the pixel out
static void despeckle_checked(void)
{
    begun(5u, 5u, STUDIO_RECTANGLE_FILLED);
    dragged(0u, 0, 0, 4, 4, 0u);
    s_studio.tool = STUDIO_PENCIL;
    dragged(2u, 2, 2, 2, 2, 0u);
    const PixelSprite *const sprite = studio_sprite(&s_studio);
    PixelImage *const from = pixel_cel_canvas(sprite, 0u, 0u);
    PixelImage *const to = pixel_image_copied(from);
    const PixelFilter filter = {.sprite = sprite, .from = from, .to = to, .channels = 15u};
    pixel_filter_despeckled(&filter, 3u, 3u);
    (void)studio_canvas_put(&s_studio, studio_edit(&s_studio, STUDIO_EDIT_OPEN), 0u, 0u, to);
    rows_checked("rrrrr\nrrrrr\nrrrrr\nrrrrr\nrrrrr\n", "the median takes a lone pixel out");
    pixel_image_free(from);
}

static void modes_checked(void)
{
    begun(3u, 1u, STUDIO_PENCIL);
    s_studio.fore = studio_sprite(&s_studio)->palette[5];
    dragged(0u, 1, 0, 1, 0, 0u);
    PixelSprite *const sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    const Color color = sprite->palette[5];
    check_that(pixel_mode_changed(sprite, PIXEL_INDEXED, PIXEL_DITHER_NONE, 32u),
               "a sprite changes to places of a palette");
    PixelImage *flat = pixel_flat(sprite, 0u);
    check_that((sprite->mode == PIXEL_INDEXED) && (pixel_image_at(flat, 1, 0, 0u) == color) &&
                   (pixel_image_at(flat, 0, 0, 0u) == 0u),
               "an indexed sprite shows the same colors");
    pixel_image_free(flat);
    unsigned int places[PIXEL_COLORS];
    for (unsigned int at = 0u; at < PIXEL_COLORS; at += 1u)
    {
        places[at] = at;
    }
    places[5] = 9u;
    places[9] = 5u;
    sprite->palette[5] = sprite->palette[9];
    sprite->palette[9] = color;
    pixel_palette_mapped(sprite, places);
    flat = pixel_flat(sprite, 0u);
    check_that((sprite->palette[9] == color) && (pixel_image_at(flat, 1, 0, 0u) == color),
               "the pixels follow a color that moves in the palette");
    pixel_image_free(flat);
    check_that(pixel_mode_changed(sprite, PIXEL_RGB, PIXEL_DITHER_NONE, 0u) && (sprite->mode == PIXEL_RGB),
               "the sprite goes back to colors");
}

static void tiles_checked(void)
{
    begun(8u, 4u, STUDIO_PENCIL);
    dragged(0u, 0, 0, 3, 3, 0u);
    dragged(0u, 4, 0, 7, 3, 0u);
    PixelSprite *sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    check_that(pixel_layer_tiled(sprite, 0u, 4u, 4u), "a layer becomes a tilemap");
    check_that((sprite->tilesets == 1u) && (pixel_tileset(sprite, 0).count == 2u), "two equal tiles are one");
    rows_checked("r...r...\n.r...r..\n..r...r.\n...r...r\n", "the tilemap shows the same pixels");
    dragged(2u, 0, 3, 0, 3, 0u);
    rows_checked("r...r...\n.r...r..\n..r...r.\nb..r...r\n", "a stroke of the auto mode makes a new tile");
    studio_doc(&s_studio)->tile_how = PIXEL_TILE_MANUAL;
    dragged(2u, 7, 0, 7, 0, 0u);
    sprite = studio_sprite(&s_studio);
    PixelImage *const map = pixel_tilemap(sprite, 0u, 0u);
    check_that((map->width == 2u) && (map->height == 1u), "the tilemap has a word for each tile");
    pixel_image_free(map);
    sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    check_that(pixel_layer_untiled(sprite, 0u), "a tilemap becomes a layer of pixels");
    rows_checked("r...r..b\n.r...r..\n..r...r.\nb..r...r\n", "the pixels stay");
}

// A tilemap of three tiles whose middle one goes away. Its place must stay empty between the other two
static void empties_checked(void)
{
    begun(3u, 2u, STUDIO_PENCIL);
    dragged(0u, 0, 0, 0, 0, 0u);
    dragged(0u, 1, 1, 1, 1, 0u);
    dragged(2u, 2, 0, 2, 0, 0u);
    PixelSprite *const sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    check_that(pixel_layer_tiled(sprite, 0u, 1u, 2u), "a layer becomes a tilemap of three tiles");
    rows_checked("r.b\n.r.\n", "the tilemap shows its three tiles");
    studio_doc(&s_studio)->tile_how = PIXEL_TILE_AUTO;
    s_studio.tool = STUDIO_ERASER;
    dragged(0u, 1, 0, 1, 1, 0u);
    rows_checked("r.b\n...\n", "the place of a tile that goes away is empty");
}

// the blocks that the cel of the sprite has
static unsigned int blocks_counted(void)
{
    const PixelImage *const image = pixel_cel(studio_sprite(&s_studio), 0u, 0u).image;
    const unsigned int blocks = pixel_image_blocks(image);
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        count += (image->block[at] != EMBED_NULL) ? 1u : 0u;
    }
    return count;
}

// the word of the frame at x, y, without the other pixels of the frame
static Color color_at(int x, int y)
{
    const PixelCel cel = pixel_cel(studio_sprite(&s_studio), 0u, 0u);
    return pixel_image_at(cel.image, x - cel.x, y - cel.y, 0u);
}

// The largest canvas costs what is on it. Two strokes at its two ends have two blocks, and a fill of the rest has one
static void huge_checked(unsigned int width, unsigned int height)
{
    const int end = (int)width - 1;
    const int foot = (int)height - 1;
    begun(width, height, STUDIO_PENCIL);
    dragged(0u, 0, 0, 9, 0, 0u);
    dragged(0u, end, foot, end - 9, foot, 0u);
    check_that(blocks_counted() == 2u, "two strokes on the largest canvas have two blocks");
    check_that((color_at(9, 0) == RED) && (color_at(10, 0) == 0u) && (color_at(end, foot) == RED),
               "both strokes are where they went");
    s_studio.tool = STUDIO_BUCKET;
    dragged(2u, end / 2, foot / 2, end / 2, foot / 2, 0u);
    check_that((color_at(10, 0) == BLUE) && (color_at(0, foot) == BLUE) && (color_at(9, 0) == RED) &&
                   (color_at(end, foot) == RED),
               "a fill goes round both strokes");
    const PixelImage *const image = pixel_cel(studio_sprite(&s_studio), 0u, 0u).image;
    const unsigned int columns = image->columns;
    check_that((image->block[1] != EMBED_NULL) && (image->block[1] == image->block[columns]),
               "the filled blocks are one block");
    check_that(studio_walked(&s_studio, -1) && (color_at(10, 0) == 0u) && (blocks_counted() == 2u),
               "undo takes the fill away");
}

// a stroke makes the blocks that it touches, and the state before it has the others too
static void blocks_checked(void)
{
    begun(PIXEL_BLOCK * 4u, PIXEL_BLOCK * 4u, STUDIO_RECTANGLE_FILLED);
    dragged(0u, 3, 3, 250, 250, 0u);
    PixelImage *const before = pixel_image_held(pixel_cel(studio_sprite(&s_studio), 0u, 0u).image);
    s_studio.tool = STUDIO_PENCIL;
    dragged(2u, 70, 70, 80, 70, 0u);
    const PixelImage *const after = pixel_cel(studio_sprite(&s_studio), 0u, 0u).image;
    unsigned int changed = 0u;
    for (unsigned int at = 0u; at < pixel_image_blocks(after); at += 1u)
    {
        changed += (after->block[at] != before->block[at]) ? 1u : 0u;
    }
    check_that((pixel_image_blocks(after) == 16u) && (changed == 1u), "a stroke copies the block that it touches");
    pixel_image_free(before);
}

static void frames_checked(void)
{
    begun(2u, 1u, STUDIO_PENCIL);
    dragged(0u, 0, 0, 0, 0, 0u);
    PixelSprite *sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    check_that(pixel_frames_opened(sprite, 1u, 2u) && (sprite->frames == 3u), "two new frames");
    (void)pixel_tag_added(sprite, 0u, &(PixelTag){.to = 2u, .direction = PIXEL_PING_PONG});
    unsigned int frame = 0u;
    int way = 0;
    unsigned int seen = 0u;
    for (unsigned int at = 0u; at < 6u; at += 1u)
    {
        seen = (seen * 10u) + frame;
        frame = studio_frame_next(sprite, frame, 0u, &way);
    }
    check_that(seen == 12101u, "a ping-pong goes there and back");
    check_that(pixel_layers_opened(sprite, 1u, 2u), "two new layers");
    PixelLayer group = pixel_layer(sprite, 1u);
    group.type = PIXEL_LAYER_GROUP;
    pixel_layer_put(sprite, 1u, &group);
    PixelLayer inside = pixel_layer(sprite, 2u);
    inside.level = 1u;
    pixel_layer_put(sprite, 2u, &inside);
    check_that((pixel_layer_parent(sprite, 2u) == 1u) && (pixel_layer_end(sprite, 1u) == 3u),
               "a group holds its layer");
    pixel_layer_flagged(sprite, 1u, 0u, PIXEL_VISIBLE);
    check_that(!pixel_layer_has(sprite, 2u, PIXEL_VISIBLE), "a hidden group hides its layers");
    s_studio.active = 0u;
    studio_doc(&s_studio)->layer = 2u;
    s_studio.failed = 0u;
    dragged(0u, 1, 0, 1, 0, 0u);
    check_that((s_studio.failed != 0u) && (s_studio.said == STUDIO_SAY_LAYER_HIDDEN),
               "a stroke on a hidden layer is a refusal");
    pixel_layers_closed(sprite, 1u, 2u);
    studio_settled(&s_studio);
    check_that((sprite->layers == 1u) && (studio_doc(&s_studio)->layer == 0u),
               "the active layer stays inside the sprite");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    studio_begun(&s_studio);
    tools_checked();
    history_checked();
    selection_checked();
    outline_checked();
    despeckle_checked();
    modes_checked();
    tiles_checked();
    empties_checked();
    huge_checked(16384u, 16384u);
    // the blocks of a fill are one block where the sides are whole blocks
    huge_checked(PIXEL_SIDE - (PIXEL_SIDE % PIXEL_BLOCK), 4096u);
    blocks_checked();
    frames_checked();
    studio_ended(&s_studio);
    return check_ended();
}
