// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// cutscene_test.c: the check of the cutscenes of a game. A cutscene reads with its steps. A block that does not close,
// a label that is not there, and a call outside of a cutscene are refusals at their lines.
//
// A run takes its steps until it waits, and then it goes on after that time. The flow goes through an `if`, an `else`,
// a `while`, a `break` and a `goto`. A call runs another cutscene to its end. A run ends with its `self`. Two worlds
// with the same steps have the same digest
#include "../../../../../../includes/reddo/reddo2d/world.h"
#include "../../../check/check.h"
#include "platform/platform.h"

static double s_cell[1u << 16u];
static Reddo2dGame s_game;
static Reddo2dWorld s_world;
static Reddo2dWorld s_twin;
static unsigned int s_line;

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

// whether the game `text` is the refusal `answer` at the line `line`
static int refused(const char *text, unsigned int answer, unsigned int line)
{
    return (read_of(text) == answer) && (s_line == line);
}

// the world `world` of the game `text` begun: 1, or 0 for a refusal
static int begun(Reddo2dWorld *world, const char *text)
{
    return (read_of(text) == REDDO2D_READ) &&
           (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = world, .game = &s_game) == REDDO2D_READ);
}

static void stepped(Reddo2dWorld *world, unsigned int steps)
{
    for (unsigned int at = 0u; at < steps; at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = world);
    }
}

// whether the global variable at the place `at` of the sorted ones is the whole number `value`
static int global_is(unsigned int at, int value)
{
    return reddo2d_number_fixed(s_world.global[at]) == (embed_i64)value * 65536;
}

static void read_checked(void)
{
    check_that((read_of("game g\n"
                        "global a 0\n"
                        "object hero\n"
                        "object hero.child\n"
                        "cutscene greet hero\n"
                        "; a comment inside\n"
                        "\n"
                        "  self.x.add(1)\n"
                        "  if global.a.equal(0) self.x.above(3)\n"
                        "    wait(s 2)\n"
                        "  else\n"
                        "    exit\n"
                        "  end\n"
                        "end\n"
                        "cutscene later\n"
                        "end\n"
                        "step.hero.child cutscene.start(greet)\n") == REDDO2D_READ) &&
                   (s_game.count.cutscenes == 2u) && (s_game.cutscenes[0].steps == 6u) &&
                   (s_game.cutscenes[0].object == 0u) && (s_game.cutscenes[1].steps == 0u) &&
                   (s_game.cutscenes[1].object == REDDO2D_NONE),
               "a game with a cutscene of an object and an empty one reads");
    const Reddo2dRule *const steps = &s_game.rules[s_game.cutscenes[0].first];
    check_that((steps[0].flow == REDDO2D_FLOW_ACTION) && (steps[0].action.verb == REDDO2D_VERB_ADD) &&
                   (steps[1].flow == REDDO2D_FLOW_IF) && (steps[1].conditions == 2u) && (steps[1].jump == 4u) &&
                   (steps[2].action.verb == REDDO2D_VERB_WAIT) && (steps[3].flow == REDDO2D_FLOW_ELSE) &&
                   (steps[3].jump == 6u) && (steps[4].flow == REDDO2D_FLOW_EXIT) && (steps[5].line == 13u),
               "its steps are in the order of the file, and each branch knows where it goes on");
}

static void refusals_checked(void)
{
    check_that(refused("game g\ncutscene a\n  wait(1)\n", REDDO2D_BLOCK, 2u),
               "a cutscene with no end is a refusal at its own line");
    check_that(refused("game g\ncutscene a\n  while\n  end\n", REDDO2D_BLOCK, 2u) &&
                   refused("game g\ncutscene a\n  else\nend\n", REDDO2D_BLOCK, 3u) &&
                   refused("game g\ncutscene a\n  break\nend\n", REDDO2D_BLOCK, 3u),
               "a `while` takes its own end, and an `else` and a `break` need their blocks");
    check_that(refused("game g\ncutscene a\n  if\n  end\nend\n", REDDO2D_WORD_COUNT, 3u) &&
                   refused("game g\ncutscene a\n  exit now\nend\n", REDDO2D_WORD_COUNT, 3u),
               "an `if` with no condition and an `exit` with a word are refusals");
    check_that(refused("game g\ncutscene a\n  goto b\nend\n", REDDO2D_NAME_UNKNOWN, 3u) &&
                   refused("game g\ncutscene a\n  label b\n  label b\nend\n", REDDO2D_TWICE, 4u),
               "a `goto` of no label and a second label of one name are refusals");
    check_that(refused("game g\ncutscene a\nend\ncutscene a\nend\n", REDDO2D_TWICE, 4u) &&
                   refused("game g\ncutscene a b\nend\n", REDDO2D_NAME_UNKNOWN, 2u),
               "two cutscenes of one name, and one of no object, are refusals");
    check_that(refused("game g\nstep wait(1)\n", REDDO2D_UNKNOWN, 2u) &&
                   refused("game g\ncutscene a\nend\nstep cutscene.call(a)\n", REDDO2D_UNKNOWN, 4u) &&
                   refused("game g\nstep cutscene.start(a)\n", REDDO2D_NAME_UNKNOWN, 2u),
               "a rule can start a cutscene, and it can not wait or call one");
    check_that(refused("game g\nobject o\nobject p\ncutscene a o\nend\nstep.p cutscene.start(a)\n",
                       REDDO2D_NAME_UNKNOWN, 6u) &&
                   refused("game g\nobject o\ncutscene a o\nend\nstep cutscene.start(a)\n", REDDO2D_NAME_UNKNOWN, 5u),
               "a cutscene of an object starts from an instance of that object alone");
}

static void waits_checked(void)
{
    check_that(begun(&s_world, "game g\n"
                               "speed 30\n"
                               "global at 0\n"
                               "global runs 0\n"
                               "cutscene a\n"
                               "  global.at.set(1)\n"
                               "  wait(3)\n"
                               "  global.at.set(2)\n"
                               "  wait(ms 100)\n"
                               "  global.at.set(3)\n"
                               "  wait(global.at)\n"
                               "  global.at.set(4)\n"
                               "end\n"
                               "create cutscene.start(a)\n"
                               "step a.number.equal(1) global.runs.add(1)\n") &&
                   global_is(0u, 0),
               "a game starts a cutscene as it begins");
    stepped(&s_world, 1u);
    check_that(global_is(0u, 1) && (s_world.cutscenes == 1u), "the first step of the game takes its steps to the wait");
    stepped(&s_world, 2u);
    check_that(global_is(0u, 1), "a wait of 3 steps holds the cutscene for two more");
    stepped(&s_world, 1u);
    check_that(global_is(0u, 2), "and then it goes on");
    stepped(&s_world, 2u);
    check_that(global_is(0u, 2), "a wait of 100 milliseconds is 3 steps at a speed of 30");
    stepped(&s_world, 1u);
    check_that(global_is(0u, 3), "and then it goes on");
    stepped(&s_world, 3u);
    check_that(global_is(0u, 4) && (s_world.cutscenes == 0u) && global_is(1u, 10),
               "a wait can take a variable, and the count of the runs of a cutscene is a condition");
}

static void flow_checked(void)
{
    check_that(begun(&s_world, "game g\n"
                               "global i 0\n"
                               "global odd 0\n"
                               "global sum 0\n"
                               "global turn 0\n"
                               "cutscene a\n"
                               "  while global.i.below(10)\n"
                               "    global.i.add(1)\n"
                               "    global.turn.multiply(-1)\n"
                               "    global.turn.add(1)\n"
                               "    if global.turn.equal(1)\n"
                               "      global.odd.add(global.i)\n"
                               "    else\n"
                               "      while\n"
                               "        global.sum.add(1)\n"
                               "        if global.sum.above(0)\n"
                               "          break\n"
                               "        end\n"
                               "      end\n"
                               "    end\n"
                               "    global.i.equal(8) global.sum.add(100)\n"
                               "  end\n"
                               "  label again\n"
                               "  global.sum.add(1000)\n"
                               "  if global.sum.below(3000)\n"
                               "    goto again\n"
                               "  end\n"
                               "  exit\n"
                               "  global.sum.set(0)\n"
                               "end\n"
                               "create cutscene.start(a)\n"),
               "a game with the words of the flow begins");
    stepped(&s_world, 1u);
    // the odd numbers from 1 to 9 give 25. Each of the 5 even ones adds 1, the 8 adds 100, and then 3 times 1000 come
    check_that(global_is(0u, 10) && global_is(1u, 25) && global_is(2u, 3105) && (s_world.cutscenes == 0u),
               "the flow goes through a while, an if, an else, a break, a goto and an exit in one step of the game");
    check_that(begun(&s_world, "game g\n"
                               "global n 0\n"
                               "cutscene a\n"
                               "  while\n"
                               "    global.n.add(1)\n"
                               "  end\n"
                               "end\n"
                               "create cutscene.start(a)\n"),
               "a game with a while that does not end begins");
    stepped(&s_world, 2u);
    check_that((s_world.cutscenes == 1u) && (reddo2d_number_fixed(s_world.global[0]) > 0) &&
                   (reddo2d_number_fixed(s_world.global[0]) < (200000LL * 65536LL)),
               "a while with no wait does not stop the game");
}

static void calls_checked(void)
{
    check_that(begun(&s_world, "game g\n"
                               "global log 0\n"
                               "cutscene inner\n"
                               "  global.log.multiply(10)\n"
                               "  global.log.add(2)\n"
                               "  wait(2)\n"
                               "  global.log.multiply(10)\n"
                               "  global.log.add(3)\n"
                               "end\n"
                               "cutscene outer\n"
                               "  global.log.add(1)\n"
                               "  cutscene.call(inner)\n"
                               "  global.log.multiply(10)\n"
                               "  global.log.add(4)\n"
                               "  wait(1)\n"
                               "  cutscene.start(inner)\n"
                               "  cutscene.stop(outer)\n"
                               "  global.log.set(0)\n"
                               "end\n"
                               "create cutscene.start(outer)\n"
                               "create cutscene.start(outer)\n"),
               "a game with a call begins");
    stepped(&s_world, 2u);
    check_that(global_is(0u, 12) && (s_world.cutscenes == 1u) && (s_world.cutscene[0].depth == 2u),
               "a call waits inside the cutscene that it calls, and a second start of one that runs does nothing");
    stepped(&s_world, 1u);
    check_that(global_is(0u, 1234), "the caller goes on after the end of the call");
    stepped(&s_world, 1u);
    check_that(global_is(0u, 12342) && (s_world.cutscenes == 1u),
               "a start goes on beside the caller in the same step of the game, and a stop ends the caller");
    check_that(begun(&s_world, "game g\n"
                               "cutscene a\n"
                               "  cutscene.call(a)\n"
                               "end\n"
                               "create cutscene.start(a)\n"),
               "a cutscene that calls itself reads");
    stepped(&s_world, 1u);
    check_that((s_world.refused != 0u) && (s_world.cutscenes == 0u), "its calls stop at the bound, and it ends");
}

static void selves_checked(void)
{
    static const char text[] = "game g\n"
                               "global far 0\n"
                               "object hero\n"
                               "object foe\n"
                               "variable hero life 2\n"
                               "instance foe 100 0\n"
                               "instance hero 1 0\n"
                               "instance hero 2 0\n"
                               "cutscene walk hero\n"
                               "  while\n"
                               "    self.x.add(10)\n"
                               "    wait(1)\n"
                               "  end\n"
                               "end\n"
                               "cutscene look\n"
                               "  wait(1)\n"
                               "  if foe.x.above(99)\n"
                               "    global.far.set(foe.x)\n"
                               "  end\n"
                               "  hero.y.add(5)\n"
                               "  foe.destroy\n"
                               "end\n"
                               "create.hero cutscene.start(walk)\n"
                               "create cutscene.start(look)\n"
                               "step.hero self.x.above(41) self.destroy\n";
    check_that(begun(&s_world, text) && (s_world.cutscenes == 3u), "each instance has a run of its own");
    stepped(&s_world, 1u);
    check_that((s_world.x[1] == REDDO2D_FIXED(11)) && (s_world.x[2] == REDDO2D_FIXED(12)),
               "the self of a run is the instance that started it");
    stepped(&s_world, 1u);
    check_that(global_is(0u, 100) && (s_world.count == 2u) && (s_world.y[0] == REDDO2D_FIXED(5)) &&
                   (s_world.y[1] == REDDO2D_FIXED(5)),
               "a cutscene with no self asks for the first instance of an object, and it moves each of them");
    stepped(&s_world, 2u);
    check_that((s_world.x[0] == REDDO2D_FIXED(41)) && (s_world.x[1] == REDDO2D_FIXED(42)) && (s_world.cutscenes == 2u),
               "a run finds its self after an instance before it went");
    stepped(&s_world, 1u);
    check_that((s_world.count == 1u) && (s_world.cutscenes == 1u) && (s_world.x[0] == REDDO2D_FIXED(51)),
               "a run ends with its self");
    unsigned char digest[2][32];
    (void)begun(&s_twin, text);
    (void)begun(&s_world, text);
    stepped(&s_world, 3u);
    stepped(&s_twin, 3u);
    EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &s_world, .digest_out = digest[0]);
    EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &s_twin, .digest_out = digest[1]);
    check_that(EMBED_CALL(memor.cmp, MemoriaCfg, .src = digest[0], .other = digest[1], .bytes = 32u) == 0,
               "two worlds with the same steps have the same digest");
    s_twin.cutscene[0].wait += 1;
    EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &s_twin, .digest_out = digest[1]);
    check_that(EMBED_CALL(memor.cmp, MemoriaCfg, .src = digest[0], .other = digest[1], .bytes = 32u) != 0,
               "the digest holds the runs of the cutscenes");
}

static void held_checked(void)
{
    check_that(begun(&s_world, "game g\n"
                               "object hero\n"
                               "instance hero 0 0\n"
                               "cutscene walk hero\n"
                               "  while\n"
                               "    self.x.add(1)\n"
                               "    wait(1)\n"
                               "  end\n"
                               "end\n"
                               "create.hero cutscene.start(walk)\n"
                               "create.hero self.alarm.0.set(3)\n"
                               "alarm.0.hero hero.active_self.set(false)\n"),
               "a game whose instance sleeps begins");
    stepped(&s_world, 20u);
    check_that((s_world.cutscenes == 1u) && (s_world.x[0] < REDDO2D_FIXED(5)),
               "the run of an instance that is not active stays where it is");
}

static void plugins_checked(void)
{
    check_that(begun(&s_world, "game a\nview 480 270\nspeed 60\nglobal met 0\n"
                               "cutscene old\nplugin \"light\" \"on\" \"8\" of \"Lamp\" title \"Light on\"\n"
                               "global.met.add(10)\nplugin \"other\"\nglobal.met.add(100)\nend\n"
                               "cutscene plugin.light\nglobal.met.add(1)\nend\ncreate cutscene.start(old)\n"),
               "a game with the commands of a plugin begins");
    stepped(&s_world, 2u);
    check_that(reddo2d_number_fixed(s_world.global[0]) == ((embed_i64)111 * 65536),
               "the cutscene of a command answers it once, and the steps after a command go on with no answer too");
    check_that(refused("game a\nview 480 270\nspeed 60\ncutscene old\nplugin\nend\n", REDDO2D_WORD_COUNT, 5u) &&
                   refused("game a\nview 480 270\nspeed 60\ncutscene old\nplugin \"a\" of \"b\" of \"c\"\nend\n",
                           REDDO2D_TWICE, 5u),
               "a command with no name and one with two files are refusals");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    read_checked();
    refusals_checked();
    waits_checked();
    flow_checked();
    calls_checked();
    selves_checked();
    plugins_checked();
    held_checked();
    return check_ended();
}
