// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_picture.c: the pictures over the room. The values of a picture are in parts: its place, its scale, its opacity
// and its tint. Each part goes from its start to its end over its own steps, by its own ease. The pictures stay when
// the game goes to another room
#include "memoria_operor/memoria_operor.h"
#include "world_internal.h"

// the first value of each part among the values of a picture, and the value after the last one
static const unsigned int s_parts[REDDO2D_PICTURE_PARTS + 1u] = {0u, 2u, 4u, 5u, 9u};

// the share `share` of a way, from 0 to 1 in 16.16, as the ease `ease` gives it
static embed_i64 picture_eased(embed_i64 share, unsigned int ease)
{
    const embed_i64 whole = REDDO2D_FIXED(1);
    const embed_i64 rest = whole - share;
    const embed_i64 in = (share * share) / whole;
    const embed_i64 out = whole - ((rest * rest) / whole);
    const embed_i64 both = (share < (whole / 2)) ? (2 * in) : (whole - ((2 * rest * rest) / whole));
    return (ease == REDDO2D_EASE_IN)
               ? in
               : ((ease == REDDO2D_EASE_OUT) ? out : ((ease == REDDO2D_EASE_IN_OUT) ? both : share));
}

// The part `part` of `picture` begun toward `end` over `steps` steps by the ease `ease`. With no steps it is there at
// once
static void picture_begun(Reddo2dPicture *picture, unsigned int part, const embed_i32 *end, embed_i32 steps,
                          unsigned int ease)
{
    for (unsigned int at = s_parts[part]; at < s_parts[part + 1u]; at += 1u)
    {
        picture->start[at] = picture->value[at];
        picture->end[at] = end[at - s_parts[part]];
        picture->value[at] = (steps == 0) ? picture->end[at] : picture->value[at];
    }
    picture->steps[part] = steps;
    picture->done[part] = 0;
    picture->ease[part] = ease;
}

void world_pictures_begun(Reddo2dWorld *world)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = world->picture, .val = 0, .bytes = EMBED_SIZEOF(world->picture));
    for (unsigned int at = 0u; at < REDDO2D_PICTURES; at += 1u)
    {
        world->picture[at].sprite = REDDO2D_NONE;
    }
    world->pictures = 0u;
    world->pictures_changed = 0u;
}

void world_picture_put(Reddo2dWorld *world, unsigned int rule, const embed_i32 *place)
{
    const Reddo2dAction *const action = &world->game->rules[rule].action;
    Reddo2dPicture *const picture = &world->picture[action->object];
    world->pictures_changed += 1u;
    if (action->place == REDDO2D_PICTURE_SHOW)
    {
        *picture =
            (Reddo2dPicture){.sprite = world->rule_sprite[rule],
                             .value = {place[0], place[1], REDDO2D_FIXED(1), REDDO2D_FIXED(1), REDDO2D_FIXED(1)}};
        world->pictures = (action->object < world->pictures) ? world->pictures : (action->object + 1u);
        return;
    }
    if (picture->sprite == REDDO2D_NONE)
    {
        // no picture is there to change
        return;
    }
    switch (action->place)
    {
    case REDDO2D_PICTURE_MOVE:
        picture_begun(picture, 0u, place, action->steps, action->ease);
        break;
    case REDDO2D_PICTURE_SCALE:
        picture_begun(picture, 1u, action->value, action->steps, action->ease);
        break;
    case REDDO2D_PICTURE_FADE:
        picture_begun(picture, 2u, action->value, action->steps, action->ease);
        break;
    case REDDO2D_PICTURE_TINT:
        picture_begun(picture, 3u, action->box, action->steps, action->ease);
        break;
    case REDDO2D_PICTURE_TURN:
        picture->turn = action->value[0];
        break;
    case REDDO2D_PICTURE_BLEND:
        // a code of a word is below 4
        picture->blend = (unsigned int)action->value[0];
        break;
    case REDDO2D_PICTURE_ORIGIN:
        picture->origin = (unsigned int)action->value[0];
        break;
    default:
        picture->sprite = REDDO2D_NONE;
        break;
    }
}

// The part `part` of `picture` one step on. 1 where it moves, else 0
static unsigned int picture_part_stepped(Reddo2dPicture *picture, unsigned int part)
{
    if (picture->done[part] >= picture->steps[part])
    {
        return 0u;
    }
    picture->done[part] += 1;
    const embed_i64 share = REDDO2D_FIXED(picture->done[part]) / picture->steps[part];
    // the last step has the whole share, and thus the end itself
    const embed_i64 eased =
        (picture->done[part] == picture->steps[part]) ? REDDO2D_FIXED(1) : picture_eased(share, picture->ease[part]);
    for (unsigned int at = s_parts[part]; at < s_parts[part + 1u]; at += 1u)
    {
        const embed_i64 way = (embed_i64)picture->end[at] - picture->start[at];
        // a place between two places of 32 bits holds in 32 bits
        picture->value[at] = (embed_i32)(picture->start[at] + ((way * eased) / REDDO2D_FIXED(1)));
    }
    return 1u;
}

void world_pictures_stepped(Reddo2dWorld *world)
{
    for (unsigned int at = 0u; at < world->pictures; at += 1u)
    {
        Reddo2dPicture *const picture = &world->picture[at];
        if (picture->sprite == REDDO2D_NONE)
        {
            continue;
        }
        unsigned int moved = (picture->turn != 0) ? 1u : 0u;
        for (unsigned int part = 0u; part < REDDO2D_PICTURE_PARTS; part += 1u)
        {
            moved |= picture_part_stepped(picture, part);
        }
        // each whole turn goes off, and thus the angle stays inside 16.16
        picture->angle = (picture->angle + picture->turn) % REDDO2D_FIXED(360);
        world->pictures_changed += moved;
    }
}
