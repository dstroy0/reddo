// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// dialog_test.c: the check of the texts, the menus and the numbers of a cutscene. Each mark of a text reads, and a tag
// that is not there is a refusal at the line of its text.
//
// A text comes character by character, and a press shows the rest of it. The next press goes on. A wait inside a text
// takes a press or a time. A menu goes to the branch of its choice, and the cancel of a player has a branch of its own.
// A number takes its digits. A text stays open for the menu after it, and a second cutscene waits for the dialog
#include "../../../../../../includes/reddo/reddo2d/text_mark.h"
#include "../../../../../../includes/reddo/reddo2d/world.h"
#include "../../../check/check.h"
#include "platform/platform.h"
#include "window/gamepad.h"

// the front of each game of the check, which ends after the line 4
#define CHECK_HEAD "game g\nspeed 60\nfont f.pen 8\nglobal a 0\n"
#define CHECK_START "create cutscene.start(talk)\n"

static double s_cell[1u << 16u];
static Reddo2dGame s_game;
static Reddo2dWorld s_world;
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

// the world of the game `text` begun and its first step taken: 1, or 0 for a refusal
static int begun(const char *text)
{
    const int is = (read_of(text) == REDDO2D_READ) && (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg,
                                                                  .world = &s_world, .game = &s_game) == REDDO2D_READ);
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    return is;
}

static void stepped(unsigned int steps)
{
    for (unsigned int at = 0u; at < steps; at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
}

// a step with a press of the key `key`, which then goes up
static void pressed(const char *key)
{
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = key, .down = 1u);
    stepped(1u);
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = key, .down = 0u);
}

// whether the global variable `a` is the whole number `value`
static int value_is(int value)
{
    return reddo2d_number_fixed(s_world.global[0]) == (embed_i64)value * 65536;
}

static void marks_checked(void)
{
    static const char text[] = "A\n[[{{&quot;&[global.a]{color=#ff8000}{/color}{w=1.5}{w}{cps=0}{/cps}{nw}\xc3\xa9";
    static const unsigned int kinds[] = {
        REDDO2D_MARK_CHARACTER, REDDO2D_MARK_LINE,      REDDO2D_MARK_CHARACTER, REDDO2D_MARK_CHARACTER,
        REDDO2D_MARK_CHARACTER, REDDO2D_MARK_CHARACTER, REDDO2D_MARK_VALUE,     REDDO2D_MARK_COLOR,
        REDDO2D_MARK_COLOR_END, REDDO2D_MARK_WAIT,      REDDO2D_MARK_WAIT,      REDDO2D_MARK_SPEED,
        REDDO2D_MARK_SPEED,     REDDO2D_MARK_NO_WAIT,   REDDO2D_MARK_CHARACTER, REDDO2D_MARK_END};
    static const unsigned int values[] = {'A', 0u, '[', '{', '"', '&', 0u, 0xffff8000u, 0u, 0u, 0u, 0u, 0u, 0u, 0xe9u};
    const unsigned int count = (unsigned int)(EMBED_SIZEOF(kinds) / EMBED_SIZEOF(kinds[0]));
    int same = read_of(CHECK_HEAD) == REDDO2D_READ;
    embed_i32 numbers[16] = {0};
    unsigned int at = 0u;
    for (unsigned int each = 0u; same && (each < count); each += 1u)
    {
        Reddo2dTextMark mark;
        same = (reddo2d_text_mark_read(&s_game, text, at, &mark) == REDDO2D_READ) && (mark.kind == kinds[each]) &&
               ((each + 1u == count) || (mark.value == values[each]));
        numbers[each] = mark.number;
        at += mark.bytes;
    }
    check_that(same && (at == (EMBED_SIZEOF(text) - 1u)),
               "each mark of a text reads, and together they take each byte");
    check_that((numbers[9] == (REDDO2D_FIXED(3) / 2)) && (numbers[10] == 0) && (numbers[11] == 0) &&
                   (numbers[12] == REDDO2D_FIXED(REDDO2D_MARK_SPEED_DEFAULT)),
               "a wait and a speed have their numbers");
}

static void refusals_checked(void)
{
    check_that(refused(CHECK_HEAD "cutscene talk\n  text \"a {b} c\"\nend\n", REDDO2D_UNKNOWN, 6u) &&
                   refused(CHECK_HEAD "cutscene talk\n  text \"a [global.a\"\nend\n", REDDO2D_UNKNOWN, 6u) &&
                   refused(CHECK_HEAD "cutscene talk\n  text \"[global.b]\"\nend\n", REDDO2D_NAME_UNKNOWN, 6u) &&
                   refused(CHECK_HEAD "cutscene talk\n  text \"{color=red}\"\nend\n", REDDO2D_NUMBER, 6u),
               "a tag that is not there, an open bracket, a variable that is not there and a color are refusals");
    check_that(refused("game g\ncutscene talk\n  text \"a\"\nend\n", REDDO2D_NAME_UNKNOWN, 3u),
               "a text needs the font of the game");
    check_that(refused(CHECK_HEAD "cutscene talk\n  text\nend\n", REDDO2D_WORD_COUNT, 6u) &&
                   refused(CHECK_HEAD "cutscene talk\n  text \"a\" position left\nend\n", REDDO2D_UNKNOWN, 6u) &&
                   refused(CHECK_HEAD "cutscene talk\n  text \"a\" position\nend\n", REDDO2D_WORD_COUNT, 6u),
               "a text with no line, with a place that is not there, and with half a key are refusals");
    check_that(refused(CHECK_HEAD "cutscene talk\n  menu\n  end\nend\n", REDDO2D_BLOCK, 7u) &&
                   refused(CHECK_HEAD "cutscene talk\n  choice \"a\"\nend\n", REDDO2D_BLOCK, 6u) &&
                   refused(CHECK_HEAD "cutscene talk\n  menu\n    wait(1)\n    choice \"a\"\n  end\nend\n",
                           REDDO2D_BLOCK, 8u) &&
                   refused(CHECK_HEAD "cutscene talk\n  menu\n  choice \"a\"\n  cancel\n  choice \"b\"\n  end\nend\n",
                           REDDO2D_BLOCK, 9u),
               "a menu begins with a choice, and nothing comes after its cancel");
    check_that(refused(CHECK_HEAD "step input_number(global.a 4)\n", REDDO2D_UNKNOWN, 5u) &&
                   refused(CHECK_HEAD "cutscene talk\n  input_number(global.a 9)\nend\n", REDDO2D_RANGE, 6u) &&
                   refused(CHECK_HEAD "cutscene talk\n  input_number(5 2)\nend\n", REDDO2D_NAME_UNKNOWN, 6u),
               "a number is a step of a cutscene, it has 8 digits at most, and it goes into a global variable");
}

static void texts_checked(void)
{
    check_that(begun(CHECK_HEAD "cutscene talk\n"
                                "  text \"ab\" \"cd\" name \"Guard\" position top background dim\n"
                                "  global.a.set(1)\n"
                                "  text \"x{w}y{w=0.1}z{nw}\"\n"
                                "  global.a.set(2)\n"
                                "end\n" CHECK_START) &&
                   (s_world.dialog.text != REDDO2D_NONE) && (s_world.dialog.shown == 0u),
               "a text opens the dialog");
    const Reddo2dRule *const text = &s_game.rules[s_world.dialog.text];
    check_that((EMBED_CALL(memor.cmp, MemoriaCfg, .src = text->action.name, .other = "ab\ncd", .bytes = 6u) == 0) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = text->key, .other = "Guard", .bytes = 6u) == 0) &&
                   (text->action.box[0] == REDDO2D_DIALOG_TOP) && (text->action.box[1] == REDDO2D_DIALOG_DIM),
               "it has its lines, its name, its place and its background");
    stepped(1u);
    check_that(s_world.dialog.shown == 1u, "one character comes in each step at the speed of 60");
    stepped(10u);
    check_that((s_world.dialog.shown == 4u) && (s_world.dialog.whole == 1u) && value_is(0),
               "the whole text waits for the player");
    pressed("Enter");
    check_that(value_is(1) && (s_world.dialog.shown == 0u),
               "a press goes on, and the next text opens in the same step");
    stepped(20u);
    check_that((s_world.dialog.shown == 1u) && (s_world.dialog.held == 1u), "a wait inside a text waits for a press");
    pressed("Space");
    stepped(2u);
    check_that(s_world.dialog.shown == 2u, "and then the text goes on to the wait with a time");
    stepped(4u);
    check_that(s_world.dialog.shown == 2u, "a tenth of a second is 6 steps");
    stepped(4u);
    check_that(value_is(2) && (s_world.dialog.text == REDDO2D_NONE) && (s_world.cutscenes == 0u),
               "a text with no wait at its end closes by itself");
    check_that(begun(CHECK_HEAD "cutscene talk\n  text \"abcdefghijklmnop\"\n  global.a.set(1)\nend\n" CHECK_START),
               "a longer text opens");
    stepped(3u);
    pressed("Escape");
    check_that((s_world.dialog.shown == 16u) && value_is(0), "a press shows the rest of a text");
    pressed("Escape");
    check_that(value_is(1), "and the next press goes on");
    check_that(begun(CHECK_HEAD "cutscene talk\n  text \"{cps=0}abc{cps=30}defg\"\nend\n" CHECK_START),
               "a speed reads");
    stepped(1u);
    check_that(s_world.dialog.shown >= 3u, "a speed of 0 shows its characters at once");
    const unsigned int before = s_world.dialog.shown;
    stepped(4u);
    check_that(s_world.dialog.shown == (before + 2u), "a speed of 30 shows one character in two steps");
}

static const char s_menu_text[] = CHECK_HEAD "cutscene talk\n"
                                             "  text \"Well?\"\n"
                                             "  menu position left\n"
                                             "    choice \"Yes\"\n"
                                             "      global.a.add(1)\n"
                                             "    choice \"No\"\n"
                                             "      global.a.add(2)\n"
                                             "    choice \"Perhaps\"\n"
                                             "    cancel\n"
                                             "      global.a.add(3)\n"
                                             "  end\n"
                                             "  global.a.add(10)\n"
                                             "end\n" CHECK_START;

static void menus_checked(void)
{
    check_that(begun(s_menu_text), "a game with a menu reads");
    stepped(8u);
    check_that((s_world.dialog.menu != REDDO2D_NONE) && (s_world.dialog.text != REDDO2D_NONE) &&
                   (s_world.dialog.choices == 3u) && (s_world.dialog.chosen == 0u),
               "a text stays open for the menu after it, with no press between them");
    pressed("Down");
    pressed("Enter");
    check_that(value_is(12) && (s_world.cutscenes == 0u) && (s_world.dialog.text == REDDO2D_NONE),
               "the steps of the second choice run, and those of the others do not");
    (void)begun(s_menu_text);
    stepped(8u);
    pressed("Up");
    check_that(s_world.dialog.chosen == 2u, "the choices go round at the first one");
    pressed("Down");
    check_that(s_world.dialog.chosen == 0u, "and at the last one");
    pressed("Up");
    pressed("Space");
    check_that(value_is(10), "a choice with no step goes on after the menu");
    (void)begun(s_menu_text);
    stepped(8u);
    pressed("Escape");
    check_that(value_is(13), "a cancel has a branch of its own");
    check_that(
        begun(CHECK_HEAD "cutscene talk\n  menu\n    choice \"a\"\n      global.a.set(1)\n  end\nend\n" CHECK_START) &&
            (s_world.dialog.menu != REDDO2D_NONE) && (s_world.dialog.text == REDDO2D_NONE),
        "a menu opens with no text");
    pressed("Escape");
    check_that((s_world.dialog.menu != REDDO2D_NONE) && value_is(0), "a menu with no cancel stays");
    Reddo2dPads pads;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &pads, .val = 0, .bytes = EMBED_SIZEOF(pads));
    pads.pads[2].pressed = 1u << GAMEPAD_SOUTH;
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world, .pads = &pads);
    check_that(value_is(1), "the first button of any pad takes a choice");
}

static void numbers_checked(void)
{
    check_that(begun(CHECK_HEAD "cutscene talk\n  global.a.set(27)\n  input_number(global.a 3)\n"
                                "  global.a.add(1000)\nend\n" CHECK_START) &&
                   (s_world.dialog.input != REDDO2D_NONE) && (s_world.dialog.value == 27u),
               "a number begins at the value of its variable");
    pressed("Down");
    pressed("Right");
    pressed("Up");
    pressed("Left");
    pressed("Left");
    pressed("Up");
    check_that((s_world.dialog.value == 938u) && value_is(27), "each digit goes round by itself");
    pressed("Enter");
    check_that(value_is(1938), "the number goes into its variable");
}

static void turns_checked(void)
{
    check_that(begun(CHECK_HEAD "cutscene talk\n  text \"a\"\nend\n"
                                "cutscene later\n  text \"b\"\n  global.a.set(1)\nend\n"
                                "create cutscene.start(talk)\n"
                                "create cutscene.start(later)\n") &&
                   (s_world.cutscenes == 2u),
               "two cutscenes with a text begin");
    stepped(3u);
    pressed("Enter");
    check_that((s_world.cutscenes == 1u) && value_is(0), "the second text waits until the first one closes");
    stepped(3u);
    pressed("Enter");
    check_that(value_is(1) && (s_world.cutscenes == 0u), "and then it takes its own press");
    check_that(begun(CHECK_HEAD "object o\ninstance o 0 0\ncutscene talk o\n  text \"a\"\nend\n"
                                "create.o cutscene.start(talk)\n"
                                "create.o self.alarm.0.set(5)\nalarm.0.o self.destroy\n"),
               "an instance that talks begins");
    stepped(8u);
    check_that((s_world.cutscenes == 0u) && (s_world.dialog.text == REDDO2D_NONE), "a dialog closes with its run");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    marks_checked();
    refusals_checked();
    texts_checked();
    menus_checked();
    numbers_checked();
    turns_checked();
    return check_ended();
}
