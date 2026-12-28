// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_color.h: the colors of the pickers of the skeleton editor. A picked color goes into each call, and the new
// one comes back. The calls hold no state (skeleton_color.c)
#ifndef REDDO_SKELETON_COLOR_H
#define REDDO_SKELETON_COLOR_H
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_number.h"

// The Slot Color view of Spine. Its numbers are the hue, the saturation and the brightness, then red, green, blue and
// the alpha. The first six have a radio button, and the bar shows the number of the one that is on. The area shows the
// two others of its three. The last field has the hex digits
#define REDDO_SKELETON_TINT_HUE 0u
#define REDDO_SKELETON_TINT_SATURATION 1u
#define REDDO_SKELETON_TINT_BRIGHTNESS 2u
#define REDDO_SKELETON_TINT_RED 3u
#define REDDO_SKELETON_TINT_GREEN 4u
#define REDDO_SKELETON_TINT_BLUE 5u
#define REDDO_SKELETON_TINT_CHANNELS 6u
#define REDDO_SKELETON_TINT_ALPHA 6u
#define REDDO_SKELETON_TINT_HEX 7u
#define REDDO_SKELETON_TINT_FIELDS 8u

// a color of a picker: the hue, the saturation and the value, each from 0 to 1, and the alpha as a byte
typedef struct
{
    float hue;
    float saturation;
    float value;
    unsigned int alpha;
} ReddoSkeletonColorPick;

// the place of a color in the area of Slot Color, from 0 to 1 and from the top left, and its place on the bar
typedef struct
{
    float across;
    float down;
    float bar;
} ReddoSkeletonColorMark;

typedef struct ReddoSkeletonColorCfg ReddoSkeletonColorCfg;

// the color 0xRRGGBB of `pick`
unsigned int reddo_skeleton_color_rgb(const ReddoSkeletonColorCfg *args);
// the color 0xRRGGBBAA of `pick`
unsigned int reddo_skeleton_color_rgba(const ReddoSkeletonColorCfg *args);
// `pick` with the color 0xRRGGBB of `color`. A gray keeps the hue, and `pick` keeps its alpha
ReddoSkeletonColorPick reddo_skeleton_color_picked(const ReddoSkeletonColorCfg *args);
// the `count` channels at `channels`, from 0 to 1 each, as the bytes of a color
unsigned int reddo_skeleton_color_packed(const ReddoSkeletonColorCfg *args);
// The color 0xRRGGBB of the place `x`, `y` of the area of Slot Color, from 0 to 1 and from the top left. The channel
// `field` has the number `number`, from 0 to 1. For the brightness the area is a wheel, with the hue round it and the
// saturation from its middle
unsigned int reddo_skeleton_color_area(const ReddoSkeletonColorCfg *args);
// `pick` with the color of the place `x`, `y` of the area. The channel `field` keeps its number
ReddoSkeletonColorPick reddo_skeleton_color_dragged(const ReddoSkeletonColorCfg *args);
// `pick` with the number `number`, from 0 to 1, in the field `field`. The other fields of its kind keep their numbers
ReddoSkeletonColorPick reddo_skeleton_color_numbered(const ReddoSkeletonColorCfg *args);
// the most of the number of the field `field`, as its text shows it
float reddo_skeleton_color_most(const ReddoSkeletonColorCfg *args);
// The text of the field `field` of `pick` and of its color 0xRRGGBBAA `color`, into `text_out`. The last field has the
// hex digits of the color
void reddo_skeleton_color_texted(const ReddoSkeletonColorCfg *args);
// The mark of `pick` for the channel `field` of the bar. `channels` are the red, the green and the blue
ReddoSkeletonColorMark reddo_skeleton_color_marked(const ReddoSkeletonColorCfg *args);

// The hex digits of `color` into `text_out`, REDDO_SKELETON_FIELD_BYTES bytes. `count` is their count, 6 or 8
void reddo_skeleton_color_digits(const ReddoSkeletonColorCfg *args);
// The color 0xRRGGBBAA of the `length` hex digits at `text`, into `color_out`. Six digits take the alpha of `pick`. The
// answer is the count of the digits, 0 for a text that is no color
unsigned int reddo_skeleton_color_typed(const ReddoSkeletonColorCfg *args);

struct ReddoSkeletonColorCfg
{
    ReddoSkeletonColorPick pick;
    unsigned int color;
    const float *channels;
    unsigned int count;
    unsigned int field;
    float x;
    float y;
    float number;
    char *text_out;
    const char *text;
    unsigned long long length;
    unsigned int *color_out;
};

typedef struct
{
    unsigned int (*rgb)(const ReddoSkeletonColorCfg *args);
    unsigned int (*rgba)(const ReddoSkeletonColorCfg *args);
    ReddoSkeletonColorPick (*picked)(const ReddoSkeletonColorCfg *args);
    unsigned int (*packed)(const ReddoSkeletonColorCfg *args);
    unsigned int (*area)(const ReddoSkeletonColorCfg *args);
    ReddoSkeletonColorPick (*dragged)(const ReddoSkeletonColorCfg *args);
    ReddoSkeletonColorPick (*numbered)(const ReddoSkeletonColorCfg *args);
    float (*most)(const ReddoSkeletonColorCfg *args);
    void (*texted)(const ReddoSkeletonColorCfg *args);
    ReddoSkeletonColorMark (*marked)(const ReddoSkeletonColorCfg *args);
    void (*digits)(const ReddoSkeletonColorCfg *args);
    unsigned int (*typed)(const ReddoSkeletonColorCfg *args);
} ReddoSkeletonColorNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonColorNs, rgb, rgba, picked, packed, area, dragged, numbered, most, texted, marked,
                   digits, typed);
EMBED_TABLE_STORAGE ReddoSkeletonColorNs reddo_skeleton_color EMBED_UNUSED = {
    .rgb = reddo_skeleton_color_rgb,
    .rgba = reddo_skeleton_color_rgba,
    .picked = reddo_skeleton_color_picked,
    .packed = reddo_skeleton_color_packed,
    .area = reddo_skeleton_color_area,
    .dragged = reddo_skeleton_color_dragged,
    .numbered = reddo_skeleton_color_numbered,
    .most = reddo_skeleton_color_most,
    .texted = reddo_skeleton_color_texted,
    .marked = reddo_skeleton_color_marked,
    .digits = reddo_skeleton_color_digits,
    .typed = reddo_skeleton_color_typed,
};

#endif
