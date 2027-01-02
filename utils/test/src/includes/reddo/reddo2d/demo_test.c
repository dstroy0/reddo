// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// demo_test.c: the check of the two fighters of the demo, examples/reddo2d/demo.game, played without a window. The
// check makes the play of the demo and begins its world. Then it gives the keys of each round of the check and steps
// the world. After each step it reads the pushboxes of the two fighters. Two pushboxes must not stay over each other
#include "../../../../../../includes/reddo/reddo2d/answer.h"
#include "../../../../../../includes/reddo/reddo2d/play.h"
#include "../../../../../../includes/reddo/reddo2d/world_internal.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// the path of the demo from the folder that the check runs in, build/reddo2d_test
#define DEMO_PATH "../../examples/reddo2d/demo.game"

// the width of the pushbox of a fighter in pixels, as the demo gives it
#define DEMO_PUSHBOX 24

// the overlap of two pushboxes in 16.16 that the check allows after a step, a little over the rest of the pushes
#define DEMO_OVER_ALLOWED REDDO2D_FIXED(1)

// the steps one after another at most that two pushboxes may stay over each other by more than DEMO_OVER_ALLOWED
#define DEMO_OVER_STEPS 4u

// the most steps of the intro, from its start to the fight
#define DEMO_INTRO_STEPS 1810u
// the width in 16.16 of the wall of solid tiles at each side of the stage of the demo, stage.tmx
#define DEMO_WALL REDDO2D_FIXED(16)
// the most in 16.16 that the root of hair lies past the points of the head that carries it
#define DEMO_HAIR_PAST REDDO2D_FIXED(6)
// the place of the variable state among the variables of a fighter, after its health
#define DEMO_HEALTH 0u
#define DEMO_STATE 1u
#define DEMO_MOVE 2u
// the move of a fighter that a heavy hit stops, before its speed goes into its variables
#define DEMO_STRUCK 9
// the most bytes of the name of an animation that the check reads
#define DEMO_MOVE_BYTES 32u
// the height in 16.16 of the ball of a foot over the floor, under which the foot is on the floor. The ball of a foot
// that stands is at 2 pixels
#define DEMO_BALL (REDDO2D_FIXED(5) / 2)
// more in 16.16 than a foot goes across in a step
#define DEMO_FAR REDDO2D_FIXED(1000)
// the way in 16.16 of a body in a step that the eye sees as a slide
#define DEMO_IDLE_WAY (REDDO2D_FIXED(1) / 2)
// the steps of a walk of the check
#define DEMO_WALK_STEPS 80u

// A key of a round: the step of the round that it goes down or up at, its name, and 1 where it goes down
typedef struct
{
    unsigned int step;
    const char *name;
    unsigned int down;
} DemoKey;

static Reddo2dPlay s_play;
static Reddo2dWorld s_world;
// the steps of the last round where a fighter, or a point of its ragdoll, was past a wall of the stage
static unsigned int s_past_walls;

// The keys of the replay of the demo window, the round that the harness plays (harness_reddo2d.py)
static const DemoKey s_replay[] = {
    {10u, "D", 1u},     {60u, "D", 0u},     {70u, "F", 1u},  {71u, "F", 0u},  {90u, "U", 1u},  {100u, "H", 1u},
    {101u, "H", 0u},    {130u, "U", 0u},    {140u, "G", 1u}, {141u, "G", 0u}, {180u, "R", 1u}, {181u, "R", 0u},
    {230u, "W", 1u},    {238u, "H", 1u},    {239u, "H", 0u}, {246u, "W", 0u}, {300u, "T", 1u}, {301u, "T", 0u},
    {330u, "Left", 1u}, {360u, "Left", 0u}, {362u, "K", 1u}, {363u, "K", 0u}, {420u, "S", 1u}, {425u, "G", 1u},
    {426u, "G", 0u},    {460u, "S", 0u},    {520u, "E", 1u}, {521u, "E", 0u}, {600u, "J", 1u}, {601u, "J", 0u},
};

// The two fighters walk into each other and hold their walk
static const DemoKey s_walks[] = {{10u, "D", 1u}, {10u, "Left", 1u}, {300u, "D", 0u}, {300u, "Left", 0u}};

// The two fighters walk into each other. Then player 2 jumps toward player 1 again and again, and lands over it
static const DemoKey s_jumps[] = {
    {10u, "D", 1u},   {10u, "Left", 1u}, {90u, "Up", 1u},  {91u, "Up", 0u},  {150u, "Up", 1u}, {151u, "Up", 0u},
    {210u, "Up", 1u}, {211u, "Up", 0u},  {270u, "Up", 1u}, {271u, "Up", 0u}, {330u, "D", 0u},  {330u, "Left", 0u},
};

// The two fighters walk into each other. Then each dashes and dodges into the other
static const DemoKey s_dashes[] = {
    {10u, "D", 1u},  {10u, "Left", 1u}, {80u, "R", 1u},  {81u, "R", 0u},  {140u, "I", 1u}, {141u, "I", 0u},
    {200u, "E", 1u}, {201u, "E", 0u},   {260u, "P", 1u}, {261u, "P", 0u}, {320u, "D", 0u}, {320u, "Left", 0u},
};

// The two fighters hold their walk into each other, and each throws each attack at the other in turn
static const DemoKey s_exchanges[] = {
    {10u, "D", 1u},  {10u, "Left", 1u},  {60u, "F", 1u},   {61u, "F", 0u},   {75u, "J", 1u},  {76u, "J", 0u},
    {100u, "G", 1u}, {101u, "G", 0u},    {130u, "K", 1u},  {131u, "K", 0u},  {170u, "H", 1u}, {171u, "H", 0u},
    {200u, "L", 1u}, {201u, "L", 0u},    {240u, "R", 1u},  {241u, "R", 0u},  {290u, "I", 1u}, {291u, "I", 0u},
    {340u, "T", 1u}, {341u, "T", 0u},    {390u, "O", 1u},  {391u, "O", 0u},  {440u, "W", 1u}, {441u, "W", 0u},
    {450u, "H", 1u}, {451u, "H", 0u},    {500u, "Up", 1u}, {501u, "Up", 0u}, {510u, "L", 1u}, {511u, "L", 0u},
    {600u, "D", 0u}, {600u, "Left", 0u},
};

// Player 1 walks player 2 back to the right wall and hits it there with each attack, again and again
static const DemoKey s_corner_right[] = {
    {10u, "D", 1u},  {40u, "F", 1u},  {41u, "F", 0u},  {80u, "G", 1u},  {81u, "G", 0u},  {130u, "H", 1u},
    {131u, "H", 0u}, {180u, "R", 1u}, {181u, "R", 0u}, {240u, "T", 1u}, {241u, "T", 0u}, {300u, "G", 1u},
    {301u, "G", 0u}, {350u, "R", 1u}, {351u, "R", 0u}, {410u, "T", 1u}, {411u, "T", 0u}, {470u, "H", 1u},
    {471u, "H", 0u}, {520u, "R", 1u}, {521u, "R", 0u}, {580u, "T", 1u}, {581u, "T", 0u}, {640u, "G", 1u},
    {641u, "G", 0u}, {700u, "R", 1u}, {701u, "R", 0u}, {760u, "T", 1u}, {761u, "T", 0u}, {900u, "D", 0u},
};

// Player 2 walks player 1 back to the left wall and hits it there with each attack, again and again
static const DemoKey s_corner_left[] = {
    {10u, "Left", 1u}, {40u, "J", 1u},  {41u, "J", 0u},  {80u, "K", 1u},  {81u, "K", 0u},  {130u, "L", 1u},
    {131u, "L", 0u},   {180u, "I", 1u}, {181u, "I", 0u}, {240u, "O", 1u}, {241u, "O", 0u}, {300u, "K", 1u},
    {301u, "K", 0u},   {350u, "I", 1u}, {351u, "I", 0u}, {410u, "O", 1u}, {411u, "O", 0u}, {470u, "L", 1u},
    {471u, "L", 0u},   {520u, "I", 1u}, {521u, "I", 0u}, {580u, "O", 1u}, {581u, "O", 0u}, {640u, "K", 1u},
    {641u, "K", 0u},   {700u, "I", 1u}, {701u, "I", 0u}, {760u, "O", 1u}, {761u, "O", 0u}, {900u, "Left", 0u},
};

// the first row of the world whose object is `object`, REDDO2D_NONE where none
static unsigned int row_of(const char *object)
{
    const unsigned int index =
        REDDO2D_GAME_INDEX(EMBED_CALL(reddo2d_game.found, Reddo2dGameCfg, .game_read = &s_play.game, .name = object));
    for (unsigned int row = 0u; row < s_world.count; row += 1u)
    {
        if (((s_world.kin[s_world.object[row]][index / 32u] >> (index % 32u)) & 1u) != 0u)
        {
            return row;
        }
    }
    return REDDO2D_NONE;
}

// the world of the demo begun again at its intro, in the house: the answer
static unsigned int house_begun(void)
{
    // the ragdolls last as long as the check, across each begin: the persistent tier
    static void *ragdolls = EMBED_NULL;
    ragdolls =
        (ragdolls != EMBED_NULL)
            ? ragdolls
            : g_platform_guard->persistent_buf_alloc(
                  (embed_word)EMBED_CALL(reddo2d_world.ragdoll_bytes, Reddo2dWorldCfg, .game = &s_play.game,
                                         .sprites = s_play.scene.sprites, .sprites_count = s_play.scene.sprites_count),
                  g_view_owner);
    return EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_world, .game = &s_play.game,
                      .sprites = s_play.scene.sprites, .sprites_count = s_play.scene.sprites_count,
                      .ragdoll_cell = ragdolls, .maps = (s_play.game.count.maps != 0u) ? s_play.map_list : EMBED_NULL);
}

// the world of the demo begun again at the fight, with the things of its yard: the answer. Enter skips the intro
static unsigned int yard_begun(void)
{
    const unsigned int begun = house_begun();
    for (unsigned int down = 2u; (begun == REDDO2D_READ) && (down > 0u); down -= 1u)
    {
        EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "Enter", .down = down - 1u);
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    return begun;
}

// Each instance of the object `name` and of its children gone from the world. The rows after them move up
static void cleared(const char *name)
{
    const unsigned int index =
        REDDO2D_GAME_INDEX(EMBED_CALL(reddo2d_game.found, Reddo2dGameCfg, .game_read = &s_play.game, .name = name));
    for (unsigned int row = 0u; row < s_world.count; row += 1u)
    {
        if (((s_world.kin[s_world.object[row]][index / 32u] >> (index % 32u)) & 1u) != 0u)
        {
            world_gone(&s_world, row);
        }
    }
    world_compacted(&s_world);
}

// The world of the demo begun again on an open floor, for a check of the fighters alone: the answer
static unsigned int world_begun(void)
{
    const unsigned int begun = yard_begun();
    if (begun == REDDO2D_READ)
    {
        cleared("thing");
        cleared("wall");
        // the names of the fighters go away in the round, and the rows after them then move up
        cleared("card");
    }
    return begun;
}

// The overlap in 16.16 of the pushboxes of the rows `one` and `other` across, where their masks overlap down, else 0
static embed_i32 over_of(unsigned int one, unsigned int other)
{
    PhysicsBox first;
    PhysicsBox second;
    EMBED_CALL(reddo2d_world.boxed, Reddo2dWorldCfg, .world_read = &s_world, .x = s_world.x[one], .y = s_world.y[one],
               .row = one, .box_out = &first);
    EMBED_CALL(reddo2d_world.boxed, Reddo2dWorldCfg, .world_read = &s_world, .x = s_world.x[other],
               .y = s_world.y[other], .row = other, .box_out = &second);
    const embed_i32 apart = s_world.x[one] - s_world.x[other];
    const embed_i32 across = REDDO2D_FIXED(DEMO_PUSHBOX) - ((apart < 0) ? -apart : apart);
    const int down = (first.top < second.bottom) && (second.top < first.bottom);
    return (down && (across > 0)) ? across : 0;
}

// The line of the step `step` written: the place, the speed and the flags of each fighter, and their overlap
static void step_said(unsigned int step, unsigned int one, unsigned int other, embed_i32 over)
{
    char text[512];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "    step ");
    mmgr_line_decimal(&line, step, 1u);
    const unsigned int rows[2] = {one, other};
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        const unsigned int row = rows[at];
        mmgr_line_put(&line, (at == 0u) ? " p1 x " : " p2 x ");
        mmgr_line_decimal_signed(&line, s_world.x[row] / 256);
        mmgr_line_put(&line, " y ");
        mmgr_line_decimal_signed(&line, s_world.y[row] / 256);
        mmgr_line_put(&line, " hs ");
        mmgr_line_decimal_signed(&line, s_world.hspeed[row] / 256);
        mmgr_line_put(&line, " vs ");
        mmgr_line_decimal_signed(&line, s_world.vspeed[row] / 256);
        mmgr_line_put(&line, " f ");
        mmgr_line_decimal(&line, s_world.flags[row], 1u);
        mmgr_line_put(&line, " s ");
        mmgr_line_decimal(&line, s_world.sprite[row], 1u);
    }
    mmgr_line_put(&line, " over ");
    mmgr_line_decimal_signed(&line, over / 256);
    mmgr_line_ch(&line, '\n');
    EMBED_CALL(query_errors_internal.terminal_write, QueryErrorsCtx, .errors = 0, .text = line.out,
               .length = mmgr_line_ok(&line) ? line.at : 0ULL);
}

// The place in 16.16 across of the row `row` or of a point of its ragdoll that is past a wall of the stage, else 0. A
// pinned point is a place on the picture of the head, which goes past the head by DEMO_HAIR_PAST at most. The walls
// stop the points of the head, and thus a pinned point can go into a wall by that much
static embed_i32 past_wall_of(unsigned int row)
{
    const embed_i32 high = s_world.room_width - DEMO_WALL;
    embed_i32 past = ((s_world.x[row] < DEMO_WALL) || (s_world.x[row] > high)) ? s_world.x[row] : 0;
    const unsigned int at = s_world.ragdoll[row];
    const unsigned int points =
        ((at != REDDO2D_NONE) && (s_world.ragdoll_live[at] != EMBED_NULL)) ? s_world.ragdolls[at].count : 0u;
    for (unsigned int point = 0u; (past == 0) && (point < points); point += 1u)
    {
        const embed_i32 x = s_world.ragdolls[at].x[point];
        const embed_i32 spare = ((s_world.ragdolls[at].marks[point] & PHYSICS_MARK_PINNED) != 0u) ? DEMO_HAIR_PAST : 0;
        past = ((x < (DEMO_WALL - spare)) || (x > (high + spare))) ? x : 0;
    }
    return past;
}

// The line of the step `step` where the place `x` in 16.16 of the row `row` or of its ragdoll is past a wall
static void past_said(unsigned int step, unsigned int row, embed_i32 x)
{
    char text[256];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "    step ");
    mmgr_line_decimal(&line, step, 1u);
    mmgr_line_put(&line, " row ");
    mmgr_line_decimal(&line, row, 1u);
    mmgr_line_put(&line, " x ");
    mmgr_line_decimal_signed(&line, s_world.x[row] / 256);
    mmgr_line_put(&line, " past the wall at ");
    mmgr_line_decimal_signed(&line, x / 256);
    mmgr_line_put(&line, " strength ");
    mmgr_line_decimal_signed(&line, s_world.strength[row]);
    mmgr_line_ch(&line, '\n');
    EMBED_CALL(query_errors_internal.terminal_write, QueryErrorsCtx, .errors = 0, .text = line.out,
               .length = mmgr_line_ok(&line) ? line.at : 0ULL);
}

// The round of `keys`, `count` of them, played for `steps` steps from the start of the demo. The answer is the most
// steps one after another that the two pushboxes stayed over each other by more than DEMO_OVER_ALLOWED. The steps
// where a fighter goes past a wall go into s_past_walls
static unsigned int round_played(const DemoKey *keys, unsigned int count, unsigned int steps)
{
    if (world_begun() != REDDO2D_READ)
    {
        return steps;
    }
    unsigned int next = 0u;
    unsigned int run = 0u;
    unsigned int most = 0u;
    for (unsigned int step = 0u; step < steps; step += 1u)
    {
        while ((next < count) && (keys[next].step == step))
        {
            EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = keys[next].name,
                       .down = keys[next].down);
            next += 1u;
        }
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
        // a new round brings the things of the yard back, and a thing that goes moves the rows after it
        const unsigned int one = row_of("fighter.p1");
        const unsigned int other = row_of("fighter.p2");
        const embed_i32 over = over_of(one, other);
        run = (over > DEMO_OVER_ALLOWED) ? (run + 1u) : 0u;
        most = (run > most) ? run : most;
        if (over > DEMO_OVER_ALLOWED)
        {
            step_said(step, one, other, over);
        }
        const unsigned int rows[2] = {one, other};
        for (unsigned int at = 0u; at < 2u; at += 1u)
        {
            const embed_i32 past = past_wall_of(rows[at]);
            s_past_walls += (past != 0) ? 1u : 0u;
            if ((past != 0) && (s_past_walls <= 8u))
            {
                past_said(step, rows[at], past);
            }
        }
    }
    return most;
}

// The play of the demo made. A refusal is a failed check that names the file, the line and the reason
static unsigned int demo_made(void)
{
    const unsigned int made = EMBED_CALL(reddo2d_play.made, Reddo2dPlayCfg, .play = &s_play, .path = DEMO_PATH,
                                         .owner = g_view_owner, .scale = 1u);
    char text[REDDO2D_MAP_PATH_BYTES + 256u];
    VerbaLinea said = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&said, "the play of the demo reads");
    if (made != REDDO2D_READ)
    {
        mmgr_line_put(&said, ", not ");
        mmgr_line_put(&said, s_play.path);
        mmgr_line_ch(&said, ':');
        mmgr_line_decimal(&said, s_play.line, 1u);
        mmgr_line_put(&said, ": ");
        mmgr_line_put(&said, EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = made, .game = 1u));
    }
    (void)mmgr_line_finish(&said);
    check_that(made == REDDO2D_READ, text);
    return made;
}

static void rounds_checked(void)
{
    if (demo_made() != REDDO2D_READ)
    {
        return;
    }
    check_that(world_begun() == REDDO2D_READ, "the world of the demo begins");
    check_that(round_played(s_replay, EMBED_SIZEOF(s_replay) / EMBED_SIZEOF(s_replay[0]), 640u) <= DEMO_OVER_STEPS,
               "in the replay of the demo window, the pushboxes of the fighters do not stay over each other");
    check_that(round_played(s_walks, EMBED_SIZEOF(s_walks) / EMBED_SIZEOF(s_walks[0]), 360u) <= DEMO_OVER_STEPS,
               "two fighters that walk into each other do not stay over each other");
    check_that(round_played(s_jumps, EMBED_SIZEOF(s_jumps) / EMBED_SIZEOF(s_jumps[0]), 400u) <= DEMO_OVER_STEPS,
               "a fighter that jumps onto the other does not stay over it");
    check_that(round_played(s_dashes, EMBED_SIZEOF(s_dashes) / EMBED_SIZEOF(s_dashes[0]), 400u) <= DEMO_OVER_STEPS,
               "a fighter that dashes or dodges into the other does not stay over it");
    check_that(round_played(s_exchanges, EMBED_SIZEOF(s_exchanges) / EMBED_SIZEOF(s_exchanges[0]), 700u) <=
                   DEMO_OVER_STEPS,
               "two fighters that trade each attack at close range do not stay over each other");
    s_past_walls = 0u;
    (void)round_played(s_corner_right, EMBED_SIZEOF(s_corner_right) / EMBED_SIZEOF(s_corner_right[0]), 1000u);
    check_that(s_past_walls == 0u, "a fighter hit again and again at the right wall stays inside the walls");
    s_past_walls = 0u;
    (void)round_played(s_corner_left, EMBED_SIZEOF(s_corner_left) / EMBED_SIZEOF(s_corner_left[0]), 1000u);
    check_that(s_past_walls == 0u, "a fighter hit again and again at the left wall stays inside the walls");
}

// the mean speed across in 16.16 of the points of the ragdoll of the row `row`, by the masses of its bones
static embed_i32 body_speed(unsigned int row)
{
    const PhysicsRagdoll *const ragdoll = &s_world.ragdolls[s_world.ragdoll[row]];
    embed_i64 moved = 0;
    embed_i64 mass = 0;
    for (unsigned int at = 1u; at < ragdoll->count; at += 1u)
    {
        const unsigned int parent = ragdoll->parent[at];
        const embed_i64 speeds = ((embed_i64)ragdoll->x[at] - ragdoll->x_previous[at]) +
                                 ((embed_i64)ragdoll->x[parent] - ragdoll->x_previous[parent]);
        moved += (speeds / 2) * ragdoll->mass[at];
        mass += ragdoll->mass[at];
    }
    return (embed_i32)(moved / mass);
}

// Player 1 walks, and goes limp in its walk with its feet off the floor. Its body then goes on at the speed of its walk
static void limp_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int one = row_of("fighter.p1");
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "D", .down = 1u);
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    const embed_i32 walk = s_world.x[one] - s_world.xprevious[one];
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "D", .down = 0u);
    s_world.strength[one] = 0;
    s_world.hspeed[one] = walk;
    s_world.gravity_y[one] = 0;
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    check_that((walk > (REDDO2D_FIXED(1) / 2)) && (body_speed(one) < ((walk * 5) / 4)) &&
                   (body_speed(one) > ((walk * 3) / 4)),
               "a fighter that goes limp in its walk goes on at the speed of its walk");
}

// Player 2 goes limp where it stands and falls. Its head lies above the top of the floor by its radius, and its angle
// is the lean of its body. The rise then ends in the stance, with no spin
static void lying_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int two = row_of("fighter.p2");
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    const embed_i32 stood = s_world.y[two];
    s_world.variable[DEMO_STATE][two] = REDDO2D_FIXED(4);
    s_world.strength[two] = 0;
    s_world.hspeed[two] = REDDO2D_FIXED(2);
    s_world.alarm[2][two] = 120;
    for (unsigned int step = 0u; step < 110u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    const PhysicsRagdoll *const ragdoll = &s_world.ragdolls[s_world.ragdoll[two]];
    unsigned int round = 0u;
    for (unsigned int at = 1u; at < ragdoll->count; at += 1u)
    {
        round = (ragdoll->radius[at] > ragdoll->radius[round]) ? at : round;
    }
    check_that((ragdoll->radius[round] > REDDO2D_FIXED(5)) &&
                   (ragdoll->y[round] <= ((stood - ragdoll->radius[round]) + (REDDO2D_FIXED(1) / 4))),
               "the head of a fighter that lies on the floor is over the floor by its radius");
    const embed_i32 angle = s_world.phy_rotation[two];
    check_that((angle > REDDO2D_FIXED(1)) || (angle < -REDDO2D_FIXED(1)),
               "a fighter that lies has the angle of its body");
    for (unsigned int step = 0u; step < 80u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that((s_world.strength[two] > (REDDO2D_FIXED(1) / 2)) && (s_world.variable[DEMO_STATE][two] == 0) &&
                   (ragdoll->y[round] < (stood - REDDO2D_FIXED(38))),
               "a fighter that lies gets up into its stance");
}

// A heavy hit stops player 2 where it stands for 10 steps. The body then flies at the speed of the hit, limp and with a
// spin back
static void stopped_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int two = row_of("fighter.p2");
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    const embed_i32 stood = s_world.x[two];
    s_world.variable[DEMO_STATE][two] = REDDO2D_FIXED(4);
    s_world.variable[DEMO_MOVE][two] = REDDO2D_FIXED(DEMO_STRUCK);
    s_world.hspeed[two] = REDDO2D_FIXED(8);
    s_world.vspeed[two] = -REDDO2D_FIXED(2);
    s_world.alarm[3][two] = 10;
    embed_i32 most = 0;
    for (unsigned int step = 0u; step < 9u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
        const embed_i32 apart = s_world.x[two] - stood;
        const embed_i32 size = (apart < 0) ? -apart : apart;
        most = (size > most) ? size : most;
    }
    check_that((most <= REDDO2D_FIXED(3)) && (s_world.strength[two] == REDDO2D_FIXED(1)),
               "a heavy hit holds the fighter in its pose at the contact");
    for (unsigned int step = 0u; step < 4u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that((s_world.strength[two] == 0) && (body_speed(two) > REDDO2D_FIXED(5)),
               "the fighter then flies limp at the speed of the hit");
    const embed_i32 lean = s_world.phy_rotation[two];
    for (unsigned int step = 0u; step < 6u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that((s_world.phy_rotation[two] - lean) > (REDDO2D_FIXED(1) / 5), "the body turns back as it flies");
}

// Player 1 strikes player 2 with a cross. The head goes down toward the hip while the hit stops both, and player 1
// keeps its pose for 4 steps after the body flies
static void bent_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int one = row_of("fighter.p1");
    const unsigned int two = row_of("fighter.p2");
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    s_world.x[one] = s_world.x[two] - REDDO2D_FIXED(37);
    s_world.variable[DEMO_MOVE][one] = REDDO2D_FIXED(2);
    for (unsigned int step = 0u; (step < 40u) && (s_world.variable[DEMO_STATE][two] != REDDO2D_FIXED(4)); step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that(s_world.variable[DEMO_STATE][two] == REDDO2D_FIXED(4), "the cross of player 1 strikes player 2");
    const PhysicsRagdoll *const ragdoll = &s_world.ragdolls[s_world.ragdoll[two]];
    unsigned int round = 0u;
    for (unsigned int at = 1u; at < ragdoll->count; at += 1u)
    {
        round = (ragdoll->radius[at] > ragdoll->radius[round]) ? at : round;
    }
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    const embed_i32 before = ragdoll->y[round] - ragdoll->y[0];
    unsigned int stopped = 0u;
    embed_i32 after = before;
    for (; (stopped < 30u) && (s_world.strength[two] != 0); stopped += 1u)
    {
        after = ragdoll->y[round] - ragdoll->y[0];
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that((stopped < 30u) && ((after - before) > REDDO2D_FIXED(4)),
               "the head of a struck fighter bends back while the hit stops it");
    unsigned int kept = 0u;
    for (; (kept < 30u) && (s_world.image_speed[one] == 0); kept += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that((kept >= 3u) && (kept <= 5u), "the fighter that struck keeps its pose as the body leaves it");
}

// The move `move` of player 1 strikes player 2 away from the walls. The answer is the way that player 1 goes back from
// the blow, above 0. The speeds of the two as the blow lets them go go into `back` and `forth`
static embed_i32 recoil_of(embed_i32 move, embed_i32 *back, embed_i32 *forth)
{
    *back = 0;
    *forth = 0;
    if (world_begun() != REDDO2D_READ)
    {
        return 0;
    }
    const unsigned int one = row_of("fighter.p1");
    const unsigned int two = row_of("fighter.p2");
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    s_world.x[one] = s_world.x[two] - REDDO2D_FIXED(37);
    s_world.variable[DEMO_MOVE][one] = REDDO2D_FIXED(move);
    embed_i32 from = s_world.x[one];
    embed_i32 most = 0;
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        const embed_i32 before = s_world.x[one];
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
        *forth = (s_world.hspeed[two] > *forth) ? s_world.hspeed[two] : *forth;
        from = (*back == 0) ? before : from;
        *back = (s_world.hspeed[one] < *back) ? s_world.hspeed[one] : *back;
        const embed_i32 went = (*back != 0) ? (from - s_world.x[one]) : 0;
        most = (went > most) ? went : most;
    }
    return most;
}

// The instances of the object `name` in the world. The scale across of the last goes into `scale`
static unsigned int instances_of(const char *name, embed_i32 *scale)
{
    unsigned int count = 0u;
    for (unsigned int row = 0u; row < s_world.count; row += 1u)
    {
        const char *const own = s_play.game.objects[s_world.object[row]].name;
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own, .other = name, .cap = REDDO2D_CHAIN_BYTES))
        {
            count += 1u;
            *scale = s_world.image_xscale[row];
        }
    }
    return count;
}

// A cross gives one word of a comic, which reads from the left though the fighter that it strikes faces left. The two
// fighters share their sprites, and player 2 draws them from the atlas of its skin
static void comic_checked(void)
{
    embed_i32 back = 0;
    embed_i32 forth = 0;
    (void)recoil_of(2, &back, &forth);
    embed_i32 scale = 0;
    embed_i32 other = 0;
    // a word stays for 37 steps at most
    check_that((instances_of("word.pow", &scale) <= 1u) && (instances_of("word.bap", &other) == 0u),
               "a cross gives no word but its own, once at most");
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int one = row_of("fighter.p1");
    const unsigned int two = row_of("fighter.p2");
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    s_world.x[one] = s_world.x[two] - REDDO2D_FIXED(37);
    s_world.variable[DEMO_MOVE][one] = REDDO2D_FIXED(2);
    for (unsigned int step = 0u; (step < 40u) && (instances_of("word.pow", &scale) == 0u); step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that((instances_of("word.pow", &scale) == 1u) && (scale == REDDO2D_FIXED(1)) &&
                   (s_world.image_xscale[two] < 0),
               "a cross gives the word POW once, and it reads from the left");
    const Reddo2dScene *const scene = &s_play.scene;
    const unsigned int first = s_world.object[one];
    const unsigned int second = s_world.object[two];
    check_that((scene->skin_count[first] == 0u) && (scene->skin_count[second] != 0u) &&
                   (scene->skin_from[second] != scene->skin_to[second]) &&
                   (scene->live[scene->skin_from[second]]->frames == scene->live[scene->skin_to[second]]->frames),
               "player 2 draws the sprites of player 1 in a skin of its own");
}

// Player 1 holds the charge for 110 steps, and then lets go
static const DemoKey s_ray[] = {{10u, "V", 1u}, {120u, "V", 0u}};

// Player 1 lets the charge go before it is whole
static const DemoKey s_early[] = {{10u, "V", 1u}, {60u, "V", 0u}};

// Player 2 walks in and strikes player 1, who holds the charge
static const DemoKey s_broken[] = {{10u, "Left", 1u}, {74u, "Left", 0u}, {75u, "V", 1u},
                                   {94u, "K", 1u},    {95u, "K", 0u},    {240u, "V", 0u}};

// A whole charge gives a ray at the release. The ray cuts the floor and harms no one, and then the cut blows up under
// the other fighter. A release before the charge is whole gives no ray, and a blow ends the charge
static void charged_checked(void)
{
    embed_i32 scale = 0;
    const unsigned int keys = (unsigned int)(EMBED_SIZEOF(s_ray) / EMBED_SIZEOF(s_ray[0]));
    (void)round_played(s_ray, keys, 90u);
    const unsigned int one = row_of("fighter.p1");
    const unsigned int two = row_of("fighter.p2");
    const embed_i32 health = s_world.variable[DEMO_HEALTH][two];
    check_that((instances_of("aura.p1", &scale) != 0u) && (instances_of("aura.p2", &scale) == 0u),
               "a fighter that charges has an aura, and the other has none");
    (void)round_played(s_ray, keys, 160u);
    check_that((instances_of("slice.p1", &scale) == 1u) && (instances_of("aura.p1", &scale) == 0u) &&
                   (s_world.variable[DEMO_HEALTH][two] == health),
               "the release of a whole charge gives a ray in place of the aura, and the ray alone harms no one");
    (void)round_played(s_ray, keys, 230u);
    check_that((s_world.variable[DEMO_HEALTH][two] < health) && (s_world.variable[DEMO_HEALTH][one] == health),
               "the cut of the ray blows up under the other fighter alone");
    (void)round_played(s_early, keys, 160u);
    check_that((s_world.variable[DEMO_STATE][one] == 0) && (instances_of("slice.p1", &scale) == 0u) &&
                   (instances_of("aura.p1", &scale) == 0u) && (s_world.variable[DEMO_HEALTH][two] == health),
               "a release before the charge is whole gives no ray, and the fighter stands again");
    (void)round_played(s_broken, (unsigned int)(EMBED_SIZEOF(s_broken) / EMBED_SIZEOF(s_broken[0])), 260u);
    check_that((s_world.variable[DEMO_HEALTH][one] < health) && (instances_of("slice.p1", &scale) == 0u) &&
                   (instances_of("aura.p1", &scale) == 0u),
               "a blow ends the charge, and its release then gives no ray");
}

// A blow pushes the fighter that gives it back as hard as it pushes the other forth. The feet then stop the slide
static void recoiled_checked(void)
{
    embed_i32 back = 0;
    embed_i32 forth = 0;
    const embed_i32 heavy = recoil_of(2, &back, &forth);
    // the feet take 3 tenths of the speed in the same step
    const embed_i32 apart = back + (embed_i32)(((embed_i64)forth * 7) / 10);
    check_that((forth > REDDO2D_FIXED(5)) && (apart < (REDDO2D_FIXED(1) / 16)) && (apart > -(REDDO2D_FIXED(1) / 16)),
               "a cross pushes the two fighters apart with one impulse");
    check_that((heavy > REDDO2D_FIXED(12)) && (heavy < REDDO2D_FIXED(40)),
               "the fighter that gives a cross slides back and stops");
    const embed_i32 light = recoil_of(1, &back, &forth);
    check_that((light > 0) && (light < REDDO2D_FIXED(7)), "the fighter that gives a jab goes back a little");
}

// Player 2 flies limp at the wall. It stays on the wall for a few steps, takes a pose there, and then drops limp
static void slammed_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int two = row_of("fighter.p2");
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    s_world.x[two] = REDDO2D_FIXED(240);
    s_world.variable[DEMO_STATE][two] = REDDO2D_FIXED(4);
    s_world.variable[DEMO_MOVE][two] = REDDO2D_FIXED(DEMO_STRUCK);
    s_world.hspeed[two] = REDDO2D_FIXED(8);
    s_world.vspeed[two] = -REDDO2D_FIXED(4);
    s_world.alarm[2][two] = 120;
    s_world.alarm[3][two] = 3;
    unsigned int flown = 0u;
    for (; (flown < 60u) && ((s_world.x[two] < REDDO2D_FIXED(270)) || (s_world.strength[two] == 0)); flown += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that(flown < 60u, "a body that flies into a wall takes a pose on it");
    const embed_i32 high = s_world.y[two];
    embed_i32 least = high;
    embed_i32 most = high;
    unsigned int stayed = 0u;
    for (; (stayed < 60u) && (s_world.strength[two] != 0); stayed += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
        least = (s_world.y[two] < least) ? s_world.y[two] : least;
        most = (s_world.y[two] > most) ? s_world.y[two] : most;
    }
    check_that((stayed >= 5u) && (stayed <= 9u) && ((most - least) < REDDO2D_FIXED(8)),
               "the body stays on the wall for a few steps");
    for (unsigned int step = 0u; step < 40u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that((s_world.strength[two] == 0) && (s_world.y[two] > (high + REDDO2D_FIXED(5))),
               "the body then drops from the wall, limp");
}

// Player 2 stands on the floor, and a hit takes it at 40 pixels for each step to the left with a spin of a quarter
// radian. It goes limp at that step. Its body keeps the speed in the steps after it, and it turns: its head and its
// feet go at speeds that are far apart
static void struck_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int two = row_of("fighter.p2");
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    const int stood = (s_world.flags[two] & REDDO2D_LANDED) != 0u;
    s_world.strength[two] = 0;
    s_world.hspeed[two] = -REDDO2D_FIXED(40);
    s_world.vspeed[two] = -REDDO2D_FIXED(4);
    s_world.phy_angular_velocity[two] = REDDO2D_FIXED(1) / 4;
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    check_that(stood && (body_speed(two) < -REDDO2D_FIXED(30)),
               "a fighter that a hit throws at 40 pixels for each step keeps its speed");
    const PhysicsRagdoll *const ragdoll = &s_world.ragdolls[s_world.ragdoll[two]];
    embed_i32 low = REDDO2D_FIXED(1000);
    embed_i32 high = -REDDO2D_FIXED(1000);
    for (unsigned int at = 0u; at < ragdoll->count; at += 1u)
    {
        const embed_i32 speed = ragdoll->x[at] - ragdoll->x_previous[at];
        low = (speed < low) ? speed : low;
        high = (speed > high) ? speed : high;
    }
    check_that((high - low) > REDDO2D_FIXED(6), "a hit turns a fighter that stands on the floor");
}

// The most depth of a loose point of `ragdoll` below the point where its chain starts
static embed_i32 scarf_depth(const PhysicsRagdoll *ragdoll)
{
    embed_i32 most = 0;
    embed_i32 neck = 0;
    for (unsigned int at = 1u; at < ragdoll->count; at += 1u)
    {
        const unsigned int parent = ragdoll->parent[at];
        const int swings = (ragdoll->marks[at] & PHYSICS_MARK_LOOSE) != 0u;
        neck = (swings && ((ragdoll->marks[parent] & PHYSICS_MARK_LOOSE) == 0u)) ? ragdoll->y[parent] : neck;
        const embed_i32 depth = ragdoll->y[at] - neck;
        most = (swings && (depth > most)) ? depth : most;
    }
    return most;
}

// The scarf of player 2 hangs from the neck of a fighter that stands. A fast move pulls it out behind the fighter
static void trailed_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int two = row_of("fighter.p2");
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    const PhysicsRagdoll *const ragdoll = &s_world.ragdolls[s_world.ragdoll[two]];
    const embed_i32 hung = scarf_depth(ragdoll);
    check_that(hung > REDDO2D_FIXED(12), "the scarf hangs down from the neck of a fighter that stands");
    for (unsigned int step = 0u; step < 8u; step += 1u)
    {
        s_world.x[two] -= REDDO2D_FIXED(6);
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that(scarf_depth(ragdoll) < (hung - REDDO2D_FIXED(4)), "a fast move pulls the scarf out behind the fighter");
}

// The world stepped `steps` times
static void steps_taken(unsigned int steps)
{
    for (unsigned int step = 0u; step < steps; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
}

// The key `name` pressed for one step, and then let go
static void key_struck(const char *name)
{
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = name, .down = 1u);
    steps_taken(1u);
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = name, .down = 0u);
}

// Whether player 1 has the thing `name` in its hands
static int held(const char *name)
{
    const unsigned int thing = row_of(name);
    return (thing != REDDO2D_NONE) && (s_world.parent[thing] == row_of("fighter.p1"));
}

// The thing `name` put in front of player 1, who grabs it and throws it. The speed across at each of the 6 steps of the
// push goes into `speeds`. The answer is 1 where the hands of player 1 took the thing
static unsigned int thrown(const char *name, embed_i32 *speeds)
{
    if (yard_begun() != REDDO2D_READ)
    {
        return 0u;
    }
    steps_taken(20u);
    static const char *const s_things[] = {"thing.crate", "thing.table", "thing.chair",  "thing.barrel",
                                           "thing.vase",  "thing.bat",   "thing.katana", "thing.hammer"};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_things) / EMBED_SIZEOF(s_things[0])); at += 1u)
    {
        if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_things[at], .other = name, .cap = REDDO2D_CHAIN_BYTES))
        {
            cleared(s_things[at]);
        }
    }
    s_world.x[row_of(name)] = s_world.x[row_of("fighter.p1")] + REDDO2D_FIXED(20);
    s_world.y[row_of(name)] = s_world.y[row_of("fighter.p1")];
    key_struck("T");
    steps_taken(50u);
    const unsigned int took = held(name) ? 1u : 0u;
    key_struck("T");
    for (unsigned int step = 0u; (step < 30u) && held(name); step += 1u)
    {
        steps_taken(1u);
    }
    for (unsigned int at = 0u; at < 6u; at += 1u)
    {
        const unsigned int row = row_of(name);
        speeds[at] = (row != REDDO2D_NONE) ? s_world.hspeed[row] : 0;
        steps_taken(1u);
    }
    return took;
}

// A grab takes a thing of the yard, and the next grab throws it. The arms push it for 6 steps, and thus its speed grows
// at each. A light thing takes more speed from the push than a heavy one. The furniture breaks on the other fighter
static void thrown_checked(void)
{
    embed_i32 light[6];
    embed_i32 heavy[6];
    const unsigned int took = thrown("thing.chair", light);
    const embed_i32 health = s_world.variable[DEMO_HEALTH][row_of("fighter.p2")];
    check_that(took != 0u, "a grab takes a chair of the yard into the hands of the fighter");
    unsigned int grew = 0u;
    for (unsigned int at = 1u; at < 6u; at += 1u)
    {
        grew += (light[at] > light[at - 1u]) ? 1u : 0u;
    }
    check_that(grew == 5u, "the push of a throw gives a chair more speed at each of its steps");
    steps_taken(60u);
    embed_i32 scale = 0;
    check_that((s_world.variable[DEMO_HEALTH][row_of("fighter.p2")] < health) &&
                   (instances_of("thing.chair", &scale) == 0u),
               "a chair that is thrown at the other fighter harms it and breaks");
    check_that(thrown("thing.table", heavy) != 0u, "a grab takes a table, which is lower than the hands");
    check_that((heavy[5] > 0) && (light[5] > ((heavy[5] * 3) / 2)), "a chair leaves the hands faster than a table");
}

// A weapon hangs on the wall until a grab takes it. A blow with it in the hands is a swing, which harms more than a jab
static void armed_checked(void)
{
    if (yard_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int hung = row_of("thing.hammer.hung");
    const embed_i32 high = s_world.y[hung];
    steps_taken(30u);
    check_that(s_world.y[row_of("thing.hammer.hung")] == high, "a weapon on the wall hangs there");
    cleared("thing.crate");
    cleared("thing.vase");
    cleared("thing.table");
    cleared("thing.chair");
    cleared("thing.bat");
    s_world.x[row_of("thing.hammer.hung")] = s_world.x[row_of("fighter.p1")] + REDDO2D_FIXED(18);
    key_struck("T");
    steps_taken(50u);
    check_that(held("thing.hammer.hung"), "a grab takes a weapon off the wall");
    s_world.x[row_of("fighter.p2")] = s_world.x[row_of("fighter.p1")] + REDDO2D_FIXED(44);
    const embed_i32 health = s_world.variable[DEMO_HEALTH][row_of("fighter.p2")];
    key_struck("F");
    steps_taken(30u);
    check_that((s_world.variable[DEMO_HEALTH][row_of("fighter.p2")] < (health - REDDO2D_FIXED(5))) &&
                   held("thing.hammer.hung"),
               "a blow with a hammer in the hands is a swing of the hammer");
    // the place of the health of a thing among its variables, after its holder
    const embed_i32 worn = s_world.variable[1][row_of("thing.hammer.hung")];
    check_that(worn == REDDO2D_FIXED(82), "a swing that lands wears the hammer once");
    s_world.variable[1][row_of("thing.hammer.hung")] = 0;
    steps_taken(8u);
    check_that(instances_of("thing.hammer.hung", &(embed_i32){0}) == 0u,
               "a hammer that is worn out breaks in the hands");
}

// A fighter that flies limp into a wall of the yard cracks it, and the second one breaks it
static void walls_checked(void)
{
    if (yard_begun() != REDDO2D_READ)
    {
        return;
    }
    steps_taken(20u);
    cleared("thing");
    unsigned int thrown_in = 0u;
    embed_i32 scale = 0;
    for (; (thrown_in < 8u) && (instances_of("wall.right", &scale) != 0u); thrown_in += 1u)
    {
        const unsigned int two = row_of("fighter.p2");
        s_world.x[two] = REDDO2D_FIXED(240);
        s_world.variable[DEMO_STATE][two] = REDDO2D_FIXED(4);
        s_world.variable[DEMO_MOVE][two] = REDDO2D_FIXED(DEMO_STRUCK);
        s_world.hspeed[two] = REDDO2D_FIXED(8);
        s_world.vspeed[two] = -REDDO2D_FIXED(4);
        s_world.alarm[2][two] = 60;
        s_world.alarm[3][two] = 3;
        steps_taken(180u);
    }
    check_that(thrown_in == 2u, "a wall of the yard breaks as the second fighter flies into it");
}

// A move of the fighters. `hold` is the key of the stick, which goes down `steps` steps before the key `blow`. `move`
// is the number of the move, and `apart` is the way from player 1 to player 2 in pixels
typedef struct
{
    const char *hold;
    unsigned int steps;
    const char *blow;
    unsigned int move;
    int apart;
} DemoMove;

static const DemoMove s_moves[] = {
    {"D", 2u, "F", 41u, 34},  {"D", 2u, "G", 42u, 34},  {"D", 2u, "H", 43u, 34}, {"A", 2u, "F", 44u, 30},
    {"A", 2u, "G", 45u, 34},  {"A", 2u, "H", 46u, 34},  {"S", 9u, "F", 47u, 36}, {"S", 9u, "H", 48u, 34},
    {"W", 24u, "F", 49u, 30}, {"W", 24u, "G", 50u, 30},
};

// The move `move` played with player 2 at its place, crouched where `low` is 1. The harm goes into `harm`. The answer
// is 1 where player 1 took the move that the keys ask for
static unsigned int move_played(const DemoMove *move, unsigned int low, embed_i32 *harm)
{
    *harm = 0;
    if (world_begun() != REDDO2D_READ)
    {
        return 0u;
    }
    steps_taken(20u);
    if (low != 0u)
    {
        EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "Down", .down = 1u);
    }
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = move->hold, .down = 1u);
    steps_taken(move->steps);
    s_world.x[row_of("fighter.p2")] = s_world.x[row_of("fighter.p1")] + REDDO2D_FIXED(move->apart);
    const embed_i32 health = s_world.variable[DEMO_HEALTH][row_of("fighter.p2")];
    key_struck(move->blow);
    const unsigned int took =
        (s_world.variable[DEMO_MOVE][row_of("fighter.p1")] == REDDO2D_FIXED(move->move)) ? 1u : 0u;
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = move->hold, .down = 0u);
    steps_taken(70u);
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "Down", .down = 0u);
    *harm = health - s_world.variable[DEMO_HEALTH][row_of("fighter.p2")];
    return took;
}

// The stick changes the blow of a key: the stick ahead, back or down, and a key in the air. A high blow goes over a
// fighter that crouches, and a low one does not. A fighter comes back to its stance after each blow
static void moves_checked(void)
{
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_moves) / EMBED_SIZEOF(s_moves[0])); at += 1u)
    {
        char text[128];
        VerbaLinea said = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_put(&said, "the move ");
        mmgr_line_decimal(&said, s_moves[at].move, 1u);
        mmgr_line_put(&said, " comes from its keys, harms the other fighter and ends in the stance");
        (void)mmgr_line_finish(&said);
        embed_i32 harm = 0;
        const unsigned int took = move_played(&s_moves[at], 0u, &harm);
        const unsigned int one = row_of("fighter.p1");
        check_that((took != 0u) && (harm > 0) && (s_world.variable[DEMO_STATE][one] == 0) &&
                       (s_world.image_xscale[one] > 0),
                   text);
    }
    embed_i32 high = 0;
    embed_i32 low = 0;
    (void)move_played(&s_moves[0], 1u, &high);
    (void)move_played(&s_moves[7], 1u, &low);
    check_that((high == 0) && (low > 0), "a hook goes over a fighter that crouches, and a sweep takes it down");
}

// The key `name` down for `steps` steps
static void key_kept(const char *name, unsigned int steps)
{
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = name, .down = 1u);
    steps_taken(steps);
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = name, .down = 0u);
}

// The power of a fighter: its object, and the times that player 1 changes to get it. Last are the health of the two
// fighters before the power. A fighter that player 2 has does not come to player 1
typedef struct
{
    const char *name;
    unsigned int changes;
    int own;
    int other;
} DemoPower;
static const DemoPower s_powers[] = {
    {"fighter.p1.kuro", 0u, 50, 90}, {"fighter.p1.sol", 1u, 50, 90},  {"fighter.p1.blu", 2u, 50, 90},
    {"fighter.p1.rai", 3u, 50, 90},  {"fighter.p1.vert", 4u, 50, 90}, {"fighter.p1.kuro", 5u, 50, 90},
};

// Whether player 1 gets the fighter of `power` with its health kept, and the whole charge then does what it does. The
// lunch of one fighter heals it, and each other power harms player 2
static unsigned int power_played(const DemoPower *power)
{
    if (world_begun() != REDDO2D_READ)
    {
        return 0u;
    }
    steps_taken(20u);
    s_world.variable[DEMO_HEALTH][row_of("fighter.p1")] = REDDO2D_FIXED(power->own);
    s_world.variable[DEMO_HEALTH][row_of("fighter.p2")] = REDDO2D_FIXED(power->other);
    const embed_i32 place = s_world.x[row_of("fighter.p1")];
    for (unsigned int change = 0u; change < power->changes; change += 1u)
    {
        key_struck("C");
        steps_taken(12u);
        cleared("card");
    }
    const unsigned int came = row_of(power->name);
    if ((came == REDDO2D_NONE) || (came != row_of("fighter.p1")) || (s_world.x[came] != place) ||
        (s_world.variable[DEMO_HEALTH][came] != REDDO2D_FIXED(power->own)))
    {
        return 0u;
    }
    key_kept("V", 110u);
    unsigned int behind = 0u;
    for (unsigned int step = 0u; step < 130u; step += 1u)
    {
        steps_taken(1u);
        behind |= (s_world.x[row_of("fighter.p1")] > s_world.x[row_of("fighter.p2")]) ? 1u : 0u;
    }
    const embed_i32 own = s_world.variable[DEMO_HEALTH][row_of("fighter.p1")];
    const embed_i32 other = s_world.variable[DEMO_HEALTH][row_of("fighter.p2")];
    const unsigned int heals = (power->changes == 2u) ? 1u : 0u;
    const unsigned int blinks = (power->changes == 4u) ? 1u : 0u;
    const embed_i32 least = REDDO2D_FIXED(power->own + ((heals != 0u) ? 30 : 0));
    const unsigned int harmed = (other < REDDO2D_FIXED(power->other)) ? 1u : 0u;
    return ((own == least) && (harmed != heals) && (behind == blinks)) ? 1u : 0u;
}

// Each fighter has a power of its own at the whole charge. The eruption is that of player 2 at the start
static void powers_checked(void)
{
    static const char *const s_said[] = {
        "the ray of the eyes harms the other fighter",
        "a change gives the next fighter at the same place, and its sun harms the other one",
        "the lunch heals the fighter that eats it, and harms no one",
        "the fighter of player 2 does not come to player 1, and the lightning harms it",
        "the blink ends at the back of the other fighter with a blow",
        "the changes come back to the first fighter",
    };
    for (unsigned int at = 0u; at < (unsigned int)(EMBED_SIZEOF(s_powers) / EMBED_SIZEOF(s_powers[0])); at += 1u)
    {
        check_that(power_played(&s_powers[at]) != 0u, s_said[at]);
    }
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    steps_taken(20u);
    key_kept("M", 110u);
    steps_taken(60u);
    check_that((s_world.variable[DEMO_HEALTH][row_of("fighter.p1")] < REDDO2D_FIXED(100)) &&
                   (s_world.variable[DEMO_HEALTH][row_of("fighter.p2")] == REDDO2D_FIXED(100)),
               "the eruption harms the other fighter alone");
}

// A kick in a dash is a leap with the two feet ahead. The blow throws player 2 away, and player 1 bounces off it
static void leapt_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    steps_taken(20u);
    s_world.x[row_of("fighter.p2")] = s_world.x[row_of("fighter.p1")] + REDDO2D_FIXED(80);
    const embed_i32 health = s_world.variable[DEMO_HEALTH][row_of("fighter.p2")];
    const embed_i32 place = s_world.x[row_of("fighter.p2")];
    const embed_i32 floor = s_world.y[row_of("fighter.p1")];
    key_struck("R");
    steps_taken(6u);
    key_struck("H");
    embed_i32 top = floor;
    unsigned int back = 0u;
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        steps_taken(1u);
        const unsigned int one = row_of("fighter.p1");
        top = (s_world.y[one] < top) ? s_world.y[one] : top;
        back |= (s_world.hspeed[one] < 0) ? 1u : 0u;
    }
    const unsigned int two = row_of("fighter.p2");
    check_that(((floor - top) > REDDO2D_FIXED(10)) && (s_world.variable[DEMO_HEALTH][two] < health) &&
                   ((s_world.x[two] - place) > REDDO2D_FIXED(20)) && (back != 0u),
               "a kick in a dash leaps, throws the other fighter away and bounces off it");
}

// A text of an instance draws where the instance is visible. Thus each object with a text of its own is visible
static void texts_checked(void)
{
    const Reddo2dGame *const game = &s_play.game;
    unsigned int texts = 0u;
    unsigned int hidden = 0u;
    if (world_begun() == REDDO2D_READ)
    {
        for (unsigned int rule = 0u; rule < game->count.rules; rule += 1u)
        {
            const Reddo2dRule *const drawn = &game->rules[rule];
            if ((drawn->event == REDDO2D_EVENT_DRAW_GUI) && (drawn->object != REDDO2D_NONE))
            {
                texts += 1u;
                hidden += (game->objects[drawn->object].value[REDDO2D_OBJECT_VISIBLE] == 0) ? 1u : 0u;
            }
        }
    }
    check_that((texts > 0u) && (hidden == 0u),
               "each object with a text of its own is visible, and thus the text draws");
}

// The feet of a ragdoll at the last step: the instance that has the ragdoll, its sprite, and the balls of its two feet
typedef struct
{
    unsigned int id;
    unsigned int sprite;
    embed_i32 place[2][2];
} DemoFeet;
static DemoFeet s_feet[REDDO2D_INSTANCES];

// The steps of a foot on the floor, and the way in 16.16 that the feet go across in them. Then come the steps of a body
// on the floor, and its way. Last are the steps of a body that goes across in the animation idle
typedef struct
{
    embed_i64 foot_steps;
    embed_i64 foot_way;
    embed_i64 body_steps;
    embed_i64 body_way;
    unsigned int idle;
} DemoGait;

// The size of `value`
static embed_i32 size_of(embed_i32 value)
{
    return (value < 0) ? -value : value;
}

// Whether the sprite of the row `row` is the animation `name` of an atlas
static int plays(unsigned int row, const char *name)
{
    const unsigned int sprite = s_world.sprite[row];
    const char *const whole = (sprite < s_world.sprites_count) ? s_world.sprites[sprite].name : "";
    const char *const dot =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = whole, .cap = REDDO2D_CHAIN_BYTES, .byte = '.');
    return (dot != EMBED_NULL) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = dot + 1, .other = name, .cap = DEMO_MOVE_BYTES);
}

// The point at the ball of the foot whose ankle is the point `ankle`: the first point of `rig` under it
static unsigned int ball_of(const Reddo2dLiveRig *rig, unsigned int ankle)
{
    unsigned int ball = ankle;
    for (unsigned int point = rig->points; point > ankle; point -= 1u)
    {
        ball = (rig->parent[point - 1u] == ankle) ? (point - 1u) : ball;
    }
    return ball;
}

// The step of the row `row` in `gait`. The row must play the animation `name`, or idle, on the floor. A foot is on the
// floor where its ball is low at the two ends of the step
static void gait_taken(DemoGait *gait, unsigned int row, const char *name)
{
    const unsigned int at = s_world.ragdoll[row];
    if ((at == REDDO2D_NONE) || (s_world.ragdoll_live[at] == EMBED_NULL))
    {
        return;
    }
    const Reddo2dLiveRig *const rig = s_world.ragdoll_live[at]->rig;
    const PhysicsRagdoll *const ragdoll = &s_world.ragdolls[at];
    DemoFeet *const feet = &s_feet[at];
    const int same = (feet->id == s_world.id[row]) && (feet->sprite == s_world.sprite[row]);
    const int landed = (s_world.flags[row] & REDDO2D_LANDED) != 0u;
    const int counted = same && landed && plays(row, name);
    const embed_i32 way = size_of(s_world.x[row] - s_world.xprevious[row]);
    gait->idle += (same && landed && (size_of(s_world.hspeed[row]) > DEMO_IDLE_WAY) && plays(row, "idle")) ? 1u : 0u;
    gait->body_steps += counted ? 1 : 0;
    gait->body_way += counted ? way : 0;
    // the way of the foot on the floor that goes the least, and DEMO_FAR where no foot is on the floor
    embed_i32 least = DEMO_FAR;
    for (unsigned int leg = 0u; leg < 2u; leg += 1u)
    {
        const unsigned int ball = ball_of(rig, rig->reach[leg].end);
        const embed_i32 low = s_world.y[row] - DEMO_BALL;
        const int down = counted && (ragdoll->y[ball] > low) && (feet->place[leg][1] > low);
        const embed_i32 gone = size_of(ragdoll->x[ball] - feet->place[leg][0]);
        least = (down && (gone < least)) ? gone : least;
        feet->place[leg][0] = ragdoll->x[ball];
        feet->place[leg][1] = ragdoll->y[ball];
    }
    gait->foot_steps += (least < DEMO_FAR) ? 1 : 0;
    gait->foot_way += (least < DEMO_FAR) ? least : 0;
    feet->id = s_world.id[row];
    feet->sprite = s_world.sprite[row];
}

// Whether the feet of `gait` stay where they stand: a foot on the floor goes across less than a fourth of what the
// body goes
static int stood(const DemoGait *gait)
{
    return (gait->foot_steps > 20) && (gait->body_way > REDDO2D_FIXED(20)) &&
           ((gait->foot_way * 4 * gait->body_steps) < (gait->body_way * gait->foot_steps));
}

// Player 1 runs ahead in the fight and walks back, and the foot on the floor stays where it is
static void walk_checked(void)
{
    static const char *const keys[2] = {"D", "A"};
    for (unsigned int way = 0u; way < 2u; way += 1u)
    {
        if (world_begun() != REDDO2D_READ)
        {
            return;
        }
        DemoGait gait = {0};
        steps_taken(20u);
        EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = keys[way], .down = 1u);
        for (unsigned int step = 0u; step < DEMO_WALK_STEPS; step += 1u)
        {
            steps_taken(1u);
            gait_taken(&gait, row_of("fighter.p1"), (way == 0u) ? "advance" : "walk");
        }
        EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = keys[way], .down = 0u);
        check_that(stood(&gait), (way == 0u) ? "the feet of a fighter that runs ahead stand on the floor"
                                             : "the feet of a fighter that walks back stand on the floor");
    }
}

// The intro with no key. The lives of its fighters never pass the ragdolls that a world has, and most of them fall. The
// foot of a fighter that runs stays where it stands. The fight begins at its end
static void intro_checked(void)
{
    if (house_begun() != REDDO2D_READ)
    {
        return;
    }
    const unsigned int stunt =
        REDDO2D_GAME_INDEX(EMBED_CALL(reddo2d_game.found, Reddo2dGameCfg, .game_read = &s_play.game, .name = "stunt"));
    unsigned int most = 0u;
    unsigned int fallen = 0u;
    unsigned int fight = REDDO2D_NONE;
    DemoGait gait = {0};
    for (unsigned int step = 0u; (step < DEMO_INTRO_STEPS) && (fight == REDDO2D_NONE); step += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
        unsigned int lives = 0u;
        unsigned int down = 0u;
        for (unsigned int row = 0u; row < s_world.count; row += 1u)
        {
            const unsigned int life = (s_world.kin[s_world.object[row]][stunt / 32u] >> (stunt % 32u)) & 1u;
            lives += life;
            if (life != 0u)
            {
                gait_taken(&gait, row, "run");
            }
            down += ((life != 0u) && (s_world.strength[row] == 0)) ? 1u : 0u;
        }
        most = (lives > most) ? lives : most;
        fallen = (down > fallen) ? down : fallen;
        fight = row_of("fighter.p1");
    }
    check_that(stood(&gait), "the feet of a fighter that runs stand on the floor");
    check_that(gait.idle == 0u, "no fighter of the intro goes across in the animation idle");
    check_that((most > 6u) && (most <= REDDO2D_INSTANCES), "the lives of the intro have a ragdoll each");
    check_that(fallen > 6u, "the fighters of the intro fall");
    check_that((fight != REDDO2D_NONE) && (row_of("stunt") == REDDO2D_NONE), "the intro ends in the fight");
}

// Player 1 walks into the scene and out of it, inside the floor. A blow of player 1 reaches player 2 where both stand
// at one place in depth, and it goes past where they do not. A fighter walks past the table behind it
static void deep_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    steps_taken(20u);
    const unsigned int one = row_of("fighter.p1");
    const unsigned int two = row_of("fighter.p2");
    const embed_i32 middle = s_world.z[one];
    const embed_i32 stood = s_world.x[one];
    key_kept("Z", 40u);
    steps_taken(2u);
    check_that((s_world.z[one] == REDDO2D_FIXED(26)) && (s_world.variable[DEMO_STATE][one] == 0) &&
                   ((s_world.x[one] - stood) < REDDO2D_FIXED(3)) && ((stood - s_world.x[one]) < REDDO2D_FIXED(3)),
               "a fighter walks into the scene as far as the wall, and it does not go across");
    s_world.x[two] = s_world.x[one] + REDDO2D_FIXED(30);
    const embed_i32 whole = s_world.variable[DEMO_HEALTH][two];
    s_world.z[two] = REDDO2D_FIXED(4);
    key_kept("F", 1u);
    steps_taken(39u);
    const int missed = s_world.variable[DEMO_HEALTH][row_of("fighter.p2")] == whole;
    s_world.z[row_of("fighter.p2")] = REDDO2D_FIXED(20);
    s_world.x[row_of("fighter.p2")] = s_world.x[row_of("fighter.p1")] + REDDO2D_FIXED(30);
    key_kept("F", 1u);
    steps_taken(39u);
    check_that(missed && (s_world.variable[DEMO_HEALTH][row_of("fighter.p2")] < whole),
               "a blow goes past a fighter that stands at another place in depth, and it reaches one that stands near");
    key_kept("X", 60u);
    steps_taken(2u);
    check_that((middle == REDDO2D_FIXED(12)) && (s_world.z[row_of("fighter.p1")] == 0),
               "a fighter walks out of the scene as far as the edge of the floor");
    // the table comes with the yard alone
    if (yard_begun() != REDDO2D_READ)
    {
        return;
    }
    steps_taken(20u);
    s_world.z[row_of("fighter.p1")] = 0;
    s_world.x[row_of("fighter.p2")] = REDDO2D_FIXED(270);
    s_world.x[row_of("fighter.p1")] = REDDO2D_FIXED(124);
    const embed_i32 table = s_world.x[row_of("thing.table")];
    key_kept("D", 110u);
    check_that((s_world.x[row_of("fighter.p1")] > (table + REDDO2D_FIXED(20))) &&
                   (s_world.x[row_of("thing.table")] == table),
               "a fighter at the front of the floor walks past the table, which stands behind it");
}

// The power glove falls into the yard, and player 1 wears it. The glove pulls the fighter off the floor, and the
// picture goes out from the fist. The white balls then harm player 2, and a blow of player 1 is harder
static void gloved_checked(void)
{
    if (world_begun() != REDDO2D_READ)
    {
        return;
    }
    steps_taken(20u);
    const embed_i32 floor = s_world.y[row_of("fighter.p1")];
    s_world.x[row_of("fighter.p1")] = REDDO2D_FIXED(160);
    s_world.alarm[2][row_of("referee")] = 1;
    unsigned int wait = 0u;
    while ((wait < 120u) && (row_of("gauntlet.p1") == REDDO2D_NONE))
    {
        steps_taken(1u);
        wait += 1u;
    }
    check_that((row_of("gauntlet.p1") != REDDO2D_NONE) && (row_of("glove") == REDDO2D_NONE),
               "the glove falls into the yard, and the fighter that it touches wears it");
    embed_i32 top = floor;
    unsigned int dark = 0u;
    unsigned int most = 0u;
    for (unsigned int step = 0u; step < 260u; step += 1u)
    {
        steps_taken(1u);
        embed_i32 scale = 0;
        const embed_i32 y = s_world.y[row_of("fighter.p1")];
        top = (y < top) ? y : top;
        dark += instances_of("crt", &scale);
        const unsigned int bursts = instances_of("burst", &scale);
        most = (bursts > most) ? bursts : most;
    }
    const unsigned int one = row_of("fighter.p1");
    check_that(((floor - top) > REDDO2D_FIXED(30)) && (s_world.y[one] == floor) &&
                   (s_world.variable[DEMO_STATE][one] == 0),
               "the glove pulls the fighter into the air, and the fighter comes down to its stance");
    check_that((dark > 30u) && (dark < 50u) && (most > 4u),
               "the picture goes out once, and white balls blow up after it");
    check_that((s_world.variable[DEMO_HEALTH][row_of("fighter.p2")] < REDDO2D_FIXED(100)) &&
                   (s_world.variable[DEMO_HEALTH][one] == REDDO2D_FIXED(100)),
               "the white balls harm the other fighter alone");
    s_world.alarm[0][row_of("gauntlet.p1")] = 1;
    steps_taken(3u);
    check_that((row_of("gauntlet.p1") == REDDO2D_NONE) && (row_of("mitt") == REDDO2D_NONE),
               "the power of the glove ends");
}

// A fighter that rolls goes ahead, and no blow meets it. A punch or a kick in the roll comes as the roll ends
static void rolled_checked(void)
{
    static const char *const s_outs[2] = {"F", "H"};
    for (unsigned int out = 0u; out < 2u; out += 1u)
    {
        if (world_begun() != REDDO2D_READ)
        {
            return;
        }
        steps_taken(20u);
        const embed_i32 from = s_world.x[row_of("fighter.p1")];
        EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "S", .down = 1u);
        steps_taken(4u);
        key_struck("E");
        EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = "S", .down = 0u);
        steps_taken(6u);
        const unsigned int one = row_of("fighter.p1");
        const unsigned int rolls = (s_world.variable[DEMO_STATE][one] == REDDO2D_FIXED(7)) ? 1u : 0u;
        s_world.x[row_of("fighter.p2")] = s_world.x[one] + REDDO2D_FIXED(64);
        const embed_i32 health = s_world.variable[DEMO_HEALTH][row_of("fighter.p2")];
        key_struck(s_outs[out]);
        steps_taken(40u);
        check_that((rolls != 0u) && ((s_world.x[row_of("fighter.p1")] - from) > REDDO2D_FIXED(30)) &&
                       (s_world.variable[DEMO_HEALTH][row_of("fighter.p2")] < health),
                   (out == 0u) ? "a punch comes out of a roll" : "a slide comes out of a roll");
    }
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    rounds_checked();
    moves_checked();
    rolled_checked();
    powers_checked();
    leapt_checked();
    gloved_checked();
    intro_checked();
    walk_checked();
    deep_checked();
    texts_checked();
    thrown_checked();
    armed_checked();
    walls_checked();
    limp_checked();
    struck_checked();
    lying_checked();
    stopped_checked();
    bent_checked();
    slammed_checked();
    trailed_checked();
    recoiled_checked();
    comic_checked();
    charged_checked();
    return check_ended();
}
