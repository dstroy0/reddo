// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_ase_test.c: the check of a whole sprite through the bytes of a file of Aseprite and back (pixel_ase.c). The
// sprite has what the check of the files leaves out: notes, groups, tiles, linked cels, keys of a slice and two modes
#include "memoria_operor/memoria_operor.h"
#include "studio_draws.h"

// a field of the head of a file: its flags, the grid and the sides of a pixel
#define HEAD_FLAGS 14u
#define HEAD_RATIO 34u
#define HEAD_GRID 40u

// the sprite as the bytes of a file, in a cell with bytes of 0 after them. The caller frees it
static unsigned char *bytes_of(const PixelSprite *sprite, unsigned long long *length)
{
    Reddo2dShadow out;
    pixel_out_begun(&out);
    const int written = pixel_ase_written(sprite, &out);
    *length = written ? reddo2d_shadow_size(&out) : 0ULL;
    unsigned char *const bytes = (unsigned char *)pixel_cell(*length + 8ULL);
    (void)reddo2d_shadow_read(&out, 0ULL, bytes, *length);
    reddo2d_shadow_ended(&out);
    return bytes;
}

// the sprite through a file, open as the only one
static const PixelSprite *through(const PixelSprite *sprite)
{
    unsigned long long length = 0ULL;
    unsigned char *const bytes = bytes_of(sprite, &length);
    PixelSprite *const read = pixel_ase_read(bytes, length);
    pixel_cell_free(bytes);
    while (s_studio.docs != 0u)
    {
        studio_closed(&s_studio, 0u);
    }
    (void)studio_opened(&s_studio, read, "", "file");
    return read;
}

static int note_is(const PixelNote *note, Color color, const char *text)
{
    return (note->color == color) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = note->text, .other = text, .cap = PIXEL_TEXT);
}

static PixelNote note_of(Color color, const char *text)
{
    PixelNote note = {.color = color};
    pixel_name_put(note.text, PIXEL_TEXT, text);
    return note;
}

static void notes_checked(void)
{
    PixelSprite *const sprite = sprite_begun(4u, 2u, PIXEL_RGB, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 1, 1, 0u);
    PixelSprite *const from = studio_sprite(&s_studio);
    check_that(from != sprite, "a stroke makes a new state");
    from->note = note_of(RED, "the sprite");
    from->ratio_x = 2u;
    from->grid = (Rect){-3, 4, 8, 9};
    PixelLayer layer = pixel_layer(from, 0u);
    layer.note = note_of(0x80102030u, "");
    pixel_layer_put(from, 0u, &layer);
    PixelCel cel = pixel_cel(from, 0u, 0u);
    cel.note = note_of(0u, "the cel");
    cel.z = -2;
    pixel_cel_changed(from, 0u, 0u, &cel);
    PixelTag tag = {.direction = PIXEL_REVERSE, .repeat = 3u, .note = note_of(BLUE, "one"), .name = "first"};
    (void)pixel_tag_added(from, 0u, &tag);
    tag = (PixelTag){.note = note_of(GREEN, "two"), .name = "second"};
    (void)pixel_tag_added(from, 1u, &tag);
    const PixelSprite *const read = through(from);
    check_that(read != EMBED_NULL, "a sprite with notes goes through a file");
    check_that(note_is(&read->note, RED, "the sprite") && (read->ratio_x == 2u) && (read->ratio_y == 1u) &&
                   (read->grid.x == -3) && (read->grid.width == 8) && (read->grid.height == 9),
               "the sprite keeps its note, the sides of a pixel and its grid");
    const PixelLayer put = pixel_layer(read, 0u);
    const PixelCel shown = pixel_cel(read, 0u, 0u);
    check_that(note_is(&put.note, 0x80102030u, "") && note_is(&shown.note, 0u, "the cel") && (shown.z == -2),
               "a layer and a cel keep theirs");
    const PixelTag one = pixel_tag(read, 0u);
    const PixelTag two = pixel_tag(read, 1u);
    check_that(note_is(&one.note, BLUE, "one") && note_is(&two.note, GREEN, "two") && (one.repeat == 3u) &&
                   (one.direction == PIXEL_REVERSE),
               "and so does each tag");
}

static void groups_checked(void)
{
    begun(4u, 2u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 3, 0, 0u);
    PixelSprite *const from = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    (void)pixel_layers_opened(from, 0u, 1u);
    PixelLayer group = pixel_layer(from, 0u);
    group.type = PIXEL_LAYER_GROUP;
    group.opacity = 128u;
    pixel_layer_put(from, 0u, &group);
    PixelLayer inside = pixel_layer(from, 1u);
    inside.level = 1u;
    inside.opacity = 200u;
    inside.blend = 1u;
    pixel_layer_put(from, 1u, &inside);
    const PixelSprite *read = through(from);
    check_that((read->layers == 2u) && (pixel_layer(read, 0u).type == PIXEL_LAYER_GROUP) &&
                   (pixel_layer(read, 0u).opacity == 128u) && (pixel_layer_parent(read, 1u) == 0u) &&
                   (pixel_layer(read, 1u).opacity == 200u) && (pixel_layer(read, 1u).blend == 1u),
               "a group keeps its layer and its opacity");
    // an early file says nothing of the opacity of a layer
    unsigned long long length = 0ULL;
    unsigned char *const bytes = bytes_of(read, &length);
    bytes[HEAD_FLAGS] = 0u;
    bytes[HEAD_RATIO] = 0u;
    bytes[HEAD_RATIO + 1u] = 0u;
    bytes[HEAD_GRID] = 0u;
    bytes[HEAD_GRID + 2u] = 0u;
    PixelSprite *const early = pixel_ase_read(bytes, length);
    check_that((early != EMBED_NULL) && (pixel_layer(early, 0u).opacity == 255u) &&
                   (pixel_layer(early, 1u).opacity == 255u) && (early->ratio_x == 1u) && (early->ratio_y == 1u) &&
                   (early->grid.width == 16) && (early->grid.height == 16),
               "the numbers that an early file leaves out have their first values");
    pixel_sprite_free(early);
    check_that(pixel_ase_read(bytes, 100ULL) == EMBED_NULL, "a file shorter than its head does not read");
    bytes[4] = 0u;
    check_that(pixel_ase_read(bytes, length) == EMBED_NULL, "nor does one with another mark");
    pixel_cell_free(bytes);
}

static void linked_checked(void)
{
    begun(4u, 1u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 1, 0, 2, 0, 0u);
    PixelSprite *const from = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    (void)pixel_frames_opened(from, 1u, 2u);
    from->links = 1u;
    PixelCel cel = pixel_cel(from, 0u, 0u);
    cel.link = 1u;
    cel.opacity = 128u;
    pixel_cel_changed(from, 0u, 0u, &cel);
    for (unsigned int frame = 1u; frame < 3u; frame += 1u)
    {
        PixelCel other = cel;
        other.image = pixel_image_held(cel.image);
        pixel_cel_changed(from, 0u, frame, &other);
    }
    const PixelSprite *const read = through(from);
    check_that((read->frames == 3u) && (pixel_cel(read, 0u, 1u).link != 0u) &&
                   (pixel_cel(read, 0u, 1u).link == pixel_cel(read, 0u, 2u).link) &&
                   (pixel_cel(read, 0u, 0u).image == pixel_cel(read, 0u, 2u).image),
               "the linked cels of a file are one image");
    check_that((pixel_cel(read, 0u, 2u).x == 1) && (pixel_cel(read, 0u, 2u).opacity == 128u),
               "each has the place and the opacity of the first");
}

static void tiles_checked(void)
{
    begun(4u, 2u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    PixelSprite *const from = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    check_that(pixel_layer_tiled(from, 0u, 2u, 2u), "a layer of tiles");
    PixelTileset set = pixel_tileset(from, 0u);
    pixel_name_put(set.name, PIXEL_NAME, "stones");
    set.base = 5;
    pixel_tileset_put(from, 0u, &set);
    PixelImage *const map = pixel_tilemap(from, 0u, 0u);
    pixel_image_put(map, 1, 0, 1u | PIXEL_TILE_X | PIXEL_TILE_Y);
    (void)pixel_tilemap_put(from, 0u, 0u, map);
    pixel_image_free(map);
    rows_checked("r...\n...r\n", "a tile and the same one turned round");
    const PixelSprite *const read = through(from);
    rows_checked("r...\n...r\n", "a tilemap goes through a file with its flips");
    const PixelTileset kept = pixel_tileset(read, 0u);
    check_that((pixel_layer(read, 0u).type == PIXEL_LAYER_TILEMAP) && (kept.count == 2u) && (kept.base == 5) &&
                   (kept.width == 2u) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = kept.name, .other = "stones", .cap = PIXEL_NAME),
               "the tileset keeps its tiles, its first number and its name");
}

static void slices_checked(void)
{
    begun(8u, 8u, STUDIO_PENCIL);
    PixelSprite *const from = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    (void)pixel_frames_opened(from, 1u, 2u);
    PixelSlice slice = {.flags = PIXEL_SLICE_CENTER | PIXEL_SLICE_PIVOT,
                        .box = {1, 1, 6, 5},
                        .center = {2, 1, 2, 3},
                        .pivot_x = 3,
                        .pivot_y = -4,
                        .note = note_of(GREEN, "a door"),
                        .name = "door"};
    (void)pixel_slice_added(from, 0u, &slice);
    const unsigned int group = pixel_slice(from, 0u).group;
    slice.frame = 2u;
    slice.box.x = 2;
    (void)pixel_slice_added(from, 1u, &slice);
    slice.group = group;
    pixel_slice_put(from, 1u, &slice);
    (void)pixel_slice_added(from, 2u, &(PixelSlice){.box = {0, 0, 1, 1}, .name = "dot"});
    const PixelSprite *const read = through(from);
    const PixelSlice first = pixel_slice(read, 0u);
    const PixelSlice second = pixel_slice(read, 1u);
    check_that((read->slices == 3u) && (first.group == second.group) && (pixel_slice(read, 2u).group != first.group),
               "the two keys of one slice stay one group");
    check_that((first.center.width == 2) && (first.pivot_y == -4) && (second.frame == 2u) && (second.box.x == 2) &&
                   note_is(&first.note, GREEN, "a door"),
               "with their centers, their pivots, their frames and the note");
    check_that((studio_slice_at(read, 1u, 1, 1) == 0u) && (studio_slice_at(read, 2u, 1, 1) == PIXEL_NONE) &&
                   (studio_slice_at(read, 2u, 7, 5) == 1u),
               "a frame shows the last key before it");
}

static void modes_checked(void)
{
    PixelSprite *const gray = sprite_begun(3u, 1u, PIXEL_GRAY, STUDIO_PENCIL);
    PixelImage *const light = pixel_image_made(3u, 1u, 0u);
    pixel_image_row_put(light, 0u, 0u, 3u, (const embed_u32[3]){WHITE, BLACK, 0x80404040u});
    pixel_cel_put(gray, 0u, 0u, light, 0, 0);
    const PixelSprite *read = through(gray);
    check_that((read->mode == PIXEL_GRAY) && (flat_at(0u, 0, 0) == WHITE) && (flat_at(0u, 1, 0) == BLACK) &&
                   (flat_at(0u, 2, 0) == 0x80404040u),
               "a sprite of grays goes through a file");
    PixelSprite *const places = sprite_begun(3u, 1u, PIXEL_INDEXED, STUDIO_PENCIL);
    (void)pixel_palette_sized(places, 3u);
    places->palette[0] = RED;
    places->palette[1] = BLUE;
    places->palette[2] = GREEN;
    places->clear = 2u;
    PixelImage *const image = pixel_image_made(3u, 1u, 2u);
    pixel_image_put(image, 0, 0, 0u);
    pixel_image_put(image, 1, 0, 1u);
    pixel_cel_put(places, 0u, 0u, image, 0, 0);
    rows_checked("rb.\n", "a sprite with its clear color at the end of the palette");
    read = through(places);
    check_that((read->mode == PIXEL_INDEXED) && (read->clear == 2u) && (read->colors == 3u), "keeps it in a file");
    rows_checked("rb.\n", "and shows the same pixels");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    notes_checked();
    groups_checked();
    linked_checked();
    tiles_checked();
    slices_checked();
    modes_checked();
    studio_ended(&s_studio);
    return check_ended();
}
