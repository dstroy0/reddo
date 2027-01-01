// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// walk_test.c: the check of the instances that walk from cell to cell of a map. An order goes a count of cells, and a
// walker stands at a cell at its end. A solid tile, a side that a flag closes, the end of the map and another solid
// instance stop it. A way across a corner is open where one of its two sides is.
//
// A walker turns with its way, and its sprite turns with it. Its frames go on while it walks, without a stop between
// two cells. A jump goes over what is in its way. A cutscene waits for a walk, and a key gives one cell after another.
// A walker meets what closes its way, what is in the cell where it ends, and what it uses in front of it
#include "../../../../../../includes/reddo/reddo2d/world.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// A map of 5 by 4 cells of 16 pixels. The tile 1 is solid, and the tile 3 closes its foot. The tile 2 closes its right
// side, and it is a counter:
//   . . . . .
//   . # . 2 .
//   . . # . .
//   . 3 . . .
static const char s_map_text[] =
    "<map width=\"5\" height=\"4\" tilewidth=\"16\" tileheight=\"16\">"
    "<tileset firstgid=\"1\" name=\"t\" tilewidth=\"16\" tileheight=\"16\" tilecount=\"3\" columns=\"3\">"
    "<image source=\"t.png\" width=\"48\" height=\"16\"/>"
    "<tile id=\"0\"><properties><property name=\"solid\" type=\"bool\" value=\"true\"/></properties></tile>"
    "<tile id=\"1\"><properties><property name=\"no_right\" type=\"bool\" value=\"true\"/>"
    "<property name=\"counter\" type=\"bool\" value=\"true\"/></properties></tile>"
    "<tile id=\"2\"><properties><property name=\"no_down\" type=\"bool\" value=\"true\"/></properties></tile>"
    "</tileset><layer name=\"a\" width=\"5\" height=\"4\"><data encoding=\"csv\">"
    "0,0,0,0,0,0,1,0,2,0,0,0,1,0,0,0,3,0,0,0</data></layer></map>";

// the sprites of the check, in the order of their names
static const Reddo2dSprite s_sprites[] = {
    {.name = "a.box", .frames = 4u, .speed = REDDO2D_FIXED(1) / 4},
    {.name = "a.man.down", .frames = 4u, .speed = REDDO2D_FIXED(1) / 4},
    {.name = "a.man.left", .frames = 4u, .speed = REDDO2D_FIXED(1) / 4},
    {.name = "a.man.right", .frames = 4u, .speed = REDDO2D_FIXED(1) / 4},
    {.name = "a.man.up", .frames = 4u, .speed = REDDO2D_FIXED(1) / 4},
    {.name = "a.tall",
     .left = 0,
     .top = REDDO2D_FIXED(-12),
     .right = REDDO2D_FIXED(16),
     .bottom = REDDO2D_FIXED(16),
     .frames = 1u},
};

static double s_cell[1u << 16u];
static Reddo2dGame s_game;
static Reddo2dWorld s_world;
static Reddo2dMap s_map;
static const Reddo2dMap *s_maps[1] = {&s_map};
static unsigned int s_line;

// the front of each game of the check: a solid hero in the cell 0, 0 of the map
#define CHECK_HEAD "game g\natlas a a.atlas\nmap one a.tmx\nobject hero solid true sprite_index a.man.down\n"

// the length of a terminated text of the check, a few thousand bytes at most
static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 1u << 16u);
}

// the game `text` read into s_game, with the line of a refusal in s_line: the answer
static unsigned int read_of(const char *text)
{
    Reddo2dGameCounts counts;
    s_line = 0u;
    if ((EMBED_CALL(reddo2d_game.counted, Reddo2dGameCfg, .text = text, .length = length_of(text),
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_game.bytes, Reddo2dGameCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_game.laid, Reddo2dGameCfg, .counts = &counts, .cell = s_cell, .game = &s_game);
    return EMBED_CALL(reddo2d_game.read, Reddo2dGameCfg, .text = text, .length = length_of(text), .game = &s_game,
                      .owner = g_view_owner, .line_out = &s_line);
}

// the world of the game `text` begun on the map: 1, or 0 for a refusal
static int begun(const char *text)
{
    return (read_of(text) == REDDO2D_READ) &&
           (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_world, .game = &s_game, .sprites = s_sprites,
                       .sprites_count = (unsigned int)(EMBED_SIZEOF(s_sprites) / EMBED_SIZEOF(s_sprites[0])),
                       .maps = s_maps) == REDDO2D_READ);
}

static void stepped(unsigned int steps)
{
    for (unsigned int at = 0u; at < steps; at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
}

// whether the instance at the row `row` is at the pixels `x`, `y`
static int is_at(unsigned int row, int x, int y)
{
    return (s_world.x[row] == REDDO2D_FIXED(x)) && (s_world.y[row] == REDDO2D_FIXED(y));
}

// whether the first instance faces `facing` and has the sprite at `sprite` of the table of the check
static int faces(int facing, unsigned int sprite)
{
    return (s_world.walk[REDDO2D_WALK_FACING][0] == facing) && (s_world.sprite[0] == sprite);
}

static void refusals_checked(void)
{
    static const char *const lines[] = {"step.hero self.move(sideways)\n", "step.hero self.move(right_90)\n",
                                        "step.hero self.turn(forward)\n",  "step.hero self.turn(down_left)\n",
                                        "step.hero self.move(px 1)\n",     "step move(left)\n"};
    int all = 1;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(lines) / EMBED_SIZEOF(lines[0])); at += 1u)
    {
        static char text[1024];
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_put(&line, CHECK_HEAD);
        mmgr_line_put(&line, lines[at]);
        all = all && (mmgr_line_finish(&line) != 0u) && (read_of(text) == REDDO2D_UNKNOWN) && (s_line == 5u);
    }
    check_that(all, "a direction that is not there, one of the other verb, and a walk of no instance are refusals");
    check_that((read_of(CHECK_HEAD "step.hero self.move(toward nobody)\n") == REDDO2D_NAME_UNKNOWN) &&
                   (read_of(CHECK_HEAD "step.hero self.move(toward)\n") == REDDO2D_WORD_COUNT) &&
                   (read_of(CHECK_HEAD "step.hero self.move(left 2 3)\n") == REDDO2D_WORD_COUNT) &&
                   (read_of(CHECK_HEAD "step.hero self.move(left 0)\n") == REDDO2D_RANGE) &&
                   (read_of(CHECK_HEAD "step.hero self.jump(1)\n") == REDDO2D_WORD_COUNT) &&
                   (read_of(CHECK_HEAD "step.hero self.facing.set(back)\n") != REDDO2D_READ),
               "a walk needs its object and a count of cells above 0, and a jump needs two numbers");
}

static void moves_checked(void)
{
    check_that(begun(CHECK_HEAD "instance hero 0 0\ncreate.hero self.move(right 3)\n") && faces(-1, 1u),
               "a walk of 3 cells begins");
    stepped(1u);
    check_that(is_at(0u, 1, 0) && faces(REDDO2D_WAY_RIGHT, 3u), "a step is a part of a cell, and the sprite turns");
    stepped(15u);
    check_that(is_at(0u, 16, 0), "a cell takes 16 steps");
    const embed_i32 frame = s_world.image_index[0];
    stepped(1u);
    check_that(is_at(0u, 17, 0) && (s_world.image_index[0] == (frame + (REDDO2D_FIXED(1) / 4)) % REDDO2D_FIXED(4)),
               "the next cell begins with no stop, and the frames go on");
    stepped(40u);
    check_that(is_at(0u, 48, 0) && (s_world.image_index[0] == 0), "the walker stands, and it shows its first frame");
    check_that(begun(CHECK_HEAD
                     "instance hero 0 0\ncreate.hero self.move_speed.set(4)\ncreate.hero self.move(right 2)\n"
                     "step.hero self.moving.equal(false) self.image_alpha.set(0)\n"),
               "a walker with a speed begins");
    stepped(8u);
    check_that(is_at(0u, 32, 0) && (s_world.image_alpha[0] != 0), "a speed of 4 pixels takes 4 steps for a cell");
    stepped(1u);
    check_that(s_world.image_alpha[0] == 0, "`moving` is false where the order ends");
}

static void stops_checked(void)
{
    check_that(begun(CHECK_HEAD "instance hero 0 16\ncreate.hero self.move(right 2)\n"), "a walk into a wall begins");
    stepped(20u);
    check_that(is_at(0u, 0, 16) && faces(REDDO2D_WAY_RIGHT, 3u) && (s_world.walk[REDDO2D_WALK_LEFT][0] == 2),
               "a solid tile stops a walker, which faces it and waits");
    (void)begun(CHECK_HEAD "instance hero 0 16\ncreate.hero self.move(right 2 skip)\n");
    stepped(3u);
    check_that(is_at(0u, 0, 16) && (s_world.walk[REDDO2D_WALK_LEFT][0] == 0), "with skip a closed way ends its cells");
    (void)begun(CHECK_HEAD "instance hero 48 16\ncreate.hero self.move(right)\n");
    stepped(20u);
    check_that(is_at(0u, 48, 16), "a side that is closed stops a walker from inside");
    (void)begun(CHECK_HEAD "instance hero 64 16\ncreate.hero self.move(left)\n");
    stepped(20u);
    check_that(is_at(0u, 64, 16), "and from outside");
    (void)begun(CHECK_HEAD "instance hero 48 0\ncreate.hero self.move(down)\n");
    stepped(20u);
    check_that(is_at(0u, 48, 16), "and its other sides are open");
    (void)begun(CHECK_HEAD "instance hero 0 0\ncreate.hero self.move(up)\n");
    stepped(20u);
    check_that(is_at(0u, 0, 0) && faces(REDDO2D_WAY_UP, 4u), "the end of the map stops a walker");
    (void)begun(CHECK_HEAD "instance hero 0 16\ncreate.hero self.solid.set(false)\ncreate.hero self.move(right)\n");
    stepped(20u);
    check_that(is_at(0u, 16, 16), "a walker that is not solid goes through a wall");
    (void)begun("game g\nmap one a.tmx\nobject hero solid true\nobject rock solid true\ninstance hero 0 0\n"
                "instance rock 32 0\ncreate.hero self.move(right 2)\nalarm.0.rock self.destroy\n"
                "create.rock self.alarm.0.set(40)\n");
    stepped(30u);
    check_that(is_at(0u, 16, 0), "another solid instance stops a walker");
    stepped(30u);
    check_that(is_at(0u, 32, 0), "and the walker goes on where it went");
}

static void corners_checked(void)
{
    (void)begun(CHECK_HEAD "instance hero 0 0\ncreate.hero self.turn(up)\ncreate.hero self.move(down_right)\n");
    stepped(20u);
    check_that(is_at(0u, 0, 0) && faces(REDDO2D_WAY_DOWN, 1u), "a way across a corner into a wall is closed");
    (void)begun(CHECK_HEAD "instance hero 32 0\ncreate.hero self.turn(left)\ncreate.hero self.move(down_right)\n");
    stepped(16u);
    check_that(is_at(0u, 48, 16) && faces(REDDO2D_WAY_RIGHT, 3u),
               "a way across a corner goes along both axes at once, and a walker with its back to it turns round");
    (void)begun(CHECK_HEAD "instance hero 0 32\ncreate.hero self.move(up_right)\n");
    stepped(20u);
    check_that(is_at(0u, 0, 32), "a corner whose end is a wall is closed from below too");
}

static void turns_checked(void)
{
    check_that(begun(CHECK_HEAD "instance hero 0 0\ncreate.hero self.turn(right)\ncreate.hero self.turn(right_90)\n") &&
                   faces(REDDO2D_WAY_DOWN, 1u),
               "a quarter to the right from the right is down");
    (void)begun(CHECK_HEAD "instance hero 0 0\ncreate.hero self.turn(up)\ncreate.hero self.turn(left_90)\n");
    check_that(faces(REDDO2D_WAY_LEFT, 2u), "a quarter to the left from the top is left");
    (void)begun(CHECK_HEAD "instance hero 0 0\ncreate.hero self.turn(left)\ncreate.hero self.turn(backward)\n"
                           "create.hero self.direction_fix.set(true)\ncreate.hero self.turn(up)\n"
                           "create.hero self.move(down)\n");
    stepped(16u);
    check_that(is_at(0u, 0, 16) && faces(REDDO2D_WAY_RIGHT, 3u), "a fixed walker keeps its facing on its way");
    (void)begun(CHECK_HEAD "instance hero 32 0\ncreate.hero self.turn(left)\ncreate.hero self.move(backward 2)\n");
    stepped(32u);
    check_that(is_at(0u, 64, 0) && faces(REDDO2D_WAY_LEFT, 2u), "a walk backward keeps the facing too");
    (void)begun(CHECK_HEAD "instance hero 0 0\ncreate.hero self.facing.set(right)\ncreate.hero self.move(forward)\n"
                           "create.hero self.sprite_index.set(a.man.down)\n"
                           "step.hero self.facing.equal(right) self.image_alpha.set(0.5)\n");
    stepped(16u);
    check_that(is_at(0u, 16, 0) && faces(REDDO2D_WAY_RIGHT, 3u) && (s_world.image_alpha[0] == (REDDO2D_FIXED(1) / 2)),
               "a word sets and asks for a facing, and a new sprite of a walker takes its facing");
    (void)begun(CHECK_HEAD "instance hero 0 0\ncreate.hero self.sprite_index.set(a.box)\ncreate.hero self.turn(up)\n"
                           "create.hero self.step_animation.set(true)\n");
    stepped(4u);
    check_that(faces(REDDO2D_WAY_UP, 0u) && (s_world.image_index[0] == REDDO2D_FIXED(1)),
               "a sprite with no end of a facing stays, and a step animation goes on while the walker stands");
}

static void aims_checked(void)
{
    (void)begun("game g\nmap one a.tmx\nobject hero solid true\nobject foe solid true\ninstance hero 0 0\n"
                "instance foe 64 32\ncreate.hero self.move(toward foe 9 skip)\n");
    stepped(150u);
    check_that(is_at(0u, 64, 16) || is_at(0u, 48, 32), "a walker goes toward an instance until it stands beside it");
    (void)begun("game g\nmap one a.tmx\nobject hero solid true\nobject foe\ninstance hero 32 0\n"
                "instance foe 16 0\ncreate.hero self.move(away foe 9 skip)\ncreate.foe self.turn(toward hero)\n");
    stepped(150u);
    check_that((s_world.x[0] == REDDO2D_FIXED(64)) && (s_world.walk[REDDO2D_WALK_FACING][1] == REDDO2D_WAY_RIGHT),
               "a walker goes away from one, and an instance turns toward another");
    (void)begun("game g\nmap one a.tmx\nobject hero solid true\nobject foe\ninstance hero 32 0\n"
                "create.hero self.move(toward foe 5)\n");
    stepped(2u);
    check_that(s_world.walk[REDDO2D_WALK_LEFT][0] == 0, "an order toward an object with no instance ends");
    (void)begun(CHECK_HEAD "instance hero 48 48\ncreate.hero self.move(random 200 skip)\n");
    embed_u32 seen = 0u;
    int inside = 1;
    for (unsigned int at = 0u; at < 2000u; at += 1u)
    {
        stepped(1u);
        const int still = ((s_world.x[0] % REDDO2D_FIXED(16)) == 0) && ((s_world.y[0] % REDDO2D_FIXED(16)) == 0);
        // a place of the map is at 0 or above
        const unsigned int place = ((unsigned int)(s_world.y[0] >> 20) * 5u) + (unsigned int)(s_world.x[0] >> 20);
        inside = inside && (place < 20u);
        seen |= still ? (1u << place) : 0u;
    }
    // the cells 6 and 12 are solid
    check_that(inside && ((seen & ((1u << 6u) | (1u << 12u))) == 0u) && (seen != (1u << 18u)),
               "a walk of chance goes about the map, and into no solid cell");
}

static void masks_checked(void)
{
    (void)begun(CHECK_HEAD "instance hero 0 32\ncreate.hero self.sprite_index.set(a.tall)\n"
                           "create.hero self.mask_index.set(a.tall)\ncreate.hero self.move(right)\n");
    stepped(30u);
    check_that(is_at(0u, 16, 32),
               "a mask that is larger than a cell lies over a wall while its walker goes and stands");
    (void)begun(CHECK_HEAD "instance hero 0 16\ncreate.hero self.sprite_index.set(a.tall)\n"
                           "create.hero self.mask_index.set(a.tall)\ncreate.hero self.facing.set(right)\n"
                           "step.hero self.x.add(px 3)\n");
    stepped(30u);
    check_that(is_at(0u, 0, 16), "a wall still stops an instance that has a facing and moves with no walk");
}

static void jumps_checked(void)
{
    check_that(begun(CHECK_HEAD "instance hero 0 16\ncreate.hero self.jump(2 0)\n"), "a jump over a wall begins");
    stepped(8u);
    check_that((s_world.x[0] == REDDO2D_FIXED(16)) && (s_world.z[0] > 0) && faces(REDDO2D_WAY_RIGHT, 3u),
               "at the middle of its way the jumper is in the air");
    const embed_i32 top = s_world.z[0];
    stepped(8u);
    check_that(is_at(0u, 32, 16) && (s_world.z[0] == 0) && (top > 0), "it lands at the cell, on the ground");
    stepped(5u);
    check_that(is_at(0u, 32, 16), "and it stays there");
}

static void scenes_checked(void)
{
    check_that(begun(CHECK_HEAD "global at 0\ninstance hero 0 0\n"
                                "cutscene walk hero\n  self.move(right 2)\n  global.at.set(1)\n  self.move(down)\n"
                                "  global.at.set(2)\n  self.turn(left)\n  self.jump(0 -1)\n  global.at.set(3)\nend\n"
                                "create.hero cutscene.start(walk)\n"),
               "a cutscene with walks begins");
    stepped(32u);
    check_that(is_at(0u, 32, 0) && (reddo2d_number_fixed(s_world.global[0]) == 0), "a cutscene waits for the walk");
    stepped(16u);
    check_that(is_at(0u, 32, 16) && (reddo2d_number_fixed(s_world.global[0]) == 65536),
               "and the next walk begins with no stop");
    stepped(14u);
    check_that(is_at(0u, 32, 0) && (reddo2d_number_fixed(s_world.global[0]) == 131072), "a jump is a walk too");
    stepped(1u);
    check_that((reddo2d_number_fixed(s_world.global[0]) == 196608) && (s_world.cutscenes == 0u),
               "the cutscene goes on where it lands");
    check_that(begun(CHECK_HEAD "instance hero 0 0\nkey.Right.down hero.move(right)\n"), "a game with a key begins");
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "Right", .down = 1u);
    stepped(20u);
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "Right", .down = 0u);
    check_that(s_world.x[0] == REDDO2D_FIXED(20), "a key that is down goes from cell to cell with no stop");
    stepped(40u);
    check_that(is_at(0u, 32, 0), "and the walker ends at a cell after the key comes up");
}

// the front of each game where a hero meets a solid man or a mat on the ground, and counts the times
#define MEET_HEAD CHECK_HEAD "object man solid true\nobject mat\nglobal met 0\n"

// whether the hero met the others `count` times
static int is_met(int count)
{
    return reddo2d_number_fixed(s_world.global[0]) == ((embed_i64)count * 65536);
}

static void bumps_checked(void)
{
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance man 16 0\ncreate.hero self.move(right skip)\n"
                               "bump.hero.man global.met.add(1)\nbump.hero.man other.turn(toward hero)\n"
                               "bump.man.hero global.met.add(100)\n"),
               "a game with a bump begins");
    stepped(1u);
    check_that(is_met(1) && is_at(0u, 0, 0) && (s_world.walk[REDDO2D_WALK_FACING][1] == REDDO2D_WAY_LEFT),
               "a walker bumps into the instance that closes its way, and that one is `other`");
    stepped(20u);
    check_that(is_met(1), "a walk with `skip` bumps once");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance man 16 0\ncreate.hero self.move(right)\n"
                               "bump.hero.man global.met.add(1)\n"),
               "a game with a walker that waits begins");
    stepped(3u);
    check_that(is_met(3), "a walker that waits bumps in each step");
    check_that(begun(MEET_HEAD "instance hero 0 16\ninstance mat 16 16\ncreate.hero self.move(right skip)\n"
                               "bump.hero.mat global.met.add(1)\n"),
               "a game with a mat in a wall begins");
    stepped(20u);
    check_that(is_met(1), "a walker bumps into an instance in a wall, as a door is one");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance man 64 48\ncreate.hero self.move(up skip)\n"
                               "bump.hero.man global.met.add(1)\n"),
               "a game with a walker at the end of the map begins");
    stepped(20u);
    check_that(is_met(0), "the end of the map has no one to bump into");
}

static void arrivals_checked(void)
{
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance mat 32 0\ncreate.hero self.move(right 3)\n"
                               "arrive.hero.mat global.met.add(1)\narrive.mat.hero global.met.add(100)\n"),
               "a game with an arrival begins");
    stepped(31u);
    check_that(is_met(0), "a walker on its way has not arrived");
    stepped(1u);
    check_that(is_met(1) && is_at(0u, 32, 0), "it arrives in the step that ends the cell");
    stepped(40u);
    check_that(is_met(1) && is_at(0u, 48, 0), "and it arrives once");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance mat 0 0\narrive.hero.mat global.met.add(1)\n"
                               "create.hero self.turn(left)\n"),
               "a game with a walker that stands begins");
    stepped(20u);
    check_that(is_met(0), "a walker that stands does not arrive");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance mat 32 0\ncreate.hero self.jump(2 0)\n"
                               "arrive.hero.mat global.met.add(1)\n"),
               "a game with a jump to a mat begins");
    stepped(60u);
    check_that(is_met(1) && is_at(0u, 32, 0), "a jump arrives too");
}

static void interactions_checked(void)
{
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance man 16 0\nkey.A.pressed hero.interact\n"
                               "key.B.pressed hero.turn(right)\ninteract.hero.man global.met.add(1)\n"),
               "a game with an interaction begins");
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "A", .down = 1u);
    stepped(3u);
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "A", .down = 0u);
    check_that(is_met(0), "a walker does not use what is beside it");
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "B", .down = 1u);
    stepped(1u);
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "A", .down = 1u);
    stepped(3u);
    check_that(is_met(1), "it uses what is in front of it, once for each order");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance man 32 0\ncreate.hero self.move(right)\n"
                               "create.hero self.interact\ninteract.hero.man global.met.add(1)\n"),
               "a game with an interaction on the way begins");
    stepped(15u);
    check_that(is_met(0), "the order waits while the walker is between two cells");
    stepped(1u);
    check_that(is_met(1), "and it counts where the walker ends its cell");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance mat 0 0\ninstance man 0 16\ncreate.hero self.interact\n"
                               "interact.hero.man global.met.add(10)\ninteract.hero.mat global.met.add(1)\n"),
               "a game with a mat under the walker begins");
    stepped(2u);
    check_that(is_met(1), "the cell of the walker comes first, and then the order is done");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance mat 0 0\ninstance man 0 16\ncreate.hero self.interact\n"
                               "interact.hero.man global.met.add(10)\n"
                               "interact.hero.mat other.visible.equal(false) global.met.add(1)\n"),
               "a game with a mat whose condition does not hold begins");
    stepped(2u);
    check_that(is_met(10), "a cell where no condition holds lets the order go on to the next cell");
    check_that(begun(MEET_HEAD "instance hero 48 0\ninstance man 48 32\ncreate.hero self.interact\n"
                               "interact.hero.man global.met.add(1)\n"),
               "a game with a counter begins");
    stepped(2u);
    check_that(is_met(1), "an order goes over a counter");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance man 0 32\ncreate.hero self.interact\n"
                               "interact.hero.man global.met.add(1)\n"),
               "a game with no counter begins");
    stepped(2u);
    check_that(is_met(0), "and no farther than the next cell where there is none");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance man 0 16\ncreate.hero self.interact\n"
                               "interact.hero.man other.destroy\ninteract.hero.man global.met.add(1)\n"),
               "a game that takes the other away begins");
    stepped(3u);
    check_that(is_met(1) && (s_world.count == 1u), "a meeting can take the other out of the game");
    check_that(begun(MEET_HEAD "instance hero 0 0\ninstance man 0 16\ncreate.hero self.interact\n"
                               "interact.hero.man cutscene.start(talk other)\n"
                               "cutscene talk man\n  self.turn(toward hero)\n  global.met.add(1)\nend\n"),
               "a game whose meeting gives a cutscene to the other begins");
    stepped(3u);
    check_that(is_met(1) && (s_world.walk[REDDO2D_WALK_FACING][1] == REDDO2D_WAY_UP) &&
                   (s_world.walk[REDDO2D_WALK_FACING][0] == -1),
               "the other is the `self` of that cutscene");
    check_that((read_of(MEET_HEAD "step.hero cutscene.start(talk other)\ncutscene talk man\n  wait(1)\nend\n") ==
                REDDO2D_UNKNOWN) &&
                   (read_of(MEET_HEAD "bump.hero.man cutscene.start(talk)\ncutscene talk man\n  wait(1)\nend\n") ==
                    REDDO2D_NAME_UNKNOWN),
               "an event of one object has no other, and a cutscene of the other does not take the first one");
    check_that((read_of(MEET_HEAD "step.hero self.interact(man)\n") == REDDO2D_WORD_COUNT) &&
                   (read_of(MEET_HEAD "bump.hero global.met.add(1)\n") == REDDO2D_NAME_UNKNOWN) &&
                   (read_of(MEET_HEAD "arrive.hero.door global.met.add(1)\n") == REDDO2D_NAME_UNKNOWN),
               "an interaction has no argument, and a meeting needs its two objects");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    unsigned int line = 0u;
    check_that((EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = s_map_text, .length = length_of(s_map_text),
                           .map = &s_map, .owner = g_view_owner, .line_out = &line) == REDDO2D_READ) &&
                   (EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner,
                               .line_out = &line) == REDDO2D_READ),
               "the map of the check reads");
    refusals_checked();
    moves_checked();
    stops_checked();
    corners_checked();
    turns_checked();
    aims_checked();
    masks_checked();
    jumps_checked();
    scenes_checked();
    bumps_checked();
    arrivals_checked();
    interactions_checked();
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    return check_ended();
}
