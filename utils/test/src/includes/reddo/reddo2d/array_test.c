// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// array_test.c: the check of the arrays and the structs of a game. A number array grows and shrinks, and the
// arrays after it keep their elements. A pointer array gives the properties of each, by an index that is a number,
// a global variable or an element of another array. Each wrong line is a refusal
#include "../../../../../../includes/reddo/reddo2d/world.h"
#include "../../../check/check.h"
#include "platform/platform.h"

static double s_cell[1u << 15u];
static Reddo2dGame s_game;
static Reddo2dWorld s_world;
static Reddo2dWorld s_twin;

// the globals of the check come in the order of their names: at, n, out
#define CHECK_HEAD                                                                                                     \
    "game g\nglobal at 0\nglobal n 0\nglobal out 0\narray zebra 7 8\nstruct actors 2 hp 320 mhp 400\n"                 \
    "array party 1 2\narray actors struct hp mhp level\nstruct actors 1 hp 450 level 3\narray empty\n"                 \
    "object it\nvariable it v 5\ninstance it 0 0\n"
#define CHECK_AT 0u
#define CHECK_N 1u
#define CHECK_OUT 2u

static unsigned int length_of(const char *text)
{
    // a text of the check is a few thousand bytes at most
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 1u << 16u);
}

// the lines `lines` after `head`, read into s_game: the answer, and the line of a refusal into `refused`
static unsigned int read_after(const char *head, const char *lines, unsigned int *refused)
{
    static char text[8192];
    Reddo2dGameCounts counts;
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, head);
    mmgr_line_put(&line, lines);
    if ((mmgr_line_finish(&line) == 0u) ||
        (EMBED_CALL(reddo2d_game.counted, Reddo2dGameCfg, .text = text, .length = length_of(text),
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_game.bytes, Reddo2dGameCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_game.laid, Reddo2dGameCfg, .counts = &counts, .cell = s_cell, .game = &s_game);
    return EMBED_CALL(reddo2d_game.read, Reddo2dGameCfg, .text = text, .length = length_of(text), .game = &s_game,
                      .owner = g_view_owner, .line_out = refused);
}

static unsigned int read_of(const char *lines)
{
    unsigned int refused = 0u;
    return read_after(CHECK_HEAD, lines, &refused);
}

// the game with the lines `lines` begun and taken on by `steps` steps: 1, or 0 for a refusal
static int ran(const char *lines, unsigned int steps)
{
    const int begins =
        (read_of(lines) == REDDO2D_READ) &&
        (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_world, .game = &s_game) == REDDO2D_READ);
    for (unsigned int at = 0u; begins && (at < steps); at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    return begins;
}

// whether the global variable of the place `place` has the value `value`
static int is(unsigned int place, double value)
{
    return reddo2d_number_compared(s_world.global[place], reddo2d_number_of(value)) == 0;
}

static void elements_checked(void)
{
    check_that(ran("step global.out.set(global.party[1])\nstep global.n.set(global.party.length)\n", 1u) &&
                   is(CHECK_OUT, 2.0) && is(CHECK_N, 2.0),
               "an array has its elements from the index 0, and its count");
    check_that(ran("step global.party[0].add(40.5)\nstep global.out.set(global.party[0])\n", 1u) && is(CHECK_OUT, 41.5),
               "an element takes an action");
    check_that(ran("step global.out.set(9)\nstep global.party[2].set(5)\nstep global.out.set(global.party[2])\n"
                   "step global.party[2].equal(0) global.out.set(1)\n",
                   1u) &&
                   is(CHECK_OUT, 9.0),
               "an index past the array does nothing, and its condition fails");
    check_that(ran("step global.n.set(-1)\nstep global.out.set(9)\nstep global.out.set(global.party[global.n])\n"
                   "step global.n.set(0.5)\nstep global.out.set(global.party[global.n])\n",
                   1u) &&
                   is(CHECK_OUT, 9.0),
               "an index below 0 and one with a fraction do nothing");
}

static void counts_checked(void)
{
    check_that(
        ran("step global.party.push(7)\nstep global.party.push(global.n)\nstep global.n.set(global.party.length)\n"
            "step global.out.set(global.party[2])\nstep global.at.set(global.zebra[1])\n",
            1u) &&
            is(CHECK_N, 4.0) && is(CHECK_OUT, 7.0) && is(CHECK_AT, 8.0),
        "a push puts a number at the end, and the array after it keeps its elements");
    check_that(ran("step global.party.push(1)\nstep global.party.remove(1)\nstep global.n.set(global.party.length)\n"
                   "step global.out.set(global.party[0])\nstep global.at.set(global.zebra[0])\n",
                   1u) &&
                   is(CHECK_N, 1.0) && is(CHECK_OUT, 2.0) && is(CHECK_AT, 7.0),
               "a remove takes out each element of its number");
    check_that(ran("step global.party.clear\nstep global.empty.push(3)\nstep global.n.set(global.party.length)\n"
                   "step global.out.set(global.empty[0])\nstep global.at.set(global.zebra[1])\n",
                   1u) &&
                   is(CHECK_N, 0.0) && is(CHECK_OUT, 3.0) && is(CHECK_AT, 8.0),
               "a clear takes out each of them, and an array with no element grows");
    check_that(
        ran("step global.party.contains(2) global.party.not_contains(3) global.out.add(1)\n"
            "step global.party.contains(3) global.out.add(10)\nstep global.party.not_contains(2) global.out.add(100)\n"
            "step global.party.length.equal(2) global.out.add(1000)\n",
            1u) &&
            is(CHECK_OUT, 1001.0),
        "a condition asks whether an array has a number, and for its count");
    check_that(ran("step global.party.push(1)\n", 5000u) && ran("step global.party.push(1)\n", 5000u) &&
                   (s_world.array[2].count == 5002u) && (s_world.refused == 0u),
               "an array has no greatest count of its own");
}

static void structs_checked(void)
{
    check_that(ran("step global.out.set(global.actors[2].hp)\nstep global.n.set(global.actors[1].mhp)\n"
                   "step global.at.set(global.actors.length)\n",
                   1u) &&
                   is(CHECK_OUT, 320.0) && is(CHECK_N, 0.0) && is(CHECK_AT, 3.0),
               "a struct gives its properties, one that its line leaves out is 0, and it can come before its array");
    check_that(ran("step global.actors[1].hp.add(-500)\nstep global.actors[1].hp.below(0) global.actors[1].hp.set(0)\n"
                   "step global.out.set(global.actors[1].hp)\nstep global.n.set(global.actors[1].level)\n",
                   1u) &&
                   is(CHECK_OUT, 0.0) && is(CHECK_N, 3.0),
               "a property takes an action and a condition, and the one beside it keeps its number");
    check_that(
        ran("step global.out.set(9)\nstep global.out.set(global.actors[0].hp)\nstep global.actors[0].hp.set(5)\n",
            1u) &&
            is(CHECK_OUT, 9.0),
        "an index with no struct does nothing");
    check_that(ran("step global.n.set(1)\nstep global.actors[global.party[global.n]].hp.add(-20)\n"
                   "step global.out.set(global.actors[2].hp)\n",
                   1u) &&
                   is(CHECK_OUT, 300.0),
               "the index of a struct is an element, and the index of that is a global variable");
    check_that(ran("create cutscene.start(inn)\ncutscene inn\n  global.at.set(0)\n"
                   "  while global.at.below(global.party.length)\n"
                   "    global.actors[global.party[global.at]].hp.set(global.party.length)\n"
                   "    global.out.add(global.actors[global.party[global.at]].hp)\n    global.at.add(1)\n  end\nend\n",
                   2u) &&
                   is(CHECK_OUT, 4.0) && is(CHECK_AT, 2.0),
               "a loop goes over the party, and each member is an actor");
    check_that(ran("create it.v.set(global.actors[1].level)\nstep.it self.v.equal(global.actors[1].level) "
                   "global.out.set(self.v)\nstep.it global.zebra[0].set(self.v)\nstep global.n.set(global.zebra[0])\n",
                   2u) &&
                   is(CHECK_OUT, 3.0) && is(CHECK_N, 3.0),
               "an instance takes a property, and an element takes a variable of an instance");
}

// whether the variable of the place `place` is the text `text`
static int says(unsigned int place, const char *text)
{
    const Reddo2dNumber value = s_world.global[place];
    return (value.kind == REDDO2D_NUMBER_TEXT) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = &s_game.letters[s_game.texts[value.whole].first],
                      .other = text, .cap = REDDO2D_CHAIN_BYTES);
}

static void texts_checked(void)
{
    check_that(
        ran("step global.out.set(\"Ann (the 2nd) &quot;A&quot; &amp; co\")\nstep global.n.set(global.out)\n", 1u) &&
            says(CHECK_OUT, "Ann (the 2nd) \"A\" & co") && says(CHECK_N, "Ann (the 2nd) \"A\" & co"),
        "a variable takes a text with brackets and quotes, and another one takes it from there");
    check_that(
        ran("step global.out.set(\"Ann\")\nstep global.out.equal(\"Ann\") global.n.add(1)\n"
            "step global.out.equal(\"An\") global.n.add(10)\nstep global.out.not_equal(\"Bob\") global.n.add(100)\n"
            "step global.out.equal(0) global.n.add(1000)\nstep global.out.not_equal(0) global.n.add(10000)\n",
            1u) &&
            is(CHECK_N, 10101.0),
        "two texts are the same by their bytes, and a text is the same as no number");
    check_that(ran("array bag \"rope\" 3\narray heroes struct name\nstruct heroes 0 name \"Ann\"\n"
                   "struct heroes 1 name \"s\"\nstep global.bag.push(\"lamp\")\nstep global.bag.remove(\"rope\")\n"
                   "step global.bag.contains(\"lamp\") global.n.add(1)\nstep global.bag.not_contains(\"rope\") "
                   "global.n.add(10)\n"
                   "step global.heroes[1].name.set(global.heroes[0].name)\nstep global.out.set(global.heroes[1].name)\n"
                   "step global.heroes[0].name.set(\"s\")\nstep global.at.set(global.heroes[0].name)\n",
                   1u) &&
                   is(CHECK_N, 11.0) && says(CHECK_OUT, "Ann") && says(CHECK_AT, "s"),
               "an element and a property can be a text, and a text can have the name of a unit");
    check_that(ran("step global.out.set(\"Ann\")\nstep global.out.add(2)\n", 1u) && is(CHECK_OUT, 2.0),
               "a sum takes a text as 0");
    check_that((read_of("step global.out.add(\"Ann\")\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step global.out.below(\"Ann\") global.n.set(1)\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step global.out.set(\"Ann)\n") == REDDO2D_WORD_COUNT),
               "a text has no sum and no order, and a quote with no end is a refusal");
}

static void twins_checked(void)
{
    static const char lines[] = "step global.party.push(global.actors[1].hp)\nstep global.actors[2].hp.add(0.1)\n";
    unsigned char one[32] = {0};
    unsigned char other[32] = {0};
    unsigned char before[32] = {0};
    int same = ran(lines, 3u);
    EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &s_world, .digest_out = before);
    same = same && ran(lines, 4u);
    EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &s_world, .digest_out = one);
    same =
        same && (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_twin, .game = &s_game) == REDDO2D_READ);
    for (unsigned int at = 0u; same && (at < 4u); at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_twin);
    }
    EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &s_twin, .digest_out = other);
    check_that(same && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one, .other = other, .bytes = sizeof(one)) == 0) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one, .other = before, .bytes = sizeof(one)) != 0),
               "the digest of a world has its arrays, and two worlds with the same steps have the same one");
}

static void refusals_checked(void)
{
    unsigned int line = 0u;
    check_that(
        (read_after("game g\n", "array a 1\narray a 2\n", &line) == REDDO2D_TWICE) && (line == 3u) &&
            (read_after("game g\n", "array a 1\nglobal a 2\n", &line) == REDDO2D_TWICE) && (line == 3u) &&
            (read_after("game g\n", "array a struct x x\n", &line) == REDDO2D_TWICE) &&
            (read_after("game g\n", "array a struct x\nstruct a 1 x 1\nstruct a 1 x 2\n", &line) == REDDO2D_TWICE) &&
            (line == 4u),
        "two arrays, two properties and two structs in one place are refusals");
    check_that((read_after("game g\n", "array a one\n", &line) == REDDO2D_NUMBER) &&
                   (read_after("game g\n", "array a.b 1\n", &line) == REDDO2D_UNKNOWN) &&
                   (read_after("game g\n", "array a struct\n", &line) == REDDO2D_WORD_COUNT) &&
                   (read_after("game g\n", "array a 1\nstruct a 1 x 1\n", &line) == REDDO2D_NAME_UNKNOWN) &&
                   (read_after("game g\n", "array a struct x\nstruct a 1 y 1\n", &line) == REDDO2D_NAME_UNKNOWN) &&
                   (read_after("game g\n", "array a struct x\nstruct a 1 x\n", &line) == REDDO2D_WORD_COUNT) &&
                   (read_after("game g\n", "array a struct x\nstruct a 999999 x 1\n", &line) == REDDO2D_RANGE),
               "a wrong array and a wrong struct are refusals");
    check_that((read_of("step global.actors[1].set(1)\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step global.party[1].hp.set(1)\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step global.actors[1].mp.set(1)\n") == REDDO2D_NAME_UNKNOWN) &&
                   (read_of("step global.nobody[1].set(1)\n") == REDDO2D_NAME_UNKNOWN) &&
                   (read_of("step global.party[one].set(1)\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step global.party[].set(1)\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step global.party[1.set(1)\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step global.party[global.nobody].set(1)\n") == REDDO2D_NAME_UNKNOWN),
               "a reference with no such array, property or index is a refusal");
    check_that((read_of("step global.party[global.party[global.party[global.party[0]]]].set(1)\n") == REDDO2D_READ) &&
                   (read_of("step global.party[global.party[global.party[global.party[global.at]]]].set(1)\n") ==
                    REDDO2D_READ) &&
                   (read_of("step global.party[global.party[global.party[global.party[global.party[0]]]]].set(1)\n") ==
                    REDDO2D_RANGE),
               "a reference has up to 4 indexes inside each other");
    check_that((read_of("step global.actors.push(1)\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step global.party.length.set(1)\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step global.party.push\n") == REDDO2D_WORD_COUNT) &&
                   (read_of("step global.party.clear(1)\n") == REDDO2D_WORD_COUNT) &&
                   (read_of("step.it self.v.push(1)\n") == REDDO2D_UNKNOWN) &&
                   (read_of("step.it self.v.contains(1) self.v.set(1)\n") == REDDO2D_UNKNOWN),
               "the verbs of an array are of an array of numbers alone");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    elements_checked();
    counts_checked();
    structs_checked();
    texts_checked();
    twins_checked();
    refusals_checked();
    return check_ended();
}
