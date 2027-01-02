// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_sprite_test.c: the check of the records of a sprite (pixel_sprite.c) and of its tiles (pixel_tile.c). It also
// checks what a change of the canvas does to the slices, the selection and the tiles (pixel_canvas.c)
#include "studio_draws.h"

// a sprite of layers of one pixel, where the layer `at` has the color `at` of red, green and blue at the place `at`
static PixelSprite *layers_begun(unsigned int layers)
{
    static const Color s_colors[3] = {RED, GREEN, BLUE};
    PixelSprite *const sprite = sprite_begun(3u, 1u, PIXEL_RGB, STUDIO_PENCIL);
    (void)pixel_layers_opened(sprite, 1u, layers - 1u);
    for (unsigned int at = 0u; at < layers; at += 1u)
    {
        // the count of the layers is 3 at most
        pixel_cel_put(sprite, at, 0u, pixel_image_made(1u, 1u, s_colors[at]), (int)at, 0);
    }
    return sprite;
}

static Color layer_color(const PixelSprite *sprite, unsigned int layer, unsigned int frame)
{
    const PixelImage *const image = pixel_cel(sprite, layer, frame).image;
    return (image != EMBED_NULL) ? pixel_image_at(image, 0, 0, 0u) : 0u;
}

static void layers_checked(void)
{
    PixelSprite *const sprite = layers_begun(3u);
    PixelLayer group = pixel_layer(sprite, 0u);
    group.type = PIXEL_LAYER_GROUP;
    pixel_layer_put(sprite, 0u, &group);
    PixelLayer inside = pixel_layer(sprite, 1u);
    inside.level = 1u;
    pixel_layer_put(sprite, 1u, &inside);
    check_that(!pixel_layers_moved(sprite, 0u, 1u, 0u), "a group does not move into itself");
    check_that(pixel_layers_moved(sprite, 0u, 3u, 0u) && (layer_color(sprite, 0u, 0u) == BLUE) &&
                   (layer_color(sprite, 1u, 0u) == RED) && (layer_color(sprite, 2u, 0u) == GREEN) &&
                   (pixel_layer_parent(sprite, 2u) == 1u),
               "a group moves with its layers and their cels");
    check_that(pixel_layers_moved(sprite, 1u, 0u, 0u) && (layer_color(sprite, 0u, 0u) == RED) &&
                   (layer_color(sprite, 2u, 0u) == BLUE),
               "and back down");
    check_that(pixel_layers_moved(sprite, 2u, 3u, 1u) && (pixel_layer_parent(sprite, 2u) == 0u),
               "a layer goes into the group under it and stays at its place");
    check_that((pixel_layer(sprite, 9u).opacity == 0u) && (pixel_cel(sprite, 0u, 9u).image == EMBED_NULL),
               "a record past the end reads as nothing");
}

static void frames_checked(void)
{
    PixelSprite *const sprite = layers_begun(1u);
    (void)pixel_frames_opened(sprite, 1u, 4u);
    pixel_cel_put(sprite, 0u, 4u, pixel_image_made(1u, 1u, BLUE), 0, 0);
    pixel_duration_put(sprite, 4u, 30u);
    const unsigned int spans[4][2] = {{0u, 1u}, {1u, 2u}, {2u, 4u}, {3u, 3u}};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        (void)pixel_tag_added(sprite, at, &(PixelTag){.from = spans[at][0], .to = spans[at][1]});
        (void)pixel_slice_added(sprite, at, &(PixelSlice){.frame = at + 1u, .box = {0, 0, 1, 1}});
    }
    pixel_frames_moved(sprite, 4u, 1u, 1u);
    check_that((layer_color(sprite, 0u, 1u) == BLUE) && (pixel_duration(sprite, 1u) == 30u) &&
                   (layer_color(sprite, 0u, 4u) == 0u),
               "a frame moves with its cels and its time");
    pixel_frames_moved(sprite, 1u, 1u, 2u);
    check_that(layer_color(sprite, 0u, 1u) == BLUE, "a frame that goes to its own place stays");
    pixel_frames_closed(sprite, 2u, 2u);
    check_that((sprite->frames == 3u) && (sprite->tags == 3u), "two frames go away, and the tag inside them too");
    check_that((pixel_tag(sprite, 0u).to == 1u) && (pixel_tag(sprite, 1u).to == 1u) &&
                   (pixel_tag(sprite, 2u).from == 2u) && (pixel_tag(sprite, 2u).to == 2u),
               "the others end before them or begin after them");
    check_that((pixel_slice(sprite, 0u).frame == 1u) && (pixel_slice(sprite, 2u).frame == 2u) &&
                   (pixel_slice(sprite, 3u).frame == 2u),
               "and so do the slices");
    (void)pixel_frames_opened(sprite, 1u, 2u);
    check_that((pixel_tag(sprite, 0u).from == 0u) && (pixel_tag(sprite, 0u).to == 3u) &&
                   (pixel_slice(sprite, 0u).frame == 3u),
               "new frames move the tags and the slices after them");
    pixel_slice_removed(sprite, 0u);
    pixel_tag_removed(sprite, 0u);
    check_that((sprite->slices == 3u) && (sprite->tags == 2u) && (pixel_tag(sprite, 0u).from == 3u),
               "a slice and a tag go away");
}

static void cels_checked(void)
{
    PixelSprite *const sprite = layers_begun(1u);
    const unsigned long long before = pixel_sprite_bytes(sprite);
    (void)pixel_frames_opened(sprite, 1u, 1u);
    PixelCel cel = pixel_cel(sprite, 0u, 0u);
    cel.link = 1u;
    pixel_cel_changed(sprite, 0u, 0u, &cel);
    cel.image = pixel_image_held(cel.image);
    cel.opacity = 9u;
    pixel_cel_changed(sprite, 0u, 1u, &cel);
    pixel_cel_put(sprite, 0u, 0u, pixel_image_made(1u, 1u, GREEN), 2, 0);
    check_that((layer_color(sprite, 0u, 1u) == GREEN) && (pixel_cel(sprite, 0u, 1u).x == 2) &&
                   (pixel_cel(sprite, 0u, 1u).opacity == 9u),
               "a picture goes to each linked cel, and each keeps its opacity");
    pixel_cel_put(sprite, 0u, 0u, EMBED_NULL, 0, 0);
    check_that((layer_color(sprite, 0u, 0u) == 0u) && (layer_color(sprite, 0u, 1u) == GREEN) &&
                   (pixel_cel(sprite, 0u, 0u).link == 0u),
               "a cel made empty leaves its links");
    pixel_select_all(sprite);
    check_that(pixel_sprite_bytes(sprite) > before, "a sprite counts the bytes of its images and its selection");
    pixel_sprite_free(EMBED_NULL);
    PixelSprite *const places = sprite_begun(1u, 1u, PIXEL_INDEXED, STUDIO_PENCIL);
    (void)pixel_palette_sized(places, 1u);
    places->clear = 0u;
    check_that(pixel_palette_nearest(places, RED) == 0u, "a palette with the clear color alone has no nearer one");
}

// ---- the tiles ----

static embed_u32 map_word(int column, int row)
{
    const StudioDoc *const doc = studio_doc(&s_studio);
    PixelImage *const map = pixel_tilemap(studio_sprite(&s_studio), doc->layer, doc->frame);
    const embed_u32 word = pixel_image_at(map, column, row, 0u);
    pixel_image_free(map);
    return word;
}

static void map_word_put(PixelSprite *sprite, int column, int row, embed_u32 word)
{
    PixelImage *const map = pixel_tilemap(sprite, 0u, 0u);
    pixel_image_put(map, column, row, word);
    (void)pixel_tilemap_put(sprite, 0u, 0u, map);
    pixel_image_free(map);
}

// a sprite of 6 by 2 with three places of 2 by 2, the first and the second with the same tile
static PixelSprite *tiles_begun(void)
{
    begun(6u, 2u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    dragged(BUTTON_FORE, 2, 0, 2, 0, 0u);
    dragged(BUTTON_BACK, 4, 0, 5, 0, 0u);
    PixelSprite *const sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    (void)pixel_layer_tiled(sprite, 0u, 2u, 2u);
    return sprite;
}

static void modes_checked(void)
{
    PixelSprite *sprite = tiles_begun();
    map_word_put(sprite, 1, 0, 1u | PIXEL_TILE_D | PIXEL_TILE_X);
    studio_doc(&s_studio)->tile_how = PIXEL_TILE_MANUAL;
    // the place 0, 1 of the first tile is the place 3, 1 of the same one turned, as x and y change places and x flips
    dragged(BUTTON_BACK, 0, 1, 0, 1, 0u);
    rows_checked("r.brbb\nb.....\n", "a stroke of the manual mode changes the tile at each of its places");
    dragged(BUTTON_FORE, 3, 1, 3, 1, 0u);
    rows_checked("rrbrbb\nb..r..\n", "and a stroke on a turned place goes to its pixel before the turn");
    check_that((pixel_tileset(studio_sprite(&s_studio), 0u).count == 3u) && ((map_word(0, 0) & PIXEL_TILE_ID) == 1u),
               "the tiles stay the same ones");
    sprite = tiles_begun();
    studio_doc(&s_studio)->tile_how = PIXEL_TILE_STACK;
    dragged(BUTTON_BACK, 0, 1, 0, 1, 0u);
    sprite = studio_sprite(&s_studio);
    check_that((pixel_tileset(sprite, 0u).count == 4u) && (map_word(0, 0) == 3u) && (map_word(1, 0) == 1u),
               "a stroke of the stack mode adds a tile");
    studio_doc(&s_studio)->tile_how = PIXEL_TILE_AUTO;
    s_studio.tool = STUDIO_ERASER;
    s_studio.option[STUDIO_ERASER].brush.size = 1u;
    dragged(BUTTON_FORE, 0, 1, 0, 1, 0u);
    sprite = studio_sprite(&s_studio);
    check_that((map_word(0, 0) == map_word(1, 0)) && (pixel_tileset(sprite, 0u).count == 3u),
               "the auto mode finds an equal tile and takes away the one with no use");
    dragged(BUTTON_FORE, 4, 0, 5, 0, 0u);
    check_that((map_word(2, 0) == 0u) && (pixel_tileset(studio_sprite(&s_studio), 0u).count == 2u),
               "a place with no pixel left has no tile");
}

// Two linked maps and a third frame. A tile with no use goes away, and each map then names the tiles by their new
// places
static void cleaned_checked(void)
{
    PixelSprite *const sprite = tiles_begun();
    (void)pixel_frames_opened(sprite, 1u, 2u);
    map_word_put(sprite, 0, 0, 0u);
    map_word_put(sprite, 1, 0, 0u);
    PixelCel cel = pixel_cel(sprite, 0u, 0u);
    cel.link = 1u;
    pixel_cel_changed(sprite, 0u, 0u, &cel);
    cel.image = pixel_image_held(cel.image);
    pixel_cel_changed(sprite, 0u, 1u, &cel);
    frame_checked(1u, "....bb\n......\n", "a linked map shows its tile");
    pixel_tileset_cleaned(sprite, 0u);
    check_that(pixel_tileset(sprite, 0u).count == 2u, "the tile with no use goes away");
    frame_checked(0u, "....bb\n......\n", "the first map shows the same tile");
    frame_checked(1u, "....bb\n......\n", "and so does the linked one");
    check_that(pixel_cel(sprite, 0u, 0u).image == pixel_cel(sprite, 0u, 1u).image, "they stay one image");
    check_that(pixel_layer_untiled(sprite, 0u) && (pixel_layer(sprite, 0u).type == PIXEL_LAYER_IMAGE),
               "a tilemap with an empty frame becomes pixels");
    frame_checked(0u, "....bb\n......\n", "the first frame keeps them");
    frame_checked(2u, "......\n......\n", "and the empty one stays empty");
}

// ---- a change of the canvas ----

static int box_is(Rect box, int x, int y, int width, int height)
{
    return (box.x == x) && (box.y == y) && (box.width == width) && (box.height == height);
}

// A slice of 4 by 2 at 1, 1 of a canvas of 8 by 4 after the change. Its center is at 1, 0, and its pivot at 0, 1
static void slice_reshaped(const PixelReshape *shape, const int *required, const char *what)
{
    begun(8u, 4u, STUDIO_PENCIL);
    PixelSprite *const sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    const PixelSlice slice = {.flags = PIXEL_SLICE_CENTER | PIXEL_SLICE_PIVOT,
                              .box = {1, 1, 4, 2},
                              .center = {1, 0, 2, 1},
                              .pivot_x = 0,
                              .pivot_y = 1};
    (void)pixel_slice_added(sprite, 0u, &slice);
    const int done = pixel_reshaped(sprite, shape);
    const PixelSlice made = pixel_slice(sprite, 0u);
    check_that(done && box_is(made.box, required[0], required[1], required[2], required[3]) &&
                   box_is(made.center, required[4], required[5], required[6], required[7]) &&
                   (made.pivot_x == required[8]) && (made.pivot_y == required[9]),
               what);
}

static void slices_checked(void)
{
    slice_reshaped(&(PixelReshape){.kind = PIXEL_RESHAPE_PART, .part = {1, 0, 6, 4}},
                   (const int[10]){0, 1, 4, 2, 1, 0, 2, 1, 0, 1}, "a cut of the canvas moves a slice");
    slice_reshaped(&(PixelReshape){.kind = PIXEL_RESHAPE_FLIP_X}, (const int[10]){3, 1, 4, 2, 1, 0, 2, 1, 3, 1},
                   "a flip turns its pivot round inside it");
    slice_reshaped(&(PixelReshape){.kind = PIXEL_RESHAPE_FLIP_Y}, (const int[10]){1, 1, 4, 2, 1, 1, 2, 1, 0, 0},
                   "and so does one from top to bottom");
    slice_reshaped(&(PixelReshape){.kind = PIXEL_RESHAPE_RIGHT}, (const int[10]){1, 1, 2, 4, 1, 1, 1, 2, 0, 0},
                   "a turn to the right changes its sides");
    slice_reshaped(&(PixelReshape){.kind = PIXEL_RESHAPE_HALF}, (const int[10]){3, 1, 4, 2, 1, 1, 2, 1, 3, 0},
                   "half of a turn keeps them");
    slice_reshaped(&(PixelReshape){.kind = PIXEL_RESHAPE_LEFT}, (const int[10]){1, 3, 2, 4, 0, 1, 1, 2, 1, 3},
                   "and a turn to the left changes them too");
    slice_reshaped(&(PixelReshape){.kind = PIXEL_RESHAPE_SCALE, .part = {0, 0, 16, 8}, .method = PIXEL_NEAREST},
                   (const int[10]){2, 2, 8, 4, 2, 0, 4, 2, 0, 2}, "a scale makes each of its numbers larger");
}

static void parts_checked(void)
{
    PixelSprite *sprite = tiles_begun();
    pixel_select_all(sprite);
    check_that(pixel_reshaped(sprite, &(PixelReshape){.kind = PIXEL_RESHAPE_FLIP_X}), "a tilemap flips");
    rows_checked("bb.r.r\n......\n", "its pixels flip too");
    sprite = studio_sprite(&s_studio);
    check_that((pixel_layer(sprite, 0u).type == PIXEL_LAYER_TILEMAP) && (pixel_tileset(sprite, 0u).count == 3u),
               "with new tiles in place of the old ones");
    check_that(pixel_reshaped(sprite, &(PixelReshape){.kind = PIXEL_RESHAPE_PART, .part = {0, 0, 8, 2}}),
               "a wider canvas");
    mask_checked("######..\n######..\n", "the selection keeps its pixels");
    begun(2u, 1u, STUDIO_PENCIL);
    sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    pixel_cel_put(sprite, 0u, 0u, pixel_image_made(2u, 1u, RED), 0, 0);
    pixel_layer_flagged(sprite, 0u, PIXEL_BACKGROUND, 0u);
    (void)pixel_reshaped(sprite, &(PixelReshape){.kind = PIXEL_RESHAPE_PART, .part = {0, 0, 4, 1}, .back = BLUE});
    rows_checked("rrbb\n", "a background has no empty pixel on a wider canvas");
}

static void merged_checked(void)
{
    PixelSprite *sprite = layers_begun(2u);
    pixel_cel_put(sprite, 1u, 0u, pixel_image_made(1u, 1u, BLUE), 0, 0);
    PixelLayer over = pixel_layer(sprite, 1u);
    over.opacity = 128u;
    pixel_layer_put(sprite, 1u, &over);
    PixelCel cel = pixel_cel(sprite, 1u, 0u);
    cel.opacity = 128u;
    pixel_cel_changed(sprite, 1u, 0u, &cel);
    const Color shown = flat_at(0u, 0, 0);
    check_that(pixel_layer_merged(sprite, 1u) && (sprite->layers == 1u) && (flat_at(0u, 0, 0) == shown) &&
                   (shown != RED) && (shown != BLUE),
               "a merge keeps the opacity of the layer and of its cel");
    sprite = layers_begun(3u);
    pixel_layer_flagged(sprite, 0u, PIXEL_BACKGROUND, 0u);
    pixel_layer_flagged(sprite, 2u, 0u, PIXEL_VISIBLE);
    check_that(pixel_flattened(sprite, "one") && (sprite->layers == 1u) &&
                   ((pixel_layer(sprite, 0u).flags & PIXEL_BACKGROUND) != 0u),
               "a flat sprite keeps its background");
    check_that((flat_at(0u, 0, 0) == RED) && (flat_at(0u, 1, 0) == GREEN) && (flat_at(0u, 2, 0) != BLUE),
               "and a hidden layer is not in it");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    layers_checked();
    frames_checked();
    cels_checked();
    modes_checked();
    cleaned_checked();
    slices_checked();
    parts_checked();
    merged_checked();
    studio_ended(&s_studio);
    return check_ended();
}
