// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_float_test.c: the check of the clipboard and of the pixels that float over a layer (studio_float.c). The turns
// of a picture (pixel_turn.c) and a text as pixels (studio_text.c) have their parts too
#include "studio_draws.h"

// a row of red, green and blue from x, y
static void three_drawn(int x, int y)
{
    const Color fore = s_studio.fore;
    const unsigned int tool = s_studio.tool;
    const Color colors[3] = {RED, GREEN, BLUE};
    s_studio.tool = STUDIO_PENCIL;
    for (int at = 0; at < 3; at += 1)
    {
        s_studio.fore = colors[at];
        dragged(BUTTON_FORE, x + at, y, x + at, y, 0u);
    }
    s_studio.fore = fore;
    s_studio.tool = tool;
}

static void landed(void)
{
    studio_float_drawn(&s_studio);
    studio_float_landed(&s_studio);
}

static void lift_checked(void)
{
    begun(5u, 2u, STUDIO_PENCIL);
    check_that(!studio_lifted(&s_studio, 0), "an empty cel has no pixels to lift");
    refusal_checked(STUDIO_SAY_CEL_EMPTY, "and the session says so");
    three_drawn(0, 0);
    const unsigned int states = studio_doc(&s_studio)->count;
    check_that(studio_lifted(&s_studio, 0) && (s_studio.floating.turn.width == 3.0f) &&
                   (s_studio.floating.turn.height == 1.0f),
               "with no selection the box of the pixels lifts");
    studio_float_landed(&s_studio);
    check_that((studio_doc(&s_studio)->count == states) && (s_studio.floating.active == 0u),
               "pixels that did not move make no state");
    (void)studio_lifted(&s_studio, 0);
    s_studio.floating.turn.y = 1.0f;
    landed();
    rows_checked(".....\nrgb..\n", "the lifted pixels move");
    check_that(studio_sprite(&s_studio)->mask == EMBED_NULL, "and no selection comes of it");
    (void)studio_lifted(&s_studio, 1);
    s_studio.floating.turn.y = 0.0f;
    landed();
    rows_checked("rgb..\nrgb..\n", "a copy leaves the pixels under it");
    mask_checked("###..\n.....\n", "and the copy is the selection");
    (void)studio_lifted(&s_studio, 0);
    s_studio.floating.turn.x = 2.0f;
    studio_float_drawn(&s_studio);
    studio_float_dropped(&s_studio);
    rows_checked("rgb..\nrgb..\n", "floating pixels that go away change nothing");
    pixel_layer_flagged(studio_sprite(&s_studio), 0u, 0u, PIXEL_VISIBLE);
    check_that(!studio_lifted(&s_studio, 0), "a hidden layer has no pixels to lift");
    refusal_checked(STUDIO_SAY_LAYER_HIDDEN, "and the session says why");
}

// the row of three pixels in the middle of 5 by 5 after the turn that the caller made
static void turn_checked(PixelTurn turn, const char *required, const char *what)
{
    begun(5u, 5u, STUDIO_PENCIL);
    three_drawn(1, 2);
    (void)studio_lifted(&s_studio, 0);
    turn.pivot_x = 0.5f;
    turn.pivot_y = 0.5f;
    s_studio.floating.turn = turn;
    landed();
    rows_checked(required, what);
}

static void turns_checked(void)
{
    const PixelTurn still = {.x = 1.0f, .y = 2.0f, .width = 3.0f, .height = 1.0f};
    PixelTurn turn = still;
    turn.flip_x = 1u;
    turn_checked(turn, ".....\n.....\n.bgr.\n.....\n.....\n", "a flip turns the row round");
    turn = still;
    turn.angle = 90.0f;
    turn_checked(turn, ".....\n..r..\n..g..\n..b..\n.....\n", "a quarter of a turn goes clockwise");
    turn.method = PIXEL_ROTSPRITE;
    turn_checked(turn, ".....\n..r..\n..g..\n..b..\n.....\n", "and so it does by the method of RotSprite");
    turn = still;
    turn.y = 1.0f;
    turn.height = 3.0f;
    turn_checked(turn, ".....\n.rgb.\n.rgb.\n.rgb.\n.....\n", "a higher box has each pixel three times");
    turn.flip_y = 1u;
    turn.method = PIXEL_BILINEAR;
    turn_checked(turn, ".....\n.rgb.\n.rgb.\n.rgb.\n.....\n", "the bilinear method keeps a color among its own");
    turn = still;
    turn.width = 0.0f;
    turn_checked(turn, ".....\n.....\n.....\n.....\n.....\n", "a box of no width draws nothing");
}

static void scales_checked(void)
{
    begun(4u, 1u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    dragged(BUTTON_BACK, 2, 0, 3, 0, 0u);
    const PixelSprite *const sprite = studio_sprite(&s_studio);
    const PixelImage *const image = pixel_cel(sprite, 0u, 0u).image;
    PixelImage *const small = pixel_scaled(sprite, image, 2u, 1u, PIXEL_NEAREST);
    check_that((pixel_image_at(small, 0, 0, 0u) == RED) && (pixel_image_at(small, 1, 0, 0u) == BLUE),
               "a smaller picture takes the nearest pixels");
    pixel_image_free(small);
    PixelImage *const mixed = pixel_scaled(sprite, image, 1u, 1u, PIXEL_BILINEAR);
    check_that(pixel_image_at(mixed, 0, 0, 0u) == 0xff800080u, "the bilinear method mixes the two in the middle");
    pixel_image_free(mixed);
    PixelImage *const large = pixel_scaled(sprite, image, 8u, 2u, PIXEL_ROTSPRITE);
    check_that((large->width == 8u) && (large->height == 2u) && (pixel_image_at(large, 3, 1, 0u) == RED) &&
                   (pixel_image_at(large, 4, 0, 0u) == BLUE),
               "RotSprite keeps the two colors of a larger picture");
    pixel_image_free(large);
}

// ---- the clipboard ----

static void copies_checked(void)
{
    begun(4u, 2u, STUDIO_PENCIL);
    studio_clip_free(&s_studio.clip);
    check_that(!studio_pasted(&s_studio, 0, 0, 0), "an empty clipboard pastes nothing");
    refusal_checked(STUDIO_SAY_CLIPBOARD_EMPTY, "and the session says so");
    check_that(!studio_copied(&s_studio, 0), "an empty cel copies nothing");
    refusal_checked(STUDIO_SAY_COPY_NONE, "and the session says so");
    three_drawn(0, 0);
    check_that(studio_copied(&s_studio, 0) && (s_studio.clip.kind == STUDIO_CLIP_IMAGE) &&
                   (s_studio.clip.image->width == 3u),
               "a copy has the box of the pixels");
    PixelSprite *sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    (void)pixel_layers_opened(sprite, 1u, 1u);
    studio_doc(&s_studio)->layer = 1u;
    check_that(studio_pasted(&s_studio, 1, 1, 1), "a paste goes to a place");
    studio_float_landed(&s_studio);
    rows_checked("rgb.\n.rgb\n", "on the active layer");
    pixel_select_put(studio_sprite(&s_studio), EMBED_NULL);
    check_that(studio_copied(&s_studio, 1) && (s_studio.clip.image->width == 4u) && (s_studio.clip.image->height == 2u),
               "a merged copy has each layer");
    sprite = studio_sprite(&s_studio);
    PixelLayer group = pixel_layer(sprite, 1u);
    group.type = PIXEL_LAYER_GROUP;
    pixel_layer_put(sprite, 1u, &group);
    check_that(!studio_copied(&s_studio, 0), "a group has no pixels to copy");
    refusal_checked(STUDIO_SAY_LAYER_EMPTY, "and the session says so");
    check_that(!studio_pasted(&s_studio, 0, 0, 1), "and a paste does not go into it");
    refusal_checked(STUDIO_SAY_LAYER_GROUP, "for the same reason");
    PixelImage *const image = pixel_image_made(1u, 1u, RED);
    check_that(!studio_image_floated(&s_studio, image, 0, 0), "nor does a picture");
    studio_doc(&s_studio)->range = (StudioRange){.kind = STUDIO_RANGE_FRAMES};
    check_that(studio_copied(&s_studio, 0) && (s_studio.clip.kind == STUDIO_CLIP_RANGE) &&
                   (s_studio.clip.range.kind == STUDIO_RANGE_FRAMES) && (s_studio.clip.sprite->layers == 2u),
               "a copy of the timeline has the cels of its range");
    check_that(!studio_pasted(&s_studio, 0, 0, 0), "cels do not paste as pixels");
    studio_clip_free(&s_studio.clip);
    studio_closed(&s_studio, 0u);
    check_that(!studio_copied(&s_studio, 0), "with no open sprite nothing copies");
}

// colors pasted into a sprite with a palette become its nearest ones
static void indexed_checked(void)
{
    begun(3u, 1u, STUDIO_PENCIL);
    three_drawn(0, 0);
    (void)studio_copied(&s_studio, 0);
    PixelSprite *const sprite = sprite_begun(3u, 1u, PIXEL_INDEXED, STUDIO_PENCIL);
    (void)pixel_palette_sized(sprite, 3u);
    sprite->palette[1] = RED;
    sprite->palette[2] = BLUE;
    check_that(studio_pasted(&s_studio, 0, 0, 0), "colors paste into a sprite with a palette");
    studio_float_landed(&s_studio);
    check_that((flat_at(0u, 0, 0) == RED) && (flat_at(0u, 2, 0) == BLUE) && (flat_at(0u, 1, 0) != GREEN),
               "as the colors that it has");
    studio_clip_free(&s_studio.clip);
}

// ---- a turn of a range of cels ----

static void range_checked(void)
{
    begun(4u, 1u, STUDIO_PENCIL);
    PixelSprite *sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    (void)pixel_frames_opened(sprite, 1u, 3u);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    studio_doc(&s_studio)->frame = 1u;
    dragged(BUTTON_BACK, 0, 0, 0, 0, 0u);
    // the frame 2 has the cel of the frame 1
    sprite = studio_edit(&s_studio, STUDIO_EDIT_OPEN);
    PixelCel linked = pixel_cel(sprite, 0u, 1u);
    linked.link = 1u;
    pixel_cel_changed(sprite, 0u, 1u, &linked);
    linked.image = pixel_image_held(linked.image);
    pixel_cel_changed(sprite, 0u, 2u, &linked);
    studio_doc(&s_studio)->frame = 0u;
    studio_doc(&s_studio)->range = (StudioRange){.kind = STUDIO_RANGE_LAYERS};
    check_that(studio_lifted(&s_studio, 0), "the pixels of a range lift");
    s_studio.floating.turn.x += 2.0f;
    landed();
    frame_checked(0u, "..r.\n", "the active cel moves");
    frame_checked(1u, "..b.\n", "and another cel of the range by the same way");
    frame_checked(2u, "..b.\n", "a linked cel moves one time");
    frame_checked(3u, "....\n", "and an empty one stays empty");
}

// ---- the text ----

static void text_checked(void)
{
    begun(64u, 64u, STUDIO_TEXT);
    s_studio.text = (StudioText){.size = 16u};
    check_that(studio_text_put(&s_studio, "H", 4, 4), "a text becomes floating pixels");
    const PixelTurn one = s_studio.floating.turn;
    studio_float_landed(&s_studio);
    unsigned int red = 0u;
    unsigned int other = 0u;
    for (int at = 0; at < (64 * 64); at += 1)
    {
        const Color color = flat_at(0u, at % 64, at / 64);
        red += (color == RED) ? 1u : 0u;
        other += ((color != RED) && (color != 0u)) ? 1u : 0u;
    }
    check_that((red > 8u) && (other == 0u), "a text that is not smooth has whole pixels alone");
    check_that(studio_text_put(&s_studio, "HH", 4, 4) && (s_studio.floating.turn.width > one.width) &&
                   (s_studio.floating.turn.height == one.height),
               "two letters are wider and no higher");
    studio_float_dropped(&s_studio);
    check_that(studio_text_put(&s_studio, "H\nH", 4, 4) && (s_studio.floating.turn.width == one.width) &&
                   (s_studio.floating.turn.height > (one.height * 1.5f)),
               "a line feed begins a line under the first one");
    studio_float_dropped(&s_studio);
    s_studio.text = (StudioText){.size = 24u, .face = STUDIO_FACE_MONO, .bold = 1u, .italic = 1u, .smooth = 1u};
    check_that(studio_text_put(&s_studio, "S", 0, 0) && (s_studio.floating.turn.height > one.height),
               "a larger text is higher");
    unsigned int shares = 0u;
    const PixelImage *const image = s_studio.floating.image;
    for (unsigned int at = 0u; at < (image->width * image->height); at += 1u)
    {
        // the sides of a letter fit an int
        const unsigned int alpha =
            ALPHA_OF(pixel_image_at(image, (int)(at % image->width), (int)(at / image->width), 0u));
        shares += ((alpha != 0u) && (alpha != 255u)) ? 1u : 0u;
    }
    check_that(shares != 0u, "a smooth text has shares of pixels at its sides");
    studio_float_dropped(&s_studio);
}

static void text_refusals_checked(void)
{
    begun(8u, 8u, STUDIO_TEXT);
    s_studio.text = (StudioText){.size = 16u};
    check_that(!studio_text_put(&s_studio, " ", 0, 0), "a text of spaces has no pixels");
    refusal_checked(STUDIO_SAY_TEXT_EMPTY, "and the session says so");
    check_that(!studio_text_put(&s_studio, "", 0, 0), "an empty text has none too");
    refusal_checked(STUDIO_SAY_TEXT_EMPTY, "for the same reason");
    s_studio.text.face = STUDIO_FACE_FILE;
    check_that(!studio_text_put(&s_studio, "H", 0, 0), "a font with no path does not read");
    refusal_checked(STUDIO_SAY_FONT_UNREAD, "and the session says so");
    static const char s_path[] = "no_font.ttf";
    static const char s_bytes[] = "this file is no font";
    check_that(platform_file_written(s_path, s_bytes, EMBED_SIZEOF(s_bytes)) != 0, "a file that is no font");
    pixel_name_put(s_studio.text.font, STUDIO_PATH, s_path);
    check_that(!studio_text_put(&s_studio, "H", 0, 0), "does not read as one");
    refusal_checked(STUDIO_SAY_FONT_UNREAD, "and the session says so");
    s_studio.text = (StudioText){.size = 16u};
    pixel_layer_flagged(studio_sprite(&s_studio), 0u, 0u, PIXEL_EDITABLE);
    check_that(!studio_text_put(&s_studio, "H", 0, 0), "a locked layer takes no text");
    refusal_checked(STUDIO_SAY_LAYER_LOCKED, "and the session says why");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    lift_checked();
    turns_checked();
    scales_checked();
    copies_checked();
    indexed_checked();
    range_checked();
    text_checked();
    text_refusals_checked();
    studio_ended(&s_studio);
    return check_ended();
}
