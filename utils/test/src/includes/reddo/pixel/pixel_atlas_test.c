// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_atlas_test.c: the check of a sprite as an atlas for a game. The sprite has a frame with a square, a frame with
// a smaller one, and the first frame again. Its tags play forward, back, and there and back. The check reads the atlas
// and the page, and compares the box, the place, the time and the origin of each region
#include "../../../../../../includes/reddo/pixel/pixel_atlas.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

#define CHECK_TEXT 8192u
static char s_text[CHECK_TEXT];
static unsigned int s_pages;
static Color s_corner;

static int has(const char *part)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = CHECK_TEXT);
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_text,
                      .cap = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_text, .cap = CHECK_TEXT), .other = part,
                      .other_len = length, .other_cap = length) != 0;
}

// a frame of 8 by 6 with a square of the side `side` at `x`, `y`
static PixelImage *square_made(unsigned int side, int x, int y, Color color)
{
    PixelImage *const image = pixel_image_made(8u, 6u, 0u);
    for (unsigned int at = 0u; at < (side * side); at += 1u)
    {
        // the sides of the check are small numbers
        pixel_image_put(image, x + (int)(at % side), y + (int)(at / side), color);
    }
    return image;
}

static PixelSprite *sprite_made(void)
{
    PixelSprite *const sprite = pixel_sprite_plain(8u, 6u, PIXEL_RGB, 3u);
    pixel_cel_put(sprite, 0u, 0u, square_made(3u, 2, 1, 0xffff8800u), 0, 0);
    pixel_cel_put(sprite, 0u, 1u, square_made(2u, 5, 4, 0x800000ffu), 0, 0);
    pixel_cel_put(sprite, 0u, 2u, square_made(3u, 2, 1, 0xffff8800u), 0, 0);
    pixel_duration_put(sprite, 0u, 40u);
    pixel_duration_put(sprite, 1u, 50u);
    pixel_duration_put(sprite, 2u, 60u);
    return sprite;
}

// the page of the atlas. It is the PixelAtlasPage of the check
static unsigned int page_kept(void *context, unsigned int page, unsigned int pages, const Raster *raster, char *name)
{
    (void)context;
    s_pages = pages;
    s_corner = raster->pixels[0];
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = name, .src = (page == 0u) ? "a.png" : "b.png", .cap = 6u);
    return REDDO2D_READ;
}

// a page that does not write
static unsigned int page_refused(void *context, unsigned int page, unsigned int pages, const Raster *raster, char *name)
{
    (void)context;
    (void)page;
    (void)pages;
    (void)raster;
    (void)name;
    return REDDO2D_UNWRITTEN;
}

static unsigned int made(const PixelSprite *sprite, PixelAtlasPage page_put)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer = EMBED_CALL(pixel_atlas.made, PixelAtlasCfg, .sprite = sprite, .name = "hero",
                                           .page_put = page_put, .text_out = &text, .owner = g_view_owner);
    const unsigned long long size = platform_text_size(&text);
    const int whole = (size < CHECK_TEXT) && platform_text_read(&text, 0ULL, s_text, size);
    s_text[whole ? size : 0ULL] = '\0';
    platform_text_ended(&text);
    return answer;
}

static void frames_checked(void)
{
    PixelSprite *const sprite = sprite_made();
    check_that((made(sprite, page_kept) == REDDO2D_READ) && (s_pages == 1u), "a sprite gives an atlas with one page");
    check_that(has("a.png\nsize: ") && has("hero\n  bounds: 0, 0, 3, 3\n  offsets: 2, 2, 8, 6\n  index: 0\n"),
               "a frame has its trim on the page and its place in the whole image");
    check_that(has(", 2, 2\n  offsets: 5, 0, 8, 6\n  index: 1\n  duration: 50\n") &&
                   has("  offsets: 2, 2, 8, 6\n  index: 2\n  duration: 60\n"),
               "each frame has its time");
    check_that(has("hero\n  bounds: 0, 0, 3, 3\n  offsets: 2, 2, 8, 6\n  index: 2\n"),
               "two frames with the same pixels have one place");
    check_that(s_corner == 0xffff8800u, "the page has the colors of the sprite");
    check_that(made(sprite, page_refused) == REDDO2D_UNWRITTEN, "a page that does not write ends the atlas");
    pixel_sprite_free(sprite);
}

static void tags_checked(void)
{
    PixelSprite *const sprite = sprite_made();
    const int put =
        pixel_tag_added(sprite, 0u, &(PixelTag){.from = 0u, .to = 1u, .direction = PIXEL_REVERSE, .name = "back"}) &&
        pixel_tag_added(sprite, 1u, &(PixelTag){.from = 0u, .to = 2u, .direction = PIXEL_PING_PONG, .name = "hero"}) &&
        pixel_tag_added(sprite, 2u, &(PixelTag){.from = 1u, .to = 1u, .name = "a:b"}) &&
        pixel_tag_added(sprite, 3u, &(PixelTag){.from = 0u, .to = 0u, .name = ""}) &&
        pixel_slice_added(
            sprite, 0u,
            &(PixelSlice){.flags = PIXEL_SLICE_PIVOT, .box = {1, 1, 4, 4}, .pivot_x = 3, .pivot_y = 2, .name = "foot"});
    check_that(put && (made(sprite, page_kept) == REDDO2D_READ), "a sprite with tags gives an atlas");
    check_that(has("back\n  bounds: ") && has("  index: 0\n  pivot: -1, -1\n  duration: 50\n"),
               "a tag that plays back begins with its last frame");
    check_that(has("hero_2\n") && has("  index: 3\n"),
               "a tag with the name of the sprite has a number, and it goes there and back");
    check_that(has("a_b\n") && !has("a:b"), "a colon in a name becomes a line");
    check_that(has("  pivot: 2, 2\n  duration: 40\n"), "the pivot of a slice is the origin of a frame");
    pixel_sprite_free(sprite);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    frames_checked();
    tags_checked();
    return check_ended();
}
