// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// runner_weather.c: the rain, the storm and the snow over the picture of a runner. The numbers of each kind are those
// of RPG Maker. They are ten drops for each part of the power, the way of a drop in a step, and the opacity that it
// loses.
//
// A drop keeps no state. Its number and the step of the world give its life, and a hash of the two gives its place.
// Thus the same step has the same drops, in a play again too. The drops stay at their places in the room as the view
// moves
#include "base/arith/arith.h"
#include "runner_internal.h"

#define WEATHER_PI 3.14159265358979323846

// the opacity where the life of a drop ends, and the least opacity at its start with the count of those above it
#define WEATHER_LEAST 40u
#define WEATHER_START 160u
#define WEATHER_MORE 60u

// the room past the left side and past the top where a drop can start
#define WEATHER_LEFT 100
#define WEATHER_TOP 200

// A kind of weather: the angle of its way, its way in a step, and the opacity that it loses in one. Then the length and
// the width of a drop, in pixels of the view, or the radius of a flake as its width
typedef struct
{
    double angle;
    double speed;
    unsigned int fade;
    double length;
    unsigned int width;
} Weather;

// the kinds, in the order of REDDO2D_WEATHER_RAIN to REDDO2D_WEATHER_SNOW
static const Weather s_weathers[3] = {{WEATHER_PI / 16.0, 6.0, 6u, 60.0, 1u},
                                      {WEATHER_PI / 8.0, 8.0, 8u, 100.0, 2u},
                                      {WEATHER_PI / 16.0, 3.0, 3u, 0.0, 4u}};

// a number of 32 bits for the two numbers `one` and `other`
static embed_u32 weather_hashed(embed_u32 one, embed_u32 other)
{
    embed_u32 made = (one * 2654435761u) ^ (other * 2246822519u) ^ 3266489917u;
    made ^= made >> 15u;
    made *= 2246822519u;
    made ^= made >> 13u;
    made *= 3266489917u;
    return made ^ (made >> 16u);
}

// the place `place` inside the `size` pixels from `-before`, which repeat
static double weather_wrapped(embed_i64 place, embed_i64 size, int before)
{
    const embed_i64 part = place % size;
    return (double)((part < 0) ? (part + size) : part) - (double)before;
}

// the drop `drop` of the weather `weather` at its place `x`, `y` in `raster`, in white with the opacity `alpha`
static void weather_drop(Raster *raster, const Weather *weather, double x, double y, double scale, unsigned int alpha,
                         Rect clip)
{
    const Color color = (alpha << 24u) | 0x00ffffffu;
    const double sine = arith_sin(weather->angle);
    const double cosine = arith_cos(weather->angle);
    if (weather->length == 0.0)
    {
        // the middle of the image of a flake, turned about its top left. A place near the raster holds in a float
        const double reach = (double)weather->width;
        EMBED_CALL(raster_raster_color.dot, RasterColorCfg, .raster = raster, .color = color,
                   .x_f32 = (float)(x + (scale * reach * (cosine - sine))),
                   .y_f32 = (float)(y + (scale * reach * (cosine + sine))), .radius_f32 = (float)(scale * reach),
                   .clip = clip);
        return;
    }
    const unsigned int lines = (unsigned int)scale * weather->width;
    for (unsigned int line = 0u; line < lines; line += 1u)
    {
        // a place near the raster is far inside an int
        const int from = (int)x + (int)line;
        EMBED_CALL(raster_color_x_0.line, RasterColorX0Cfg, .raster = raster, .color = color, .x0 = from, .y0 = (int)y,
                   .x1 = from - (int)(scale * weather->length * sine),
                   .y1 = (int)(y + (scale * weather->length * cosine)), .clip = clip);
    }
}

void runner_weather_put(Reddo2dRunner *runner, CompositorRect box)
{
    const Reddo2dWorld *const world = &runner->world;
    const Reddo2dScreen *const screen = &world->screen;
    if ((screen->weather == REDDO2D_WEATHER_NONE) || (box.width <= 0) || (box.height <= 0))
    {
        return;
    }
    const Weather *const weather = &s_weathers[screen->weather - 1u];
    const Reddo2dGame *const game = &runner->play.game;
    Raster *const raster = &runner->picture;
    const double scale = (double)runner->scale;
    const double left = (double)((raster->width - (game->view_width * runner->scale)) / 2u);
    const double top = (double)((raster->height - (game->view_height * runner->scale)) / 2u);
    const double sine = arith_sin(weather->angle);
    const double cosine = arith_cos(weather->angle);
    // a power is from 0 to 9 in 16.16
    const unsigned int drops = (unsigned int)(screen->weather_power * 10) >> 16u;
    const Rect clip = {box.x, box.y, box.width, box.height};
    for (unsigned int drop = 0u; drop < drops; drop += 1u)
    {
        // the low 32 bits of a step are enough for a hash
        const embed_u32 start = WEATHER_START + (weather_hashed(drop, 0u) % WEATHER_MORE);
        const embed_u32 life = ((start - WEATHER_LEAST) / weather->fade) + 1u;
        const unsigned long long step = world->step + (weather_hashed(drop, 1u) % life);
        const embed_u32 turn = (embed_u32)(step / life);
        const embed_u32 age = (embed_u32)(step % life);
        const embed_i64 across = (embed_i64)game->view_width + WEATHER_LEFT;
        const embed_i64 down = (embed_i64)game->view_height + WEATHER_TOP;
        const embed_i64 place_x = weather_hashed(drop + 2u, turn) - (embed_i64)(world->view_x >> REDDO2D_FIXED_SHIFT);
        const embed_i64 place_y = weather_hashed(drop + 3u, ~turn) - (embed_i64)(world->view_y >> REDDO2D_FIXED_SHIFT);
        const double way = weather->speed * (double)age;
        const double x = weather_wrapped(place_x, across, WEATHER_LEFT) - (way * sine);
        const double y = weather_wrapped(place_y, down, WEATHER_TOP) + (way * cosine);
        weather_drop(raster, weather, left + (scale * x), top + (scale * y), scale, start - (age * weather->fade),
                     clip);
    }
}
