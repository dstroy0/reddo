// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_js_test.c: the check of the JavaScript of RPG Maker as lines of a game. Each script gives its lines, and the
// lines with the codes of its format give the same bytes back. Without the codes the script has the format of MZ.
//
// A line that a person changed gives the script of the new line. A script with a part that the ruleset does not have
// gives no line at all
#include "../../../../../../includes/reddo/reddo2d/rpgmaker_js.h"
#include "../../../check/check.h"
#include "platform/platform.h"

static Reddo2dRpgmakerUsed s_used;
static PlatformText s_lines;
static PlatformText s_supp;
static PlatformText s_back;

static unsigned int length_of(const char *text)
{
    // a text of the check is a few hundred bytes
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 1u << 16u);
}

static const char *bytes_of(PlatformText *text)
{
    const char *const bytes = platform_text_bytes(text);
    return (bytes != EMBED_NULL) ? bytes : "";
}

static void text_begun(PlatformText *text)
{
    platform_text_ended(text);
    platform_text_begun(text, 1u << 20u, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = 1u << 16u) != 0;
}

// the script `script` as lines into s_lines and codes into s_supp: the answer
static unsigned int there(const char *script, unsigned int asks)
{
    text_begun(&s_lines);
    text_begun(&s_supp);
    return EMBED_CALL(reddo2d_rpgmaker_js.there, Reddo2dRpgmakerJsCfg, .text = script, .length = length_of(script),
                      .asks = asks, .map = 3u, .side = 48u, .text_out = &s_lines, .supp_out = &s_supp, .used = &s_used,
                      .owner = g_view_owner);
}

// whether the lines `lines` with the codes `supp` are the script `script`
static int back(const char *lines, const char *supp, unsigned int asks, const char *script)
{
    text_begun(&s_back);
    return (EMBED_CALL(reddo2d_rpgmaker_js.back, Reddo2dRpgmakerJsCfg, .text = lines, .length = length_of(lines),
                       .supp = supp, .supp_length = (supp != EMBED_NULL) ? length_of(supp) : 0u, .asks = asks,
                       .map = 3u, .side = 48u, .text_out = &s_back, .used = &s_used,
                       .owner = g_view_owner) == REDDO2D_READ) &&
           same(bytes_of(&s_back), script);
}

// whether the script `script` gives the lines `lines`, and comes back from them byte for byte
static int trips(const char *script, const char *lines, unsigned int asks)
{
    return (there(script, asks) == REDDO2D_READ) && same(bytes_of(&s_lines), lines) &&
           back(bytes_of(&s_lines), bytes_of(&s_supp), asks, script);
}

// a call, and the lines of a game that it gives on the map 3 with cells of 48 pixels
static const struct
{
    const char *script;
    const char *lines;
    unsigned int asks;
} s_calls[] = {
    {"$gameVariables.setValue(3, 5)", "global.v3.set(5)\n", 0u},
    {"$gameVariables.setValue(3,-2.5);", "global.v3.set(-2.5)\n", 0u},
    {"$gameVariables.setValue(1, $gameVariables.value(12));", "global.v1.set(global.v12)\n", 0u},
    {"$gameSwitches.setValue( 4 , true )", "global.s4.set(true)\n", 0u},
    {"$gameSwitches.setValue(4,false)", "global.s4.set(false)\n", 0u},
    {"this.wait(60);", "wait(60)\n", 0u},
    {"$gameSystem.saveBgm(); $gameSystem.replayBgm();", "music.keep\nmusic.resume\n", 0u},
    {"$gameScreen.startFadeOut(24)", "screen.fade_out(24)\n", 0u},
    {"$gameScreen.startFadeIn(24)", "screen.fade_in(24)\n", 0u},
    {"$gameScreen.startTint([-68, -68, 0, 68], 60);", "screen.tint(-68 -68 0 68 60)\n", 0u},
    {"$gameScreen.startFlash([255, 255,255,170], 8);", "screen.flash(ffffffaa 8)\n", 0u},
    {"$gameScreen.startShake(5, 6, 60)", "screen.shake(5 6 60)\n", 0u},
    {"$gameScreen.changeWeather('none', 0, 60)", "screen.weather(none 60)\n", 0u},
    {"$gameScreen.changeWeather('rain', 5, 60)", "screen.weather(rain 5 60)\n", 0u},
    {"$gameScreen.changeWeather('storm',9,0)", "screen.weather(storm 9 0)\n", 0u},
    {"$gameScreen.changeWeather('snow',9,0)", "screen.weather(snow 9 0)\n", 0u},
    {"$gameScreen.erasePicture(7)", "picture.7.erase\n", 0u},
    {"$gameScreen.rotatePicture(7, -5)", "picture.7.turn(2.5)\n", 0u},
    {"$gameScreen.tintPicture(7, [0,0,0,255], 30)", "picture.7.tint(0 0 0 255 30)\n", 0u},
    {"$gameMap.event(12).setDirection(4)", "m3.e12.facing.set(left)\n", 0u},
    {"$gamePlayer.setMoveSpeed(5)", "player.move_speed.set(6)\n", 0u},
    {"$gameMap.event(2).setOpacity(51)", "m3.e2.image_alpha.set(0.2)\n", 0u},
    {"$gamePlayer.setTransparent(true)", "player.visible.set(false)\n", 0u},
    {"$gamePlayer.setTransparent(false)", "player.visible.set(true)\n", 0u},
    {"$gameMap.event(2).setThrough(true)", "m3.e2.solid.set(false)\n", 0u},
    {"$gameMap.event(2).setThrough(false)", "m3.e2.solid.set(true)\n", 0u},
    {"$gameMap.event(2).setWalkAnime(true)", "m3.e2.walk_animation.set(true)\n", 0u},
    {"$gameMap.event(2).setStepAnime(false)", "m3.e2.step_animation.set(false)\n", 0u},
    {"$gameMap.event(2).setDirectionFix(true)", "m3.e2.direction_fix.set(true)\n", 0u},
    {"$gamePlayer.locate(2, 3)", "player.x.set(96)\nplayer.y.set(144)\n", 0u},
    {"$gamePlayer.turnRight90()", "player.turn(right_90)\n", 0u},
    {"$gamePlayer.turnLeft90()", "player.turn(left_90)\n", 0u},
    {"$gamePlayer.turn180()", "player.turn(backward)\n", 0u},
    {"$gamePlayer.turnRightOrLeft90()", "player.turn(either_90)\n", 0u},
    {"$gamePlayer.turnRandom()", "player.turn(random)\n", 0u},
    {"$gameMap.event(9).turnTowardPlayer()", "m3.e9.turn(toward player)\n", 0u},
    {"$gameMap.event(9).turnAwayFromPlayer()", "m3.e9.turn(away player)\n", 0u},
    {"$gameParty.gainGold(100)", "global.gold.add(100)\nif global.gold.below(0)\nglobal.gold.set(0)\nend\n", 0u},
    {"$gameParty.loseGold(100);",
     "global.operand.set(100)\nglobal.operand.multiply(-1)\nglobal.gold.add(global.operand)\nif global.gold.below(0)\n"
     "global.gold.set(0)\nend\n",
     0u},
    {"$gameParty.gainItem($dataItems[7], 2)",
     "global.items[7].held.add(2)\nif global.items[7].held.below(0)\nglobal.items[7].held.set(0)\nend\n", 0u},
    {"$gameParty.loseItem($dataArmors[7],2)",
     "global.operand.set(2)\nglobal.operand.multiply(-1)\nglobal.armors[7].held.add(global.operand)\nif "
     "global.armors[7].held.below(0)\n"
     "global.armors[7].held.set(0)\nend\n",
     0u},
    {"$gameParty.addActor(4)", "if global.party.not_contains(4)\nglobal.party.push(4)\nend\n", 0u},
    {"$gameParty.removeActor(4)", "global.party.remove(4)\n", 0u},
    {"$gameParty.size() > 1", "if global.party.length.above(1)\n", 1u},
    {"$gameTimer.start(600)", "global.timer.set(600)\nglobal.timer_runs.set(1)\n", 0u},
    {"$gameTimer.stop()", "global.timer_runs.set(0)\n", 0u},
    {"$gameTimer.isWorking()", "if global.timer_runs.equal(1)\n", 1u},
    {"$gameParty.gold() >= 50", "if global.gold.at_least(50)\n", 1u},
    {"$gameParty.hasItem($dataWeapons[3])", "if global.weapons[3].held.above(0)\n", 1u},
    {"$gameSwitches.value(2)", "if global.s2.equal(true)\n", 1u},
    {"! $gameSwitches.value(2)", "if global.s2.equal(false)\n", 1u},
    {"$gameVariables.value(3) === 4", "if global.v3.equal(4)\n", 1u},
    {"$gameVariables.value(3) !== 4", "if global.v3.not_equal(4)\n", 1u},
    {"$gameVariables.value(3) >= -4", "if global.v3.at_least(-4)\n", 1u},
    {"$gameVariables.value(3)<=4", "if global.v3.at_most(4)\n", 1u},
    {"$gameVariables.value(3) > 4", "if global.v3.above(4)\n", 1u},
    {"$gameVariables.value(3) <  4", "if global.v3.below(4)\n", 1u},
};

static void calls_checked(void)
{
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_calls) / EMBED_SIZEOF(s_calls[0])); at += 1u)
    {
        check_that(trips(s_calls[at].script, s_calls[at].lines, s_calls[at].asks), s_calls[at].script);
    }
}

static void codes_checked(void)
{
    check_that(trips("$gameVariables.setValue(1, 2);\nthis.wait(5);", "global.v1.set(2)\nwait(5)\n", 0u) &&
                   same(bytes_of(&s_supp), ""),
               "a script in the format of MZ has no code");
    check_that(trips("$gameVariables.setValue(1,2);\nthis.wait(5)", "global.v1.set(2)\nwait(5)\n", 0u) &&
                   same(bytes_of(&s_supp), "blank 26 none 0\nblank 40 none 0\n"),
               "a blank and a semicolon that the author leaves out are a code each");
    check_that(
        trips("  $gameVariables.setValue(\t1,  2 ) ;;\n\n\t this.wait(5)\r\n", "global.v1.set(2)\nwait(5)\n", 0u) &&
            same(bytes_of(&s_supp), "blank 0 space 2\nblank 24 tab 1\nblank 26 space 2\nblank 27 space 1\n"
                                    "blank 28 space 1\nblank 28 semicolon 2\nblank 28 line 2\nblank 28 tab 1\n"
                                    "blank 28 space 1\nblank 40 return 1\nblank 40 line 1\n"),
        "each other format is a code with its place, its token, and the length of its run");
    check_that(back("global.v1.set(2)\nwait(5)\n", EMBED_NULL, 0u, "$gameVariables.setValue(1, 2);\nthis.wait(5);"),
               "with no codes the script has the format of MZ");
    check_that(there("$gameVariables.setValue(1,2)", 0u) == REDDO2D_READ, "a script with no blank reads");
    check_that(back("global.v1.set(7)\n", bytes_of(&s_supp), 0u, "$gameVariables.setValue(1,7)"),
               "a line that a person changed gives its new script, in the format of the author");
    check_that(there("$gameVariables.setValue(1,  2)", 0u) == REDDO2D_READ, "a script with two blanks reads");
    check_that(back("global.v100.set(7)\n", bytes_of(&s_supp), 0u, "$gameVariables.setValue(100,7);"),
               "a longer line has the blanks at other places, and never one inside a number");
}

// whether the script `script` gives the lines `lines` and the `.supp` `supp`, and comes back from both byte for byte
static int parts(const char *script, const char *lines, const char *supp)
{
    return trips(script, lines, 0u) && same(bytes_of(&s_supp), supp);
}

static void statements_checked(void)
{
    check_that(parts("var varId = 3;\n$gameSwitches.setValue(1, true);\nvar current = $gameVariables.value(varId);\n"
                     "$gameVariables.setValue(varId, current | (1 << 2));",
                     "global.s1.set(true)\n",
                     "statement 1 \"var varId = 3;\"\nstatement 3 \"var current = $gameVariables.value(varId);\"\n"
                     "statement 4 \"$gameVariables.setValue(varId, current | (1 << 2));\"\n"),
               "a statement that is no call is in the `.supp` with its line, and a call beside it is an action");
    check_that(parts("// a note, isn't it\nthis.wait(5);", "wait(5)\n", "statement 1 \"// a note, isn't it\"\n"),
               "a comment is in the `.supp`");
    check_that(parts("if (a) {\n  this.wait(5);\n} else {\n  b();\n}\nthis.wait(6);", "wait(6)\n",
                     "statement 1 \"if (a) {\"\nstatement 2 \"  this.wait(5);\"\nstatement 3 \"} else {\"\n"
                     "statement 4 \"  b();\"\nstatement 5 \"}\"\n"),
               "a call inside of a block stays with its block");
    check_that(parts("if (a)\n  this.wait(5);\nelse\n  this.wait(7);\nthis.wait(6);", "wait(6)\n",
                     "statement 1 \"if (a)\"\nstatement 2 \"  this.wait(5);\"\nstatement 3 \"else\"\n"
                     "statement 4 \"  this.wait(7);\"\n"),
               "a call on the line after an `if` with no braces stays with it");
    check_that(
        parts("if (a) return;\nthis.wait(6);", "", "statement 1 \"if (a) return;\"\nstatement 2 \"this.wait(6);\"\n"),
        "a call after a statement that can end the script is no action");
    check_that(parts("$gameVariables.setValue(01, 2);\nthis.wait(5);", "wait(5)\n",
                     "statement 1 \"$gameVariables.setValue(01, 2);\"\n") ||
                   parts("$gameVariables.setValue(01, 2);\nthis.wait(5);", "",
                         "statement 1 \"$gameVariables.setValue(01, 2);\"\nstatement 2 \"this.wait(5);\"\n"),
               "a number with a form of its own comes back as it is");
    check_that(trips("\n\nthis.wait(5)\n\n  x = `a\nb`;\t\n", "wait(5)\n", 0u),
               "empty lines are a part of the format, and a text over two lines is one statement");
    check_that(parts("x = &quot;a; b&quot;;", "", "statement 1 \"x = &quot;a; b&quot;;\"\n"),
               "a quote inside of a statement is an entity");
    check_that(parts("this.wait(1);\ny();\nthis.wait(2);\nz();", "wait(1)\nwait(2)\n",
                     "statement 2 \"y();\"\nstatement 4 \"z();\"\n"),
               "the statements and the calls keep their order");
    check_that((there("$gameSwitches.value(2) && a", 1u) == REDDO2D_READ) && same(bytes_of(&s_lines), "") &&
                   back("", bytes_of(&s_supp), 1u, "$gameSwitches.value(2) && a"),
               "a question that the ruleset does not have is in the `.supp`");
}

static void refusals_checked(void)
{
    check_that(there("x = \"a\"", 0u) == REDDO2D_UNKNOWN, "a quote that is no entity is a refusal");
    check_that(!back("door.open\n", EMBED_NULL, 0u, ""), "a line that no call gives does not go back");
    check_that(!back("wait(5)\n", "blank 9 space 1\nblank 4 space 1\n", 0u, ""), "codes that go back are a refusal");
    check_that(!back("wait(5)\n", "blank 1 comma 1\n", 0u, ""), "a code of another token is a refusal");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    calls_checked();
    codes_checked();
    statements_checked();
    refusals_checked();
    platform_text_ended(&s_lines);
    platform_text_ended(&s_supp);
    platform_text_ended(&s_back);
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell goes back");
    return check_ended();
}
