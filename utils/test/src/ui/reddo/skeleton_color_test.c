// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_color_test.c: the check of the colors of the pickers, with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_color.h"
#include "../../check/check.h"

#include "cellularum_laboro/cellularum_laboro.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// 1 where `text` is `other`
static int text_is(const char *text, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = other, .cap = REDDO_SKELETON_FIELD_BYTES) !=
           EMBED_FALSE;
}

// a picker at a full red, with half an alpha
static const ReddoSkeletonColorPick s_red = {.hue = 0.0f, .saturation = 1.0f, .value = 1.0f, .alpha = 0x80u};

// the color 0xRRGGBB of `pick`
static unsigned int rgb(ReddoSkeletonColorPick pick)
{
    return EMBED_CALL(reddo_skeleton_color.rgb, ReddoSkeletonColorCfg, .pick = pick);
}

// `pick` with the number `number` in the field `field`
static ReddoSkeletonColorPick numbered(ReddoSkeletonColorPick pick, unsigned int field, float number)
{
    return EMBED_CALL(reddo_skeleton_color.numbered, ReddoSkeletonColorCfg, .pick = pick, .field = field,
                      .number = number);
}

// 1 where the text of the field `field` of the color `color` is `text`
static int texted(unsigned int color, unsigned int field, const char *text)
{
    char made[REDDO_SKELETON_FIELD_BYTES];
    const ReddoSkeletonColorPick pick =
        EMBED_CALL(reddo_skeleton_color.picked, ReddoSkeletonColorCfg, .pick = s_red, .color = color >> 8u);
    EMBED_CALL(reddo_skeleton_color.texted, ReddoSkeletonColorCfg, .pick = pick, .color = color, .field = field,
               .text_out = made);
    return text_is(made, text);
}

static void picks_checked(void)
{
    check_that((rgb(s_red) == 0xff0000u) &&
                   (EMBED_CALL(reddo_skeleton_color.rgba, ReddoSkeletonColorCfg, .pick = s_red) == 0xff000080u),
               "a full red has its bytes, and the alpha comes after them");
    int same = 1;
    for (unsigned int color = 0u; color < 0x1000000u; color += 0x00fedcu)
    {
        same = same && (rgb(EMBED_CALL(reddo_skeleton_color.picked, ReddoSkeletonColorCfg, .pick = s_red,
                                       .color = color)) == color);
    }
    check_that(same, "a color that the picker takes comes back the same");
    const ReddoSkeletonColorPick blue =
        EMBED_CALL(reddo_skeleton_color.picked, ReddoSkeletonColorCfg, .pick = s_red, .color = 0x0000ffu);
    const ReddoSkeletonColorPick gray =
        EMBED_CALL(reddo_skeleton_color.picked, ReddoSkeletonColorCfg, .pick = blue, .color = 0x808080u);
    check_that((gray.hue == blue.hue) && (gray.saturation == 0.0f) && (gray.alpha == 0x80u),
               "a gray keeps the hue, and the picker keeps its alpha");
    const float channels[4] = {-1.0f, 0.5f, 2.0f, 1.0f};
    check_that(EMBED_CALL(reddo_skeleton_color.packed, ReddoSkeletonColorCfg, .channels = channels, .count = 4u) ==
                   0x0080ffffu,
               "the channels stay between 0 and 1 in the bytes");
}

static void fields_checked(void)
{
    check_that((rgb(numbered(s_red, REDDO_SKELETON_TINT_GREEN, 1.0f)) == 0xffff00u) &&
                   (rgb(numbered(s_red, REDDO_SKELETON_TINT_BLUE, 1.0f)) == 0xff00ffu) &&
                   (rgb(numbered(s_red, REDDO_SKELETON_TINT_SATURATION, 0.0f)) == 0xffffffu),
               "a number in a field keeps the other numbers of its kind");
    const ReddoSkeletonColorPick clear = numbered(s_red, REDDO_SKELETON_TINT_ALPHA, 0.0f);
    check_that((clear.alpha == 0u) && (rgb(clear) == 0xff0000u), "the alpha leaves the color");
    check_that(texted(0x00ff0040u, REDDO_SKELETON_TINT_HUE, "120") &&
                   texted(0x00ff0040u, REDDO_SKELETON_TINT_GREEN, "255") &&
                   texted(0x00ff0040u, REDDO_SKELETON_TINT_ALPHA, "64") &&
                   texted(0x00ff0040u, REDDO_SKELETON_TINT_HEX, "00ff0040"),
               "each field has the text of its number, and the last one has the hex digits");
}

static void areas_checked(void)
{
    // the middle of the wheel is white, and its right side is the hue at a quarter of a turn
    check_that(
        (EMBED_CALL(reddo_skeleton_color.area, ReddoSkeletonColorCfg, .field = REDDO_SKELETON_TINT_BRIGHTNESS,
                    .x = 0.5f, .y = 0.5f, .number = 1.0f) == 0xffffffu) &&
            (EMBED_CALL(reddo_skeleton_color.area, ReddoSkeletonColorCfg, .field = REDDO_SKELETON_TINT_BRIGHTNESS,
                        .x = 1.0f, .y = 0.5f, .number = 1.0f) == 0x80ff00u),
        "the area of the brightness is a wheel");
    check_that(EMBED_CALL(reddo_skeleton_color.area, ReddoSkeletonColorCfg, .field = REDDO_SKELETON_TINT_RED, .x = 1.0f,
                          .y = 1.0f, .number = 0.0f) == 0x0000ffu,
               "the area of the red has the blue across it and the green up it");
    int same = 1;
    for (unsigned int channel = 0u; channel < REDDO_SKELETON_TINT_CHANNELS; channel += 1u)
    {
        const ReddoSkeletonColorPick pick = {.hue = 0.3f, .saturation = 0.6f, .value = 0.8f, .alpha = 9u};
        const unsigned int color = rgb(pick);
        // a byte fits a float
        const float light[3] = {(float)(color >> 16u) / 255.0f, (float)((color >> 8u) & 0xffu) / 255.0f,
                                (float)(color & 0xffu) / 255.0f};
        const ReddoSkeletonColorMark mark = EMBED_CALL(reddo_skeleton_color.marked, ReddoSkeletonColorCfg, .pick = pick,
                                                       .field = channel, .channels = light);
        const ReddoSkeletonColorPick next =
            EMBED_CALL(reddo_skeleton_color.dragged, ReddoSkeletonColorCfg, .pick = pick, .field = channel,
                       .x = mark.across, .y = mark.down);
        same = same && (rgb(next) == color) && (next.alpha == 9u);
    }
    check_that(same, "a drag to the mark of a color gives that color for each channel");
}

// the color of the `length` digits at `text`, 0 where they are no color
static unsigned int typed(const char *text, unsigned long long length)
{
    const ReddoSkeletonColorPick pick = {.alpha = 0x40u};
    unsigned int color = 0u;
    return (EMBED_CALL(reddo_skeleton_color.typed, ReddoSkeletonColorCfg, .text = text, .length = length, .pick = pick,
                       .color_out = &color) == length)
               ? color
               : 0u;
}

static void texts_checked(void)
{
    check_that(typed("ff8000", 6ULL) == 0xff800040u, "six digits keep the alpha");
    check_that(typed("ff800010", 8ULL) == 0xff800010u, "eight digits give the alpha");
    check_that((typed("ff80", 4ULL) == 0u) && (typed("ff80zz", 6ULL) == 0u), "a text that is no color gives none");
    char text[REDDO_SKELETON_FIELD_BYTES];
    EMBED_CALL(reddo_skeleton_color.digits, ReddoSkeletonColorCfg, .color = 0x0080ffu, .count = 6u, .text_out = text);
    check_that(typed(text, 6ULL) == 0x0080ff40u, "the digits of a color give that color");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    picks_checked();
    fields_checked();
    areas_checked();
    texts_checked();
    return check_ended();
}
