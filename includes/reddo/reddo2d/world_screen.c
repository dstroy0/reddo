// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_screen.c: the fade, the tint, the flash, the shake and the weather of the whole screen. Each change goes from
// its value to its end in equal parts over its steps. The screen stays as it is when the game goes to another room
#include "world_internal.h"

// the value `value` one step nearer to `end`, with `left` steps to go, this one among them
static embed_i32 screen_nearer(embed_i32 value, embed_i32 end, embed_i32 left)
{
    // a part of a way between two values from -255 to 255 in 16.16 holds in 32 bits
    return (left > 0) ? (value + ((end - value) / left)) : value;
}

void world_screen_begun(Reddo2dScreen *screen)
{
    *screen = (Reddo2dScreen){.brightness = REDDO2D_FIXED(REDDO2D_SCREEN_FULL),
                              .brightness_end = REDDO2D_FIXED(REDDO2D_SCREEN_FULL),
                              .shake_way = 1};
}

void world_screen_put(Reddo2dScreen *screen, const Reddo2dAction *action)
{
    const embed_i32 steps = action->value[0];
    // a color has 32 bits
    const embed_u32 color = (embed_u32)action->wide.whole;
    switch (action->place)
    {
    case REDDO2D_SCREEN_FADE_IN:
    case REDDO2D_SCREEN_FADE_OUT:
        screen->brightness_end = (action->place == REDDO2D_SCREEN_FADE_IN) ? REDDO2D_FIXED(REDDO2D_SCREEN_FULL) : 0;
        screen->brightness_left = steps;
        screen->brightness = (steps == 0) ? screen->brightness_end : screen->brightness;
        break;
    case REDDO2D_SCREEN_FLASH:
        // the color of an action has its alpha in the low byte
        screen->flash_color = color >> 8u;
        screen->flash = (steps == 0) ? 0 : REDDO2D_FIXED((embed_i32)(color & 0xffu));
        screen->flash_left = steps;
        break;
    case REDDO2D_SCREEN_WEATHER:
        // a weather that goes away keeps its kind until its power is 0
        screen->weather = ((action->box[0] != 0) || (steps == 0)) ? (unsigned int)action->box[0] : screen->weather;
        screen->weather_end = REDDO2D_FIXED(action->box[1]);
        screen->weather_left = steps;
        screen->weather_power = (steps == 0) ? screen->weather_end : screen->weather_power;
        break;
    case REDDO2D_SCREEN_SHAKE:
        screen->shake_power = action->box[0];
        screen->shake_speed = action->box[1];
        screen->shake_left = steps;
        break;
    default:
        for (unsigned int part = 0u; part < 4u; part += 1u)
        {
            screen->tone_end[part] = REDDO2D_FIXED(action->box[part]);
            screen->tone[part] = (steps == 0) ? screen->tone_end[part] : screen->tone[part];
        }
        screen->tone_left = steps;
        break;
    }
}

// The shake of `screen` one step on. It swings between two times its power to the left and to the right. After its
// last step it goes on to the middle, and it stops there
static void screen_shaken(Reddo2dScreen *screen)
{
    if ((screen->shake_left <= 0) && (screen->shake == 0))
    {
        return;
    }
    const embed_i32 delta = (REDDO2D_FIXED(screen->shake_power * screen->shake_speed) / 10) * screen->shake_way;
    const embed_i32 next = screen->shake + delta;
    const embed_i32 most = REDDO2D_FIXED(screen->shake_power * 2);
    const int across = ((screen->shake > 0) && (next < 0)) || ((screen->shake < 0) && (next > 0));
    screen->shake = ((screen->shake_left <= 1) && across) ? 0 : next;
    screen->shake_way = (screen->shake > most) ? -1 : ((screen->shake < -most) ? 1 : screen->shake_way);
    screen->shake_left -= (screen->shake_left > 0) ? 1 : 0;
}

void world_screen_stepped(Reddo2dScreen *screen)
{
    screen->shake_previous = screen->shake;
    screen->brightness = screen_nearer(screen->brightness, screen->brightness_end, screen->brightness_left);
    screen->brightness_left -= (screen->brightness_left > 0) ? 1 : 0;
    for (unsigned int part = 0u; part < 4u; part += 1u)
    {
        screen->tone[part] = screen_nearer(screen->tone[part], screen->tone_end[part], screen->tone_left);
    }
    screen->tone_left -= (screen->tone_left > 0) ? 1 : 0;
    screen->flash = screen_nearer(screen->flash, 0, screen->flash_left);
    screen->flash_left -= (screen->flash_left > 0) ? 1 : 0;
    screen_shaken(screen);
    screen->weather_power = screen_nearer(screen->weather_power, screen->weather_end, screen->weather_left);
    screen->weather_left -= (screen->weather_left > 0) ? 1 : 0;
    const int clear = (screen->weather_left == 0) && (screen->weather_end == 0);
    screen->weather = clear ? REDDO2D_WEATHER_NONE : screen->weather;
}
