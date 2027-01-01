// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_walk.c: the instances that walk from cell to cell of the map. An order has a direction and a count of cells. In
// each step of the world, a row with an order begins its next cell, or it goes on toward the cell that it began.
//
// A solid walker does not go into a solid tile or out of the map, and not into the cell of another solid instance. The
// flags `no_down`, `no_left`, `no_right` and `no_up` of a tile close one side of its cell, from inside and from
// outside.
//
// A walker looks to one side of its cell. A sprite whose name ends with `.down`, `.left`, `.right` or `.up` turns with
// it. Its frames go on while it walks, and the first one shows while it stands.
//
// A walker meets the instances of a cell after the walks of a step. It meets them where they stand in its closed way,
// and where it ends a cell of its walk. The order to interact makes it meet them too.
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_words.h"
#include "memoria_operor/memoria_operor.h"
#include "world_internal.h"

// the cell of a room with no map, in 16.16
#define WALK_CELL REDDO2D_FIXED(16)
// the steps of one cell, for a walker with no speed of its own
#define WALK_STEPS 16
// the pixels of a cell that the height of a jump is for
#define WALK_JUMP_CELL 48

// the way across and down of each direction, in the order of REDDO2D_WAY_DOWN to REDDO2D_WAY_UP_RIGHT
#define WALK_WAYS 8u
static const embed_i32 s_ways[WALK_WAYS][2] = {{0, 1}, {-1, 0}, {1, 0}, {0, -1}, {-1, 1}, {1, 1}, {-1, -1}, {1, -1}};

// the marks of the meetings of a walker, below those of the side of a closed way
#define WALK_MEETS_INTERACT 1u
#define WALK_MEETS_ARRIVE 2u
#define WALK_MEETS_SIDE 2u

// the value `value_` of the walk of the row `row_`
#define WALK(world_, value_, row_) ((world_)->walk[(value_)][(row_)])

// the opposite of a side, as down and up have the codes 0 and 3, and left and right have 1 and 2
static unsigned int walk_back(unsigned int facing)
{
    return 3u - facing;
}

void world_walk_made(Reddo2dWorld *world, unsigned int row)
{
    for (unsigned int value = 0u; value < REDDO2D_WALK_VALUES; value += 1u)
    {
        WALK(world, value, row) = 0;
    }
    WALK(world, REDDO2D_WALK_FACING, row) = -1;
    WALK(world, REDDO2D_WALK_ANIMATED, row) = 1;
}

// the cell of the room across and down, in 16.16
static void walk_cell(const Reddo2dWorld *world, embed_i32 *cell)
{
    const PhysicsTiles *const tiles = world->tiles;
    cell[0] = (tiles != EMBED_NULL) ? tiles->width : WALK_CELL;
    cell[1] = (tiles != EMBED_NULL) ? tiles->height : WALK_CELL;
}

// the cells between 0 and the place `place`, down to the lower one, for cells of `side`
static embed_i32 walk_floor(embed_i32 place, embed_i32 side)
{
    const embed_i32 part = place / side;
    return part - (((place % side) < 0) ? 1 : 0);
}

// the column and the row of the cell of the map that the row `row` is in, or that it goes to
static void walk_place(const Reddo2dWorld *world, unsigned int row, const embed_i32 *cell, embed_i32 *place)
{
    const int goes = WALK(world, REDDO2D_WALK_MOVING, row) != 0;
    place[0] = walk_floor(goes ? WALK(world, REDDO2D_WALK_TO_X, row) : world->x[row], cell[0]);
    place[1] = walk_floor(goes ? WALK(world, REDDO2D_WALK_TO_Y, row) : world->y[row], cell[1]);
}

// whether the cell `place` of the map lets a walker through its side `side`
static int walk_side_open(const Reddo2dWorld *world, const embed_i32 *place, unsigned int side)
{
    const PhysicsTiles *const tiles = world->tiles;
    // the caller keeps the place inside the map
    const unsigned int at = ((unsigned int)place[1] * tiles->columns) + (unsigned int)place[0];
    const Reddo2dMap *const map =
        ((world->maps != EMBED_NULL) && (world->room != REDDO2D_NONE)) ? world->maps[world->room] : EMBED_NULL;
    const int closed =
        (map != EMBED_NULL) && reddo2d_map_flagged(&map->bits[at * map->flag_words], world->walk_flag[side]);
    return (tiles->solid[at] == 0u) && !closed;
}

// whether another solid instance is in the cell `place`, or goes to it
static int walk_taken(const Reddo2dWorld *world, unsigned int row, const embed_i32 *cell, const embed_i32 *place)
{
    int taken = 0;
    for (unsigned int other = 0u; !taken && (other < world->count); other += 1u)
    {
        const embed_u32 flags = world->flags[other];
        if ((other != row) && REDDO2D_ACTIVE(flags) && ((flags & REDDO2D_SOLID) != 0u))
        {
            embed_i32 its[2];
            walk_place(world, other, cell, its);
            taken = (its[0] == place[0]) && (its[1] == place[1]);
        }
    }
    return taken;
}

// Whether the row `row` can go from the cell `from` one cell in the direction `way`, one of the four sides. The end
// of the map stops each walker, and the rest stops a solid one
static int walk_passes(const Reddo2dWorld *world, unsigned int row, const embed_i32 *cell, const embed_i32 *from,
                       unsigned int way)
{
    const PhysicsTiles *const tiles = world->tiles;
    const embed_i32 to[2] = {from[0] + s_ways[way][0], from[1] + s_ways[way][1]};
    // the columns and the rows of a map are 65535 at most, which an int holds
    const int inside = (tiles == EMBED_NULL) || ((to[0] >= 0) && (to[1] >= 0) && (to[0] < (embed_i32)tiles->columns) &&
                                                 (to[1] < (embed_i32)tiles->rows));
    if (!inside || ((world->flags[row] & REDDO2D_SOLID) == 0u))
    {
        return inside;
    }
    const int began =
        (tiles == EMBED_NULL) || ((from[0] >= 0) && (from[1] >= 0) && (from[0] < (embed_i32)tiles->columns) &&
                                  (from[1] < (embed_i32)tiles->rows));
    const int open = (tiles == EMBED_NULL) ||
                     ((!began || walk_side_open(world, from, way)) && walk_side_open(world, to, walk_back(way)));
    return open && !walk_taken(world, row, cell, to);
}

// Whether the row `row` can go from the cell `from` in the direction `way`. A walker goes across a corner where it can
// go around it on one of the two sides
static int walk_open(const Reddo2dWorld *world, unsigned int row, const embed_i32 *cell, const embed_i32 *from,
                     unsigned int way)
{
    if (way < REDDO2D_FACINGS)
    {
        return walk_passes(world, row, cell, from, way);
    }
    const unsigned int across = (s_ways[way][0] < 0) ? REDDO2D_WAY_LEFT : REDDO2D_WAY_RIGHT;
    const unsigned int down = (s_ways[way][1] < 0) ? REDDO2D_WAY_UP : REDDO2D_WAY_DOWN;
    const embed_i32 beside[2] = {from[0] + s_ways[across][0], from[1]};
    const embed_i32 below[2] = {from[0], from[1] + s_ways[down][1]};
    return (walk_passes(world, row, cell, from, down) && walk_passes(world, row, cell, below, across)) ||
           (walk_passes(world, row, cell, from, across) && walk_passes(world, row, cell, beside, down));
}

// the next number of chance below `most`, a small number
static unsigned int walk_random(Reddo2dWorld *world, unsigned int most)
{
    // the answer is below `most`, and thus it fits
    return (unsigned int)world_random(world, most);
}

unsigned int world_walk_sprite(const Reddo2dWorld *world, unsigned int row, unsigned int sprite)
{
    const embed_i32 facing = WALK(world, REDDO2D_WALK_FACING, row);
    if ((facing < 0) || (sprite == REDDO2D_NONE))
    {
        return sprite;
    }
    const char *const name = world->sprites[sprite].name;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    const char *const dot = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = name, .cap = length, .byte = '.');
    int turns = 0;
    for (unsigned int at = 0u; (dot != EMBED_NULL) && (at < REDDO2D_FACINGS); at += 1u)
    {
        turns = turns || EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = dot,
                                    .other = game_word_at(GAME_WORDS_FACING, at), .cap = 8u);
    }
    if (!turns)
    {
        return sprite;
    }
    char turned[REDDO2D_CHAIN_BYTES] = {0};
    VerbaLinea line = mmgr_line_over(turned, EMBED_SIZEOF(turned));
    (void)mmgr_line_put_n(&line, name, (embed_word)(dot - name));
    // a side is from 0 to 3 here
    mmgr_line_put(&line, game_word_at(GAME_WORDS_FACING, (unsigned int)facing));
    const unsigned int found = (mmgr_line_finish(&line) != 0u) ? world_sprite_found(world, turned) : REDDO2D_NONE;
    return (found != REDDO2D_NONE) ? found : sprite;
}

void world_walk_faced(Reddo2dWorld *world, unsigned int row, unsigned int facing)
{
    const int fixed = WALK(world, REDDO2D_WALK_FIXED, row) != 0;
    const int first = WALK(world, REDDO2D_WALK_FACING, row) < 0;
    if (fixed && !first)
    {
        return;
    }
    if (first && (WALK(world, REDDO2D_WALK_MOVING, row) == 0))
    {
        // the place where a walker turns for the first time is its own
        WALK(world, REDDO2D_WALK_TO_X, row) = world->x[row];
        WALK(world, REDDO2D_WALK_TO_Y, row) = world->y[row];
    }
    // a side is from 0 to 3, and a fixed walker that never turned faces down
    WALK(world, REDDO2D_WALK_FACING, row) = fixed ? (embed_i32)REDDO2D_WAY_DOWN : (embed_i32)facing;
    world->sprite[row] = world_walk_sprite(world, row, world->sprite[row]);
}

// The sides from the row `row` toward the first instance of the object `object`, or away from it where `away` is 1.
// The first one goes along the longer way, and the other one along the shorter way, REDDO2D_NONE where it has none. The
// answer is 0 where the object has no instance, or where the two are in one cell
static int walk_toward(const Reddo2dWorld *world, unsigned int row, unsigned int object, int away, unsigned int *ways)
{
    const unsigned int other = world_first(world, object);
    embed_i32 cell[2];
    embed_i32 from[2];
    embed_i32 to[2] = {0, 0};
    walk_cell(world, cell);
    walk_place(world, row, cell, from);
    if (other != REDDO2D_NONE)
    {
        walk_place(world, other, cell, to);
    }
    const embed_i32 turn = away ? -1 : 1;
    const embed_i32 across = (to[0] - from[0]) * turn;
    const embed_i32 down = (to[1] - from[1]) * turn;
    const unsigned int side = (across == 0) ? REDDO2D_NONE : ((across < 0) ? REDDO2D_WAY_LEFT : REDDO2D_WAY_RIGHT);
    const unsigned int rise = (down == 0) ? REDDO2D_NONE : ((down < 0) ? REDDO2D_WAY_UP : REDDO2D_WAY_DOWN);
    const embed_i32 wide = (across < 0) ? -across : across;
    const embed_i32 high = (down < 0) ? -down : down;
    ways[0] = (wide > high) ? side : rise;
    ways[1] = (wide > high) ? rise : side;
    return (other != REDDO2D_NONE) && (ways[0] != REDDO2D_NONE);
}

// the side of the row `row`, down for one that never turned
static unsigned int walk_facing(const Reddo2dWorld *world, unsigned int row)
{
    const embed_i32 facing = WALK(world, REDDO2D_WALK_FACING, row);
    return (facing < 0) ? REDDO2D_WAY_DOWN : (unsigned int)facing;
}

// The turn of the row `row` by the code `way`, with the object `object` of a turn toward it or away from it
static void walk_turned(Reddo2dWorld *world, unsigned int row, unsigned int way, unsigned int object)
{
    // the side after a quarter of a turn to the right, from down, left, right and up
    static const unsigned int right[REDDO2D_FACINGS] = {REDDO2D_WAY_LEFT, REDDO2D_WAY_UP, REDDO2D_WAY_DOWN,
                                                        REDDO2D_WAY_RIGHT};
    const unsigned int facing = walk_facing(world, row);
    unsigned int ways[2] = {facing, REDDO2D_NONE};
    unsigned int next = way;
    switch (way)
    {
    case REDDO2D_WAY_RIGHT_90:
        next = right[facing];
        break;
    case REDDO2D_WAY_LEFT_90:
        next = walk_back(right[facing]);
        break;
    case REDDO2D_WAY_EITHER_90:
        next = (walk_random(world, 2u) == 0u) ? right[facing] : walk_back(right[facing]);
        break;
    case REDDO2D_WAY_BACKWARD:
        next = walk_back(facing);
        break;
    case REDDO2D_WAY_RANDOM:
        next = walk_random(world, REDDO2D_FACINGS);
        break;
    case REDDO2D_WAY_TOWARD:
    case REDDO2D_WAY_AWAY:
        next = walk_toward(world, row, object, way == REDDO2D_WAY_AWAY, ways) ? ways[0] : facing;
        break;
    default:
        break;
    }
    world_walk_faced(world, row, next);
}

// The jump of the row `row` by `across` and `down` cells. Nothing stops it on its way, as it goes through the air
static void walk_jumped(Reddo2dWorld *world, unsigned int row, embed_i32 across, embed_i32 down)
{
    embed_i32 cell[2];
    walk_cell(world, cell);
    const embed_i32 wide = (across < 0) ? -across : across;
    const embed_i32 high = (down < 0) ? -down : down;
    if (wide > high)
    {
        world_walk_faced(world, row, (across < 0) ? REDDO2D_WAY_LEFT : REDDO2D_WAY_RIGHT);
    }
    else if (high != 0)
    {
        world_walk_faced(world, row, (down < 0) ? REDDO2D_WAY_UP : REDDO2D_WAY_DOWN);
    }
    // a walker that turns for the first time here stands as one from now on
    world_walk_faced(world, row, walk_facing(world, row));
    // a jump of more cells goes higher, and it takes longer
    const embed_i32 far = (wide > high) ? (wide + (high / 2)) : (high + (wide / 2));
    const embed_i32 peak = 6 + far;
    WALK(world, REDDO2D_WALK_MOVING, row) = REDDO2D_WALK_JUMPS;
    WALK(world, REDDO2D_WALK_TO_X, row) = world_kept((embed_i64)world->x[row] + ((embed_i64)across * cell[0]));
    WALK(world, REDDO2D_WALK_TO_Y, row) = world_kept((embed_i64)world->y[row] + ((embed_i64)down * cell[1]));
    WALK(world, REDDO2D_WALK_PEAK, row) = peak;
    WALK(world, REDDO2D_WALK_COUNT, row) = 2 * peak;
    WALK(world, REDDO2D_WALK_GROUND, row) = world->z[row];
}

int world_walk_placed(const Reddo2dWorld *world, unsigned int row)
{
    const int there = (world->x[row] == WALK(world, REDDO2D_WALK_TO_X, row)) &&
                      (world->y[row] == WALK(world, REDDO2D_WALK_TO_Y, row));
    return (WALK(world, REDDO2D_WALK_MOVING, row) != 0) || ((WALK(world, REDDO2D_WALK_FACING, row) >= 0) && there);
}

// whether the row `row` is between two cells, or in a jump
static int walk_goes(const Reddo2dWorld *world, unsigned int row)
{
    return (WALK(world, REDDO2D_WALK_MOVING, row) != 0) &&
           ((world->x[row] != WALK(world, REDDO2D_WALK_TO_X, row)) ||
            (world->y[row] != WALK(world, REDDO2D_WALK_TO_Y, row)) || (WALK(world, REDDO2D_WALK_COUNT, row) != 0));
}

int world_walk_busy(const Reddo2dWorld *world, unsigned int row)
{
    return walk_goes(world, row) || (WALK(world, REDDO2D_WALK_LEFT, row) != 0);
}

void world_walk_put(Reddo2dWorld *world, unsigned int row)
{
    const int jumps = WALK(world, REDDO2D_WALK_COUNT, row) != 0;
    world->z[row] = jumps ? WALK(world, REDDO2D_WALK_GROUND, row) : world->z[row];
    WALK(world, REDDO2D_WALK_COUNT, row) = 0;
    WALK(world, REDDO2D_WALK_MOVING, row) = 0;
    WALK(world, REDDO2D_WALK_TO_X, row) = world->x[row];
    WALK(world, REDDO2D_WALK_TO_Y, row) = world->y[row];
}

void world_walk_ordered(Reddo2dWorld *world, unsigned int row, const Reddo2dAction *action)
{
    // the codes and the counts of a walk are small whole numbers
    const unsigned int way = (unsigned int)action->box[0];
    if (action->verb == REDDO2D_VERB_TURN)
    {
        walk_turned(world, row, way, action->second_object);
        return;
    }
    if (action->verb == REDDO2D_VERB_INTERACT)
    {
        // the order waits for the end of the cell that the walker is on its way to
        WALK(world, REDDO2D_WALK_MEETS, row) |= (embed_i32)WALK_MEETS_INTERACT;
        return;
    }
    if (world_walk_busy(world, row))
    {
        // a walker takes its next order where it stands
        return;
    }
    if (action->verb == REDDO2D_VERB_JUMP)
    {
        walk_jumped(world, row, action->box[0], action->box[1]);
        return;
    }
    WALK(world, REDDO2D_WALK_WAY, row) = action->box[0];
    WALK(world, REDDO2D_WALK_LEFT, row) = action->box[1];
    WALK(world, REDDO2D_WALK_SKIPS, row) = action->box[2];
    // the place of an object is below REDDO2D_OBJECTS, and REDDO2D_NONE goes as -1
    WALK(world, REDDO2D_WALK_OBJECT, row) = (embed_i32)action->second_object;
}

// The side of the row `row` for a way across a corner. A walker with its back to the way turns round, and another one
// keeps its side
static void walk_cornered(Reddo2dWorld *world, unsigned int row, unsigned int way)
{
    if (way >= WALK_WAYS)
    {
        return;
    }
    const unsigned int across = (s_ways[way][0] < 0) ? REDDO2D_WAY_LEFT : REDDO2D_WAY_RIGHT;
    const unsigned int down = (s_ways[way][1] < 0) ? REDDO2D_WAY_UP : REDDO2D_WAY_DOWN;
    const unsigned int facing = walk_facing(world, row);
    const unsigned int next = (facing == walk_back(across)) ? across : ((facing == walk_back(down)) ? down : facing);
    world_walk_faced(world, row, next);
}

// The next cell of the order of the row `row` begun. The answer is WALK_BEGUN, or WALK_CLOSED for a closed way.
// It is WALK_NOWHERE for a walker at the instance that it goes to, and for an object with no instance
#define WALK_CLOSED 0u
#define WALK_BEGUN 1u
#define WALK_NOWHERE 2u
static unsigned int walk_begun(Reddo2dWorld *world, unsigned int row)
{
    embed_i32 cell[2];
    embed_i32 from[2];
    walk_cell(world, cell);
    walk_place(world, row, cell, from);
    const unsigned int code = (unsigned int)WALK(world, REDDO2D_WALK_WAY, row);
    const unsigned int facing = walk_facing(world, row);
    const int back = code == REDDO2D_WAY_BACKWARD;
    const int aimed = (code == REDDO2D_WAY_TOWARD) || (code == REDDO2D_WAY_AWAY);
    unsigned int ways[2] = {code, REDDO2D_NONE};
    ways[0] = (code == REDDO2D_WAY_FORWARD) ? facing : ways[0];
    ways[0] = back ? walk_back(facing) : ways[0];
    ways[0] = (code == REDDO2D_WAY_RANDOM) ? walk_random(world, REDDO2D_FACINGS) : ways[0];
    // -1 is REDDO2D_NONE
    const unsigned int object = (unsigned int)WALK(world, REDDO2D_WALK_OBJECT, row);
    if (aimed && !walk_toward(world, row, object, code == REDDO2D_WAY_AWAY, ways))
    {
        return WALK_NOWHERE;
    }
    unsigned int way = REDDO2D_NONE;
    for (unsigned int at = 0u; (way == REDDO2D_NONE) && (at < 2u) && (ways[at] != REDDO2D_NONE); at += 1u)
    {
        way = walk_open(world, row, cell, from, ways[at]) ? ways[at] : REDDO2D_NONE;
    }
    const unsigned int turn = (way != REDDO2D_NONE) ? way : ways[0];
    if (turn >= REDDO2D_FACINGS)
    {
        walk_cornered(world, row, turn);
    }
    else
    {
        world_walk_faced(world, row, back ? facing : turn);
    }
    if (way == REDDO2D_NONE)
    {
        // a way across a corner has no one cell in front of it. The mark of a side is 4 at most
        const unsigned int side = (ways[0] < REDDO2D_FACINGS) ? (ways[0] + 1u) : 0u;
        WALK(world, REDDO2D_WALK_MEETS, row) |= (embed_i32)(side << WALK_MEETS_SIDE);
        return WALK_CLOSED;
    }
    WALK(world, REDDO2D_WALK_MOVING, row) = REDDO2D_WALK_GOES;
    WALK(world, REDDO2D_WALK_TO_X, row) = world_kept((embed_i64)world->x[row] + ((embed_i64)s_ways[way][0] * cell[0]));
    WALK(world, REDDO2D_WALK_TO_Y, row) = world_kept((embed_i64)world->y[row] + ((embed_i64)s_ways[way][1] * cell[1]));
    return WALK_BEGUN;
}

// the place `from` by `step` toward `to`, and no further
static embed_i32 walk_nearer(embed_i32 from, embed_i32 to, embed_i32 step)
{
    const embed_i64 way = (embed_i64)to - from;
    const embed_i64 kept = (way > step) ? step : ((way < -(embed_i64)step) ? -(embed_i64)step : way);
    // a place between two places of 32 bits holds in 32 bits
    return (embed_i32)(from + kept);
}

// the jump of the row `row` by one step: its share of the rest of the way, and its height over the ground
static void walk_flown(Reddo2dWorld *world, unsigned int row, const embed_i32 *cell)
{
    const embed_i32 left = WALK(world, REDDO2D_WALK_COUNT, row);
    const embed_i32 peak = WALK(world, REDDO2D_WALK_PEAK, row);
    const embed_i32 next = left - 1;
    // a share of a way between two places of 32 bits holds in 32 bits
    world->x[row] += (embed_i32)(((embed_i64)WALK(world, REDDO2D_WALK_TO_X, row) - world->x[row]) / left);
    world->y[row] += (embed_i32)(((embed_i64)WALK(world, REDDO2D_WALK_TO_Y, row) - world->y[row]) / left);
    WALK(world, REDDO2D_WALK_COUNT, row) = next;
    const embed_i64 from = next - peak;
    const embed_i64 height = ((((embed_i64)peak * peak) - (from * from)) * cell[1]) / (2 * WALK_JUMP_CELL);
    world->z[row] = world_kept(WALK(world, REDDO2D_WALK_GROUND, row) + height);
}

void world_walks_stepped(Reddo2dWorld *world, unsigned int count)
{
    embed_i32 cell[2];
    walk_cell(world, cell);
    for (unsigned int row = 0u; (world->walks != 0u) && (row < count); row += 1u)
    {
        if (!REDDO2D_ACTIVE(world->flags[row]))
        {
            continue;
        }
        const int there = (WALK(world, REDDO2D_WALK_COUNT, row) == 0) &&
                          (world->x[row] == WALK(world, REDDO2D_WALK_TO_X, row)) &&
                          (world->y[row] == WALK(world, REDDO2D_WALK_TO_Y, row));
        WALK(world, REDDO2D_WALK_MOVING, row) = there ? 0 : WALK(world, REDDO2D_WALK_MOVING, row);
        if ((WALK(world, REDDO2D_WALK_MOVING, row) == 0) && (WALK(world, REDDO2D_WALK_LEFT, row) != 0))
        {
            const unsigned int begins = walk_begun(world, row);
            const int goes = (begins == WALK_BEGUN) || (WALK(world, REDDO2D_WALK_SKIPS, row) != 0);
            const embed_i32 left = WALK(world, REDDO2D_WALK_LEFT, row) - (goes ? 1 : 0);
            WALK(world, REDDO2D_WALK_LEFT, row) = (begins == WALK_NOWHERE) ? 0 : left;
        }
        if (WALK(world, REDDO2D_WALK_MOVING, row) == REDDO2D_WALK_GOES)
        {
            const embed_i32 own = WALK(world, REDDO2D_WALK_SPEED, row);
            const embed_i32 speed = (own > 0) ? own : (cell[0] / WALK_STEPS);
            world->x[row] = walk_nearer(world->x[row], WALK(world, REDDO2D_WALK_TO_X, row), speed);
            world->y[row] = walk_nearer(world->y[row], WALK(world, REDDO2D_WALK_TO_Y, row), speed);
        }
        // a jump with no step left has no share of the way
        if ((WALK(world, REDDO2D_WALK_MOVING, row) == REDDO2D_WALK_JUMPS) && (WALK(world, REDDO2D_WALK_COUNT, row) > 0))
        {
            walk_flown(world, row, cell);
        }
        const int ends = (WALK(world, REDDO2D_WALK_MOVING, row) != 0) && !walk_goes(world, row);
        WALK(world, REDDO2D_WALK_MEETS, row) |= ends ? (embed_i32)WALK_MEETS_ARRIVE : 0;
    }
}

// The rules of the event `event` of the row `row` with each other instance in the cell `place`, or on its way to it.
// The answer is whether the conditions of one rule hold
static int walk_met(Reddo2dWorld *world, unsigned int event, unsigned int row, const embed_i32 *cell,
                    const embed_i32 *place)
{
    const unsigned int count = world->count;
    int held = 0;
    for (unsigned int other = 0u; other < count; other += 1u)
    {
        embed_i32 its[2];
        walk_place(world, other, cell, its);
        const int there = (other != row) && (its[0] == place[0]) && (its[1] == place[1]);
        // a rule can take either instance out of the world
        if (there && REDDO2D_ACTIVE(world->flags[other]) && REDDO2D_ACTIVE(world->flags[row]))
        {
            held = world_pair_run(world, event, row, other) || held;
        }
    }
    return held;
}

// whether the cell `place` of the map is a counter
static int walk_counter(const Reddo2dWorld *world, const embed_i32 *place)
{
    const PhysicsTiles *const tiles = world->tiles;
    const Reddo2dMap *const map =
        ((world->maps != EMBED_NULL) && (world->room != REDDO2D_NONE)) ? world->maps[world->room] : EMBED_NULL;
    if ((tiles == EMBED_NULL) || (map == EMBED_NULL) || (place[0] < 0) || (place[1] < 0) ||
        (place[0] >= (embed_i32)tiles->columns) || (place[1] >= (embed_i32)tiles->rows))
    {
        return 0;
    }
    // the place is inside the map here
    const unsigned int at = ((unsigned int)place[1] * tiles->columns) + (unsigned int)place[0];
    return reddo2d_map_flagged(&map->bits[at * map->flag_words], world->walk_counter);
}

// The order of the row `row` to interact, in its cell `place`. The instances of its own cell come first. Those in front
// of it come where no conditions hold for the first ones, and those behind a counter come last
static void walk_used(Reddo2dWorld *world, unsigned int row, const embed_i32 *cell, const embed_i32 *place)
{
    const unsigned int facing = walk_facing(world, row);
    embed_i32 front[2] = {place[0] + s_ways[facing][0], place[1] + s_ways[facing][1]};
    int held = walk_met(world, REDDO2D_EVENT_INTERACT, row, cell, place);
    held = held || walk_met(world, REDDO2D_EVENT_INTERACT, row, cell, front);
    if (!held && walk_counter(world, front))
    {
        front[0] += s_ways[facing][0];
        front[1] += s_ways[facing][1];
        (void)walk_met(world, REDDO2D_EVENT_INTERACT, row, cell, front);
    }
}

void world_walks_met(Reddo2dWorld *world, unsigned int count)
{
    embed_i32 cell[2];
    walk_cell(world, cell);
    for (unsigned int row = 0u; (world->walks != 0u) && (row < count); row += 1u)
    {
        // the marks are small whole numbers
        const unsigned int meets = (unsigned int)WALK(world, REDDO2D_WALK_MEETS, row);
        if ((meets == 0u) || !REDDO2D_ACTIVE(world->flags[row]))
        {
            continue;
        }
        const int waits = walk_goes(world, row);
        WALK(world, REDDO2D_WALK_MEETS, row) = waits ? (embed_i32)(meets & WALK_MEETS_INTERACT) : 0;
        embed_i32 place[2];
        walk_place(world, row, cell, place);
        const unsigned int side = meets >> WALK_MEETS_SIDE;
        if (side != 0u)
        {
            const embed_i32 front[2] = {place[0] + s_ways[side - 1u][0], place[1] + s_ways[side - 1u][1]};
            (void)walk_met(world, REDDO2D_EVENT_BUMP, row, cell, front);
        }
        if ((meets & WALK_MEETS_ARRIVE) != 0u)
        {
            (void)walk_met(world, REDDO2D_EVENT_ARRIVE, row, cell, place);
        }
        if (!waits && ((meets & WALK_MEETS_INTERACT) != 0u) && REDDO2D_ACTIVE(world->flags[row]))
        {
            walk_used(world, row, cell, place);
        }
    }
}

int world_walk_still(const Reddo2dWorld *world, unsigned int row)
{
    const int walks =
        (WALK(world, REDDO2D_WALK_MOVING, row) == REDDO2D_WALK_GOES) && (WALK(world, REDDO2D_WALK_ANIMATED, row) != 0);
    return (WALK(world, REDDO2D_WALK_FACING, row) >= 0) && !walks && (WALK(world, REDDO2D_WALK_MARKS, row) == 0);
}

void world_walk_flags(Reddo2dWorld *world, const Reddo2dMap *map)
{
    for (unsigned int side = 0u; side < REDDO2D_FACINGS; side += 1u)
    {
        world->walk_flag[side] = EMBED_CALL(reddo2d_map.flag, Reddo2dMapCfg, .map_read = map,
                                            .name = game_word_at(GAME_WORDS_TILE_FLAG, side));
    }
    world->walk_counter = EMBED_CALL(reddo2d_map.flag, Reddo2dMapCfg, .map_read = map,
                                     .name = game_word_at(GAME_WORDS_TILE_FLAG, REDDO2D_FACINGS));
}
