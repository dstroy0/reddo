// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_test.c: the check of the world of a game. The instances of the start come with their create events. An alarm
// runs its event at 0, a key that stays down moves an instance, and the frames of a sprite run its end. A collision
// takes a value off one instance and destroys the other. Then an event of the game makes a new one, and the view
// follows the hero inside the room. A button of a pad runs its event.
//
// The `image_xscale` of `self` mirrors a make from its place. A value comes from a variable of `self` or of the first
// instance of an object, and a multiply takes the product. A button of one pad runs on that pad alone.
//
// Two worlds with the same keys give the same digest at each step, and a world with other keys does not. The solid
// tiles of a room stop a solid instance and its speed. A walker pushes a stander through their pushboxes, at half its
// speed, and an instance with no pushbox walks through them.
//
// The root motion of a sprite moves an instance across. It moves between the frames and past the end of the loop, and
// a scale of -1 turns the move round. The world keeps the sounds that each step plays. Last, a make comes at the end of
// a limb, or at the contact of a collision.
//
// A place in depth keeps two instances apart, and a child goes into the scene with its parent. A game with no such
// place keeps the digest that it had
#include "../../../../../../includes/reddo/reddo2d/world.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// the cells of the tables of the games of the check, at the alignment of a double
#define CHECK_CELL_DOUBLES (1u << 16u)
static double s_cell[CHECK_CELL_DOUBLES];
static double s_cell_walls[CHECK_CELL_DOUBLES];
static double s_cell_grown[CHECK_CELL_DOUBLES];
static double s_cell_pushes[CHECK_CELL_DOUBLES];
static double s_cell_roots[CHECK_CELL_DOUBLES];
static double s_cell_sounds[CHECK_CELL_DOUBLES];
static double s_cell_places[CHECK_CELL_DOUBLES];
static double s_cell_deep[CHECK_CELL_DOUBLES];
static Reddo2dGame s_game;
static Reddo2dGame s_game_walls;
static Reddo2dGame s_game_grown;
static Reddo2dGame s_game_pushes;
static Reddo2dGame s_game_roots;
static Reddo2dGame s_game_sounds;
static Reddo2dGame s_game_places;
static Reddo2dGame s_game_deep;

// The worlds of the check: the world of the hero, its twin, and another with other keys. The worlds of the walls, the
// grown grammar, the pushes, the root motion, the sounds, the places and the depth follow
static Reddo2dWorld s_world;
static Reddo2dWorld s_twin;
static Reddo2dWorld s_other;
static Reddo2dWorld s_walls;
static Reddo2dWorld s_grown;
static Reddo2dWorld s_pushes;
static Reddo2dWorld s_roots;
static Reddo2dWorld s_sounds;
static Reddo2dWorld s_places;
static Reddo2dWorld s_deep;

// the game of the hero
static const char s_text[] = "game check\n"
                             "view 100 80\n"
                             "speed 10\n"
                             "atlas a a.atlas\n"
                             "object actor\n"
                             "object actor.hero sprite_index a.hero\n"
                             "object rock sprite_index a.rock\n"
                             "variable actor.hero health 3\n"
                             "instance actor.hero 20 20\n"
                             "instance rock 60 20\n"
                             "create.actor.hero self.alarm.0.set(3)\n"
                             "alarm.0.actor.hero self.hspeed.set(px 2)\n"
                             "key.Right.down actor.hero.x.add(px 1)\n"
                             "collision.actor.hero.rock self.health.add(-1)\n"
                             "collision.actor.hero.rock other.destroy\n"
                             "step.actor.hero self.health.below(3) self.vspeed.set(1)\n"
                             "animation_end.actor.hero self.image_speed.set(0)\n"
                             "create view.follow(actor.hero)\n"
                             "step rock.number.below(1) instance.create(rock px 90 20)\n"
                             "pad.a.pressed actor.hero.y.set(px 5)\n";

// The game of the grown grammar: a fighter that faces left makes a punch from its place. It reads the place of a foe,
// halves its power each step, and moves on a press of the second pad alone
static const char s_grown_text[] = "game grown\n"
                                   "atlas a a.atlas\n"
                                   "object fighter sprite_index a.hero image_xscale -1\n"
                                   "object punch sprite_index a.rock\n"
                                   "object foe sprite_index a.rock\n"
                                   "variable fighter power 4\n"
                                   "variable fighter seen 0\n"
                                   "instance fighter 40 20\n"
                                   "instance foe 200 20\n"
                                   "create.fighter instance.create(punch relative px 10 -2)\n"
                                   "step.fighter self.seen.set(foe.x)\n"
                                   "step.fighter self.power.multiply(0.5)\n"
                                   "step.fighter self.power.below(self.seen) self.vspeed.set(self.power)\n"
                                   "pad.1.a.pressed fighter.x.add(px 3)\n";

// the game of the walls: a solid box that moves right into a wall
static const char s_walls_text[] = "game walls\n"
                                   "atlas a a.atlas\n"
                                   "object box sprite_index a.rock solid true hspeed 3\n"
                                   "instance box 20 20\n";

// The game of the pushes: a walker walks right into a stander, and their pushboxes push. A ghost with no pushbox walks
// left through both
static const char s_pushes_text[] = "game pushes\n"
                                    "atlas a a.atlas\n"
                                    "object walker sprite_index a.rock pushbox 8 hspeed 2\n"
                                    "object stander sprite_index a.rock pushbox 8\n"
                                    "object ghost sprite_index a.rock hspeed -2\n"
                                    "instance walker 20 20\n"
                                    "instance stander 40 20\n"
                                    "instance ghost 60 20\n";

// The game of the depth: a walker walks right, and it goes 1 pixel into the scene in each step where Right is down. A
// stander is in its way, 10 pixels into the scene. A post with no thickness is past the stander. The walker makes a
// flash at itself, and it has a hat, which is its child
static const char s_deep_text[] = "game deep\n"
                                  "atlas a a.atlas\n"
                                  "object walker sprite_index a.rock pushbox 8 hspeed 2 thickness 6\n"
                                  "object stander sprite_index a.rock pushbox 8 z 10 thickness 6\n"
                                  "object post sprite_index a.rock z 30\n"
                                  "object hat z 2\n"
                                  "object flash\n"
                                  "variable walker met 0\n"
                                  "variable walker posts 0\n"
                                  "instance walker 20 20\n"
                                  "instance stander 40 20\n"
                                  "instance post 60 20\n"
                                  "create.walker instance.create(hat child px 0 -4)\n"
                                  "key.Right.down walker.z.add(px 1)\n"
                                  "key.Left.pressed walker.x.set(20)\n"
                                  "key.Left.pressed walker.z.set(8)\n"
                                  "key.Up.pressed instance.create(flash px 0 0)\n"
                                  "alarm.0.walker instance.create(flash relative px 0 0)\n"
                                  "collision.walker.stander self.met.add(1)\n"
                                  "collision.walker.post self.posts.add(1)\n";

// The game of the root motion: a strider and a mirror walk by their root motion, one to each side. A slider plays the
// same walk with no root motion, and it stays. A press of Right changes the sprite of the slider
static const char s_roots_text[] = "game roots\n"
                                   "atlas a a.atlas\n"
                                   "object strider sprite_index a.walk root_motion true\n"
                                   "object mirror sprite_index a.walk root_motion true image_xscale -1\n"
                                   "object slider sprite_index a.walk\n"
                                   "instance strider 100 20\n"
                                   "instance mirror 100 20\n"
                                   "instance slider 100 20\n"
                                   "key.Right.pressed slider.sprite_index.set(a.hero)\n";

// the root of each frame of the walk and of the next frame: the planted foot goes back 3 pixels each frame
static const embed_i32 s_walk_roots[4][2] = {{0, REDDO2D_FIXED(3)},
                                             {REDDO2D_FIXED(3), REDDO2D_FIXED(6)},
                                             {REDDO2D_FIXED(6), REDDO2D_FIXED(9)},
                                             {REDDO2D_FIXED(9), REDDO2D_FIXED(12)}};

// The sprites of the games, in the order of their names: a hero of 4 frames and a rock of 1, each 8 pixels across.
// Last is a walk of 4 frames with its root motion
static const Reddo2dSprite s_sprites[3] = {
    {"a.hero", 4u, REDDO2D_FIXED(1) / 2, REDDO2D_FIXED(-4), REDDO2D_FIXED(-4), REDDO2D_FIXED(4), REDDO2D_FIXED(4),
     EMBED_NULL},
    {"a.rock", 1u, 0, REDDO2D_FIXED(-4), REDDO2D_FIXED(-4), REDDO2D_FIXED(4), REDDO2D_FIXED(4), EMBED_NULL},
    {"a.walk", 4u, REDDO2D_FIXED(1) / 2, REDDO2D_FIXED(-4), REDDO2D_FIXED(-4), REDDO2D_FIXED(4), REDDO2D_FIXED(4),
     s_walk_roots},
};

// a grid of 8 by 8 tiles of 16 pixels with a wall at column 3, by rows and by columns
static unsigned char s_grid[64];
static unsigned char s_grid_down[64];

// the length of a terminated text of the check, a few hundred bytes at most
static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 1u << 20u);
}

// the text read into `game` with its tables in `cell` of `bytes`: the answer
static unsigned int read_of(const char *text, Reddo2dGame *game, double *cell, unsigned long long bytes)
{
    Reddo2dGameCounts counts;
    unsigned int line = 0u;
    if ((EMBED_CALL(reddo2d_game.counted, Reddo2dGameCfg, .text = text, .length = length_of(text),
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_game.bytes, Reddo2dGameCfg, .counts = &counts) > bytes))
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_game.laid, Reddo2dGameCfg, .counts = &counts, .cell = cell, .game = game);
    return EMBED_CALL(reddo2d_game.read, Reddo2dGameCfg, .text = text, .length = length_of(text), .game = game,
                      .owner = g_view_owner, .line_out = &line);
}

// the world begun from the game of the hero in a room of 400 by 80 pixels: the answer
static unsigned int begun(Reddo2dWorld *world)
{
    return EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = world, .game = &s_game, .sprites = s_sprites,
                      .sprites_count = 2u, .room_width = 400u, .room_height = 80u);
}

// `steps` steps of the world, with the key `Right` down where `down` is 1
static void stepped(Reddo2dWorld *world, unsigned int steps, unsigned int down)
{
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = world, .name = "Right", .down = down);
    for (unsigned int at = 0u; at < steps; at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = world);
    }
}

// the first row of the world whose object is `object`, REDDO2D_NONE where none
static unsigned int row_of(const Reddo2dWorld *world, const char *object)
{
    const unsigned int index =
        REDDO2D_GAME_INDEX(EMBED_CALL(reddo2d_game.found, Reddo2dGameCfg, .game_read = world->game, .name = object));
    for (unsigned int row = 0u; row < world->count; row += 1u)
    {
        if (world->object[row] == index)
        {
            return row;
        }
    }
    return REDDO2D_NONE;
}

static void start_checked(void)
{
    check_that(read_of(s_text, &s_game, s_cell, EMBED_SIZEOF(s_cell)) == REDDO2D_READ, "the game of the hero reads");
    check_that(begun(&s_world) == REDDO2D_READ, "the world begins");
    const unsigned int hero = row_of(&s_world, "actor.hero");
    check_that((s_world.count == 2u) && (hero == 0u) && (s_world.x[hero] == REDDO2D_FIXED(20)) &&
                   (s_world.alarm[0][hero] == 3) && (s_world.variable[0][hero] == REDDO2D_FIXED(3)) &&
                   (s_world.sprite[hero] == 0u),
               "the instances of the start come with their values and their create events");
    check_that((s_world.keys == 1u) && (s_world.view_follow == s_world.object[hero]),
               "the world finds the keys of its rules, and the create event of the game runs");
}

static void steps_checked(void)
{
    stepped(&s_world, 2u, 0u);
    const unsigned int hero = row_of(&s_world, "actor.hero");
    check_that((s_world.alarm[0][hero] == 1) && (s_world.hspeed[hero] == 0), "an alarm counts down each step");
    stepped(&s_world, 1u, 0u);
    check_that((s_world.alarm[0][hero] == -1) && (s_world.hspeed[hero] == REDDO2D_FIXED(2)) &&
                   (s_world.x[hero] == REDDO2D_FIXED(22)),
               "an alarm that comes to 0 runs its event before the motion of the step");
    stepped(&s_world, 1u, 1u);
    check_that(s_world.x[hero] == REDDO2D_FIXED(25), "a key held moves an instance, and the motion adds its speed");
    check_that((s_world.image_index[hero] == REDDO2D_FIXED(2)) && (s_world.image_speed[hero] == REDDO2D_FIXED(1)),
               "the frame of a sprite moves by the image speed times the speed of the sprite");
    stepped(&s_world, 16u, 1u);
    check_that(s_world.image_speed[hero] == 0, "the frames of a sprite that pass its end run the end of the animation");
    const unsigned int rock = row_of(&s_world, "rock");
    check_that((s_world.variable[0][hero] == REDDO2D_FIXED(2)) && (s_world.vspeed[hero] == REDDO2D_FIXED(1)),
               "a collision takes a value off the hero, and its step event sees the value");
    check_that((s_world.count == 2u) && (rock == 1u) && (s_world.x[rock] == REDDO2D_FIXED(90)) &&
                   (s_world.id[rock] == 2u),
               "the collision destroys the rock, and the step of the game makes a new one after the rows that stay");
    check_that(s_world.view_x == (s_world.x[hero] - REDDO2D_FIXED(50)), "the view keeps the hero in its middle");
    Reddo2dPads pads;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &pads, .val = 0, .bytes = EMBED_SIZEOF(pads));
    pads.pads[1].pressed = 1u << GAMEPAD_SOUTH;
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world, .pads = &pads);
    check_that(s_world.y[hero] == REDDO2D_FIXED(6), "a press of a button of any pad runs its event");
}

static void digests_checked(void)
{
    (void)begun(&s_world);
    (void)begun(&s_twin);
    (void)begun(&s_other);
    unsigned int same = 1u;
    unsigned int other = 0u;
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        unsigned char one[REDDO2D_DIGEST_BYTES];
        unsigned char two[REDDO2D_DIGEST_BYTES];
        unsigned char three[REDDO2D_DIGEST_BYTES];
        stepped(&s_world, 1u, step % 3u == 0u);
        stepped(&s_twin, 1u, step % 3u == 0u);
        stepped(&s_other, 1u, step % 4u == 0u);
        EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &s_world, .digest_out = one);
        EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &s_twin, .digest_out = two);
        EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &s_other, .digest_out = three);
        same &=
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one, .other = two, .bytes = REDDO2D_DIGEST_BYTES) == 0) ? 1u : 0u;
        other |= (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one, .other = three, .bytes = REDDO2D_DIGEST_BYTES) != 0)
                     ? 1u
                     : 0u;
    }
    check_that(same == 1u, "two worlds with the same keys give the same digest at each step");
    check_that(other == 1u, "a world with other keys gives another digest");
}

static void grown_checked(void)
{
    check_that(read_of(s_grown_text, &s_game_grown, s_cell_grown, EMBED_SIZEOF(s_cell_grown)) == REDDO2D_READ,
               "the game of the grown grammar reads");
    check_that(EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_grown, .game = &s_game_grown,
                          .sprites = s_sprites, .sprites_count = 2u, .room_width = 400u,
                          .room_height = 80u) == REDDO2D_READ,
               "the world of the grown grammar begins");
    const unsigned int fighter = row_of(&s_grown, "fighter");
    const unsigned int punch = row_of(&s_grown, "punch");
    check_that((punch != REDDO2D_NONE) && (s_grown.x[punch] == REDDO2D_FIXED(30)) &&
                   (s_grown.y[punch] == REDDO2D_FIXED(18)) && (s_grown.image_xscale[punch] == REDDO2D_FIXED(-1)),
               "the `image_xscale` of `self` mirrors a relative make, and the new instance takes that `image_xscale`");
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_grown);
    check_that((s_grown.variable[1][fighter] == REDDO2D_FIXED(200)) &&
                   (s_grown.variable[0][fighter] == REDDO2D_FIXED(2)),
               "a value comes from the first instance of an object, and a multiply takes the product");
    check_that(s_grown.vspeed[fighter] == REDDO2D_FIXED(2), "a condition and an action take values of `self`");
    Reddo2dPads pads;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &pads, .val = 0, .bytes = EMBED_SIZEOF(pads));
    pads.pads[0].pressed = 1u << GAMEPAD_SOUTH;
    const embed_i32 x = s_grown.x[fighter];
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_grown, .pads = &pads);
    check_that(s_grown.x[fighter] == x, "a press of another pad does not run the event of one pad");
    pads.pads[0].pressed = 0u;
    pads.pads[1].pressed = 1u << GAMEPAD_SOUTH;
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_grown, .pads = &pads);
    check_that(s_grown.x[fighter] == (x + REDDO2D_FIXED(3)), "a press of its pad runs the event of one pad");
}

static void walls_checked(void)
{
    for (unsigned int at = 0u; at < 8u; at += 1u)
    {
        s_grid[(at * 8u) + 3u] = 1u;
        s_grid_down[24u + at] = 1u;
    }
    const PhysicsTiles tiles = {.solid = s_grid,
                                .solid_down = s_grid_down,
                                .columns = 8u,
                                .rows = 8u,
                                .width = REDDO2D_FIXED(16),
                                .height = REDDO2D_FIXED(16)};
    check_that(read_of(s_walls_text, &s_game_walls, s_cell_walls, EMBED_SIZEOF(s_cell_walls)) == REDDO2D_READ,
               "the game of the walls reads");
    check_that(EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_walls, .game = &s_game_walls,
                          .sprites = s_sprites, .sprites_count = 2u, .tiles = &tiles) == REDDO2D_READ,
               "the world of the walls begins");
    for (unsigned int step = 0u; step < 20u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_walls);
    }
    check_that((s_walls.x[0] == REDDO2D_FIXED(44)) && (s_walls.hspeed[0] == 0),
               "a solid instance stops at the edge of a solid tile, and its speed across stops");
}

static void pushes_checked(void)
{
    check_that(read_of(s_pushes_text, &s_game_pushes, s_cell_pushes, EMBED_SIZEOF(s_cell_pushes)) == REDDO2D_READ,
               "the game of the pushes reads");
    check_that(EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_pushes, .game = &s_game_pushes,
                          .sprites = s_sprites, .sprites_count = 2u, .room_width = 400u,
                          .room_height = 80u) == REDDO2D_READ,
               "the world of the pushes begins");
    const unsigned int walker = row_of(&s_pushes, "walker");
    const unsigned int stander = row_of(&s_pushes, "stander");
    const unsigned int ghost = row_of(&s_pushes, "ghost");
    for (unsigned int step = 0u; step < 19u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_pushes);
    }
    const embed_i32 walked = s_pushes.x[walker];
    const embed_i32 stood = s_pushes.x[stander];
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_pushes);
    const embed_i32 gap = s_pushes.x[stander] - s_pushes.x[walker];
    check_that((s_pushes.x[stander] > REDDO2D_FIXED(40)) && (gap <= REDDO2D_FIXED(8)) &&
                   (gap >= (REDDO2D_FIXED(8) - 3)),
               "a walker pushes a stander, and their pushboxes rest with less than 4/65536 of a pixel over");
    const embed_i32 walker_moved = s_pushes.x[walker] - walked;
    const embed_i32 stander_moved = s_pushes.x[stander] - stood;
    check_that((walker_moved - stander_moved <= 1) && (stander_moved - walker_moved <= 1) &&
                   (walker_moved >= (REDDO2D_FIXED(1) - 1)) && (walker_moved <= REDDO2D_FIXED(1)),
               "in each step of a push, the walker and the stander each move by half the speed of the walker");
    check_that(s_pushes.x[ghost] == REDDO2D_FIXED(20), "an instance with no pushbox walks through the pushboxes");
}

static void roots_checked(void)
{
    check_that(read_of(s_roots_text, &s_game_roots, s_cell_roots, EMBED_SIZEOF(s_cell_roots)) == REDDO2D_READ,
               "the game of the root motion reads");
    check_that(EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_roots, .game = &s_game_roots,
                          .sprites = s_sprites, .sprites_count = 3u, .room_width = 400u,
                          .room_height = 80u) == REDDO2D_READ,
               "the world of the root motion begins");
    const unsigned int strider = row_of(&s_roots, "strider");
    const unsigned int mirror = row_of(&s_roots, "mirror");
    const unsigned int slider = row_of(&s_roots, "slider");
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_roots);
    check_that((s_roots.x[strider] == (REDDO2D_FIXED(101) + (REDDO2D_FIXED(1) / 2))) &&
                   (s_roots.x[mirror] == (REDDO2D_FIXED(98) + (REDDO2D_FIXED(1) / 2))) &&
                   (s_roots.x[slider] == REDDO2D_FIXED(100)),
               "half a frame moves by half the root of the frame, and a scale of -1 moves the other way");
    for (unsigned int step = 0u; step < 8u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_roots);
    }
    check_that((s_roots.x[strider] == (REDDO2D_FIXED(113) + (REDDO2D_FIXED(1) / 2))) &&
                   (s_roots.image_index[strider] == (REDDO2D_FIXED(1) / 2)),
               "a frame past the end of the loop adds the root of the whole loop");
    const embed_i32 index = s_roots.image_index[slider];
    check_that((s_roots.blend_ticks[slider] == 0) && (s_roots.sprite_previous[slider] == 2u) &&
                   (s_roots.image_index_previous[slider] == (index - (REDDO2D_FIXED(1) / 2))),
               "an instance keeps its sprite and its image index before the step, and no blend runs");
    stepped(&s_roots, 1u, 1u);
    check_that((s_roots.sprite[slider] == 0u) && (s_roots.blend_sprite[slider] == 2u) &&
                   (s_roots.blend_index[slider] == index) && (s_roots.blend_ticks[slider] == REDDO2D_BLEND_TICKS),
               "a change of the sprite starts a blend from the sprite and the image index before the step");
    stepped(&s_roots, 1u, 1u);
    const embed_i32 left = s_roots.blend_ticks[slider];
    stepped(&s_roots, REDDO2D_BLEND_TICKS, 1u);
    check_that((left == (REDDO2D_BLEND_TICKS - 1)) && (s_roots.blend_ticks[slider] == 0) &&
                   (s_roots.blend_sprite[slider] == 2u),
               "a blend goes one step on in each step, to 0");
}

// A game with two sounds, which plays both as the key `Right` goes down
static const char s_sounds_text[] = "game sounds\n"
                                    "view 32 24\n"
                                    "sound hit hit.wav\n"
                                    "sound clash clash.wav\n"
                                    "key.Right.pressed audio_play_sound(clash)\n"
                                    "key.Right.pressed audio_play_sound(hit)\n";

// The world keeps the sounds that a step plays, in their order, and the next step starts with none. A sound that the
// game does not name, and two sounds in one action, each stop the read
static void sounds_checked(void)
{
    check_that(read_of(s_sounds_text, &s_game_sounds, s_cell_sounds, EMBED_SIZEOF(s_cell_sounds)) == REDDO2D_READ,
               "a game with sounds reads");
    check_that((EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_sounds, .game = &s_game_sounds,
                           .sprites = s_sprites, .sprites_count = 2u) == REDDO2D_READ) &&
                   (s_sounds.sounds_played == 0u),
               "the world begins with no sound");
    stepped(&s_sounds, 1u, 1u);
    check_that((s_sounds.sounds_played == 2u) && (s_sounds.sound_played[0].sound == 1u) &&
                   (s_sounds.sound_played[1].sound == 0u),
               "a step keeps the sounds that it plays, in their order");
    stepped(&s_sounds, 1u, 1u);
    check_that(s_sounds.sounds_played == 0u, "the next step starts with no sound");
    check_that(read_of("game sounds\nview 32 24\nsound hit hit.wav\nstep audio_play_sound(gone)\n", &s_game_sounds,
                       s_cell_sounds, EMBED_SIZEOF(s_cell_sounds)) == REDDO2D_NAME_UNKNOWN,
               "a sound that the game does not name stops the read");
    check_that(read_of("game sounds\nview 32 24\nsound hit hit.wav\nstep audio_play_sound(hit hit)\n", &s_game_sounds,
                       s_cell_sounds, EMBED_SIZEOF(s_cell_sounds)) == REDDO2D_NUMBER,
               "an action with two sounds stops the read");
}

// The game of the places: a hero that faces left makes a flash at the end of a limb that it does not have. A rock
// overlaps it, and their collision makes a spark at the contact
static const char s_places_text[] = "game places\n"
                                    "atlas a a.atlas\n"
                                    "object hero sprite_index a.rock image_xscale -1\n"
                                    "object rock sprite_index a.rock\n"
                                    "object flash sprite_index a.rock\n"
                                    "object spark sprite_index a.rock\n"
                                    "instance hero 20 20\n"
                                    "instance rock 26 22\n"
                                    "create.hero instance.create(flash bone raze.target.arm.front)\n"
                                    "collision.hero.rock instance.create(spark contact)\n";

// A make at a limb that `self` does not have comes at the place of `self`, and it faces as `self` does. A make at the
// contact comes at the middle of the overlap of the two masks. A contact outside a collision, and a bone with no
// instance, each stop the read
static void places_checked(void)
{
    check_that(read_of(s_places_text, &s_game_places, s_cell_places, EMBED_SIZEOF(s_cell_places)) == REDDO2D_READ,
               "a game with places at a bone and at a contact reads");
    check_that(EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_places, .game = &s_game_places,
                          .sprites = s_sprites, .sprites_count = 2u, .room_width = 400u,
                          .room_height = 80u) == REDDO2D_READ,
               "the world of the places begins");
    const unsigned int flash = row_of(&s_places, "flash");
    check_that((flash != REDDO2D_NONE) && (s_places.x[flash] == REDDO2D_FIXED(20)) &&
                   (s_places.y[flash] == REDDO2D_FIXED(20)) && (s_places.image_xscale[flash] == REDDO2D_FIXED(-1)),
               "a make at a limb that self does not have comes at self, facing as self faces");
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_places);
    const unsigned int spark = row_of(&s_places, "spark");
    check_that((spark != REDDO2D_NONE) && (s_places.x[spark] == REDDO2D_FIXED(23)) &&
                   (s_places.y[spark] == REDDO2D_FIXED(21)),
               "a make at the contact comes at the middle of the overlap of the two masks");
    check_that(read_of("game places\nobject spark\nstep instance.create(spark contact)\n", &s_game_places,
                       s_cell_places, EMBED_SIZEOF(s_cell_places)) == REDDO2D_UNKNOWN,
               "a contact outside a collision stops the read");
    check_that(read_of("game places\nobject spark\nstep instance.create(spark bone raze.target.arm.front)\n",
                       &s_game_places, s_cell_places, EMBED_SIZEOF(s_cell_places)) == REDDO2D_UNKNOWN,
               "a bone in an event with no instance stops the read");
}

// the objects and the rules of the large game of the check
#define LARGE_OBJECTS 1500u
#define LARGE_RULES 6000u

// A game of more objects than 1024 and more rules than 4096 reads, and the last rule of the last object runs
static void large_checked(void)
{
    static char s_large[LARGE_RULES * 48u];
    static Reddo2dGame s_game_large;
    static double s_cell_large[1u << 23u];
    VerbaLinea line = mmgr_line_over(s_large, EMBED_SIZEOF(s_large));
    mmgr_line_put(&line, "game large\n");
    for (unsigned int at = 0u; at < LARGE_OBJECTS; at += 1u)
    {
        mmgr_line_put(&line, "object o");
        mmgr_line_decimal(&line, at, 1u);
        mmgr_line_put(&line, "\n");
    }
    mmgr_line_put(&line, "instance o1499 10 20\n");
    for (unsigned int at = 0u; at < LARGE_RULES; at += 1u)
    {
        mmgr_line_put(&line, "step.o");
        mmgr_line_decimal(&line, at % LARGE_OBJECTS, 1u);
        mmgr_line_put(&line, " self.x.add(px 1)\n");
    }
    check_that(mmgr_line_finish(&line) != 0u, "the text of the large game fits the check");
    check_that(read_of(s_large, &s_game_large, s_cell_large, EMBED_SIZEOF(s_cell_large)) == REDDO2D_READ,
               "a game of 1500 objects and 6000 rules reads");
    check_that(EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_places, .game = &s_game_large,
                          .sprites = s_sprites, .sprites_count = 2u, .room_width = 400u,
                          .room_height = 80u) == REDDO2D_READ,
               "the world of the large game begins");
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_places);
    check_that((s_places.count == 1u) && (s_places.x[0] == REDDO2D_FIXED(14)),
               "the four rules of the last object run in one step");
}

// `steps` steps of the world of the depth, with the key `name` down where `down` is 1
static void deep_stepped(const char *name, unsigned int steps, unsigned int down)
{
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_deep, .name = name, .down = down);
    for (unsigned int at = 0u; at < steps; at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_deep);
    }
}

// The global variables of the check. A step adds to one of them, and an instance takes one
static const char s_global_text[] = "game g\n"
                                    "global gold 99999990.5\n"
                                    "global open 0\n"
                                    "global debt -3\n"
                                    "object hero\n"
                                    "variable hero coins 7\n"
                                    "instance hero 5 0\n"
                                    "step global.open.equal(false) global.gold.add(hero.coins)\n"
                                    "step.hero global.gold.above(99999998) self.x.set(global.debt)\n"
                                    "step.hero global.gold.above(99999998) global.open.set(true)\n"
                                    "step.hero self.x.equal(global.debt) self.y.set(global.gold)\n";
static const char s_global_most_text[] = "game g\n"
                                         "global up 46341.5\n"
                                         "global down -2000000000\n"
                                         "global part 1000.5\n"
                                         "step global.up.multiply(global.up)\n"
                                         "step global.down.add(-2000000000)\n"
                                         "step global.part.multiply(-2.25)\n";

// the world of the game `text` with no sprites: 1, or 0 for a refusal
static int global_begun(const char *text)
{
    static double s_cell[4096];
    static Reddo2dGame s_game;
    return (read_of(text, &s_game, s_cell, EMBED_SIZEOF(s_cell)) == REDDO2D_READ) &&
           (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_world, .game = &s_game) == REDDO2D_READ);
}

static void globals_checked(void)
{
    // the names are in the order of their bytes: debt, gold, open
    check_that(global_begun(s_global_text) && (reddo2d_number_fixed(s_world.global[0]) == (-3LL * 65536LL)) &&
                   (reddo2d_number_fixed(s_world.global[1]) == ((99999990LL * 65536LL) + 32768LL)) &&
                   (reddo2d_number_fixed(s_world.global[2]) == 0),
               "the global variables begin at their values, past the range of a variable of an instance");
    stepped(&s_world, 1u, 0u);
    check_that((reddo2d_number_fixed(s_world.global[1]) == ((99999997LL * 65536LL) + 32768LL)) &&
                   (s_world.x[0] == REDDO2D_FIXED(5)),
               "a global variable takes a variable of an instance, and a condition reads it");
    stepped(&s_world, 2u, 0u);
    check_that((reddo2d_number_fixed(s_world.global[1]) == ((100000004LL * 65536LL) + 32768LL)) &&
                   (reddo2d_number_fixed(s_world.global[2]) == 65536) && (s_world.x[0] == REDDO2D_FIXED(-3)) &&
                   (s_world.y[0] == 2147483647),
               "an instance takes a global variable, and one past its range gives the nearest value");
    check_that(global_begun(s_global_most_text), "a game with global variables alone begins");
    stepped(&s_world, 1u, 0u);
    // the order of the names is down, part, up
    check_that((reddo2d_number_fixed(s_world.global[2]) == ((2147534622LL * 65536LL) + 16384LL)) &&
                   (reddo2d_number_fixed(s_world.global[0]) == (-4000000000LL * 65536LL)) &&
                   (reddo2d_number_fixed(s_world.global[1]) == -((2251LL * 65536LL) + 8192LL)),
               "a global variable has no end, and its product keeps the fraction");
}

static void deep_checked(void)
{
    check_that(read_of(s_deep_text, &s_game_deep, s_cell_deep, EMBED_SIZEOF(s_cell_deep)) == REDDO2D_READ,
               "the game of the depth reads");
    check_that(EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_deep, .game = &s_game_deep,
                          .sprites = s_sprites, .sprites_count = 2u, .room_width = 400u,
                          .room_height = 80u) == REDDO2D_READ,
               "the world of the depth begins");
    const unsigned int walker = row_of(&s_deep, "walker");
    const unsigned int stander = row_of(&s_deep, "stander");
    const unsigned int hat = row_of(&s_deep, "hat");
    check_that((s_deep.z[walker] == 0) && (s_deep.z[stander] == REDDO2D_FIXED(10)) &&
                   (s_deep.z[hat] == REDDO2D_FIXED(2)),
               "an instance comes at the z of its object, and a child adds the z of its parent");
    deep_stepped("Right", 20u, 0u);
    check_that((s_deep.x[walker] == REDDO2D_FIXED(60)) && (s_deep.x[stander] == REDDO2D_FIXED(40)) &&
                   (s_deep.variable[0][walker] == 0),
               "an instance walks past another that stands farther into the scene, with no push and no collision");
    check_that(s_deep.variable[1][walker] > 0, "an instance with no thickness meets each other at any depth");
    deep_stepped("Left", 1u, 1u);
    deep_stepped("Left", 9u, 0u);
    check_that((s_deep.x[stander] > REDDO2D_FIXED(40)) && (s_deep.variable[0][walker] > 0),
               "two instances nearer in depth than half of their thicknesses push and collide");
    deep_stepped("Right", 3u, 1u);
    check_that((s_deep.z[walker] == REDDO2D_FIXED(11)) && (s_deep.zprevious[walker] == REDDO2D_FIXED(10)) &&
                   (s_deep.z[hat] == REDDO2D_FIXED(13)) && (s_deep.zprevious[hat] == REDDO2D_FIXED(12)),
               "a rule moves an instance in depth, and its child goes with it");
    EMBED_CALL(reddo2d_world.put, Reddo2dWorldCfg, .world = &s_deep, .row = walker, .variable = REDDO2D_VARIABLE_ALARM,
               .value = REDDO2D_FIXED(1));
    deep_stepped("Right", 1u, 0u);
    const unsigned int flash = row_of(&s_deep, "flash");
    check_that((flash != REDDO2D_NONE) && (s_deep.z[flash] == s_deep.z[walker]) &&
                   (s_deep.zprevious[flash] == s_deep.z[flash]),
               "a make relative to self comes as far into the scene as self");
    EMBED_CALL(reddo2d_world.put, Reddo2dWorldCfg, .world = &s_deep, .row = walker, .variable = REDDO2D_VARIABLE_Z,
               .value = REDDO2D_FIXED(3));
    check_that((s_deep.zprevious[walker] == REDDO2D_FIXED(3)) && (s_deep.z[hat] == REDDO2D_FIXED(5)),
               "a caller that puts an instance in depth leaves no way between, and the child follows");
    check_that((s_deep.deep == 1u) && (s_pushes.deep == 0u), "a game with no place in depth keeps its digest");
    check_that(read_of("game deep\nobject a thickness -1\n", &s_game_deep, s_cell_deep, EMBED_SIZEOF(s_cell_deep)) ==
                   REDDO2D_RANGE,
               "a thickness below 0 stops the read");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    start_checked();
    steps_checked();
    digests_checked();
    grown_checked();
    walls_checked();
    pushes_checked();
    roots_checked();
    sounds_checked();
    places_checked();
    large_checked();
    deep_checked();
    globals_checked();
    return check_ended();
}
