// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_event_test.c: the check of the events of RPG Maker as lines of a game. Each map of the check is a JSON file
// as RPG Maker writes one. Its text of reddo goes through the ruleset of the events, and the lines are a game that
// reads.
//
// Some of the games then play. The button starts an event, a switch changes its page, and a random number stays inside
// its range. Last, a thing with no line gives a note.
//
// With words, the check reads files of a project: `<common events> <map>...`, where `-` is no file of common events.
// Each map goes with those common events through the ruleset, and its lines must be a game that reads. With `=` in the
// place of the common events, the check prints the lines too
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/rpgmaker_event.h"
#include "../../../../../../includes/reddo/reddo2d/world.h"
#include "../../../check/check.h"
#include "platform/platform.h"

#define CHECK_SIDE 48u

static double s_cell[1u << 22u];
static Reddo2dGame s_game;
static Reddo2dWorld s_world;
static Reddo2dRpgmakerUsed s_used;
static PlatformText s_text;
static PlatformText s_lines;
static PlatformText s_notes;
static PlatformText s_supp;
static PlatformText s_whole;
static unsigned int s_line;

static unsigned int length_of(const char *text)
{
    // a text of the check is a few kilobytes
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 1u << 24u);
}

static const char *bytes_of(PlatformText *text)
{
    const char *const bytes = platform_text_bytes(text);
    return (bytes != EMBED_NULL) ? bytes : "";
}

static void text_begun(PlatformText *text)
{
    platform_text_ended(text);
    platform_text_begun(text, REDDO2D_FILE_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
}

// whether the lines of the events have `part`
static int lines_have(const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = bytes_of(&s_lines), .cap = 1u << 24u, .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part) + 1u) != 0;
}

static int notes_have(const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = bytes_of(&s_notes), .cap = 1u << 24u, .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part) + 1u) != 0;
}

// The JSON `json` of the map 1 as lines into s_lines, with its notes: the answer
static unsigned int lines_of(const char *json)
{
    unsigned int root = 0u;
    text_begun(&s_text);
    text_begun(&s_lines);
    text_begun(&s_notes);
    text_begun(&s_supp);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &s_used, .val = 0, .bytes = EMBED_SIZEOF(s_used));
    unsigned int answer = EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = json,
                                     .length = length_of(json), .program = REDDO2D_JSON_RPGMAKER, .text_out = &s_text,
                                     .owner = g_view_owner, .root_out = &root, .line_out = &s_line);
    const char *const text = bytes_of(&s_text);
    answer = (answer == REDDO2D_READ)
                 ? EMBED_CALL(reddo2d_rpgmaker_event.converted, Reddo2dRpgmakerEventCfg, .text = text,
                              .length = length_of(text), .map = 1u, .side = CHECK_SIDE, .currency = "G",
                              .text_out = &s_lines, .notes_out = &s_notes, .supp_out = &s_supp, .used = &s_used,
                              .owner = g_view_owner, .line_out = &s_line)
                 : answer;
    (void)platform_text_bytes(&s_lines);
    return answer;
}

// The classes and the actors of the check. The class 1 has 400 plus 50 times the level as its hit points, and it learns
// the skill 8 at the level 1 and the skill 9 at the level 3. The class 2 has 100 at each level
static const char *s_classes;
static const char *s_actors;
// The files of the things of the check, in the order of their bits. The weapon 2 gives 50 points, and the weapon 3
// gives 20 and a rate of 1.1. The weapon 4 keeps the state 5 away and gives the skill 30. The armor 7 goes on the
// second place. The state 6 is a restriction, and it takes the state 8 away
static const char *const s_things[REDDO2D_RPGMAKER_FILES] = {
    "[\nnull,\nnull,\n{\"id\":7,\"name\":\"Herb\",\"price\":20,\"effects\":[{\"code\":11,\"dataId\":0,"
    "\"value1\":0.5,\"value2\":10}]}\n]",
    "[\nnull,\n{\"id\":2,\"name\":\"Sword\",\"etypeId\":1,\"wtypeId\":1,\"params\":[50,0,10,0,0,0,0,0],\"traits\":[]},"
    "\n"
    "{\"id\":3,\"name\":\"Axe\",\"etypeId\":1,\"wtypeId\":1,\"params\":[20,0,0,0,0,0,0,0],\"traits\":[{\"code\":21,"
    "\"dataId\":0,\"value\":1.1}]},\n{\"id\":4,\"name\":\"Ward\",\"etypeId\":1,\"wtypeId\":1,"
    "\"params\":[0,0,0,0,0,0,0,0],\"traits\":[{\"code\":14,\"dataId\":5,\"value\":1},{\"code\":43,\"dataId\":30,"
    "\"value\":1}]}\n]",
    "[\nnull,\n{\"id\":7,\"name\":\"Shield\",\"etypeId\":2,\"atypeId\":1,\"params\":[0,0,0,5,0,0,0,0],\"traits\":[]}"
    "\n]",
    "[\nnull,\n{\"id\":1,\"name\":\"Down\",\"restriction\":4,\"traits\":[]},\n{\"id\":5,\"name\":\"Poison\","
    "\"restriction\":0,\"traits\":[]},\n{\"id\":6,\"name\":\"Sleep\",\"restriction\":4,\"traits\":[]},\n"
    "{\"id\":7,\"name\":\"Blind\",\"restriction\":0,\"traits\":[]},\n{\"id\":8,\"name\":\"Guard\",\"restriction\":0,"
    "\"removeByRestriction\":true,\"traits\":[{\"code\":21,\"dataId\":0,\"value\":2}]}\n]"};

// the JSON `json` as the arrays of a game onto s_whole, by `call`: the answer
static unsigned int array_lines(const char *json, unsigned int (*call)(const Reddo2dRpgmakerEventCfg *args),
                                const char *name)
{
    unsigned int root = 0u;
    text_begun(&s_text);
    const unsigned int answer =
        EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = json, .length = length_of(json),
                   .program = REDDO2D_JSON_RPGMAKER, .text_out = &s_text, .owner = g_view_owner, .root_out = &root,
                   .line_out = &s_line);
    const char *const text = bytes_of(&s_text);
    return (answer == REDDO2D_READ)
               ? EMBED_CALL(call, Reddo2dRpgmakerEventCfg, .text = text, .length = length_of(text), .map = 1u,
                            .side = CHECK_SIDE, .name = name, .text_out = &s_whole, .notes_out = &s_notes,
                            .used = &s_used, .owner = g_view_owner, .line_out = &s_line)
               : answer;
}

// The lines of the events as a whole game into s_game: the answer. A game with no map has cells of 16 pixels, and thus
// the event stands in the cell next to the player
static unsigned int game_of(void)
{
    static const char head[] = "game rpg\nview 816 624\nspeed 60\nfont a.pen 16\natlas chars chars.atlas\n"
                               "atlas faces faces.atlas\natlas tiles tiles.atlas\natlas pictures pictures.atlas\nmap "
                               "map1 a.map\nmap map2 b.map\n"
                               "global busy 0\nglobal never 0\nglobal before 0\nglobal operand 0\n"
                               "object player solid true persistent true\nobject nobody\n";
    Reddo2dGameCounts counts;
    text_begun(&s_whole);
    mmgr_line_put(&s_whole.line, head);
    EMBED_CALL(reddo2d_rpgmaker_event.globals_put, Reddo2dRpgmakerEventCfg, .map = 1u, .party = "1 2", .used = &s_used,
               .text_out = &s_whole);
    if ((s_used.actors != 0u) &&
        ((array_lines(s_classes, reddo2d_rpgmaker_event.classes, EMBED_NULL) != REDDO2D_READ) ||
         (array_lines(s_actors, reddo2d_rpgmaker_event.actors, EMBED_NULL) != REDDO2D_READ)))
    {
        return REDDO2D_NO_CELL;
    }
    for (unsigned int file = 0u; file < REDDO2D_RPGMAKER_FILES; file += 1u)
    {
        if ((((s_used.files >> file) & 1u) != 0u) &&
            (array_lines(s_things[file], reddo2d_rpgmaker_event.things, reddo2d_rpgmaker_files[file]) != REDDO2D_READ))
        {
            return REDDO2D_NO_CELL;
        }
    }
    mmgr_line_put(&s_whole.line, bytes_of(&s_lines));
    mmgr_line_put(&s_whole.line, "instance player 0 0\ninstance m1.e1 16 0\nkey.Z.pressed player.interact\n"
                                 "key.Right.down global.busy.equal(0) player.move(right)\n");
    const char *const text = bytes_of(&s_whole);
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

// the line of a refusal of the game said, for the reader of the check
static void refusal_said(void)
{
    const char *at = bytes_of(&s_whole);
    for (unsigned int line = 1u; line < s_line; line += 1u)
    {
        const char *const end = EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = at, .cap = 1u << 24u, .byte = '\n');
        at = (end != EMBED_NULL) ? (end + 1) : at;
    }
    (void)platform_line_out_put("    ", 4ULL);
    (void)platform_line_out_put(at,
                                EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = at, .cap = 400u, .other = "\n"));
    (void)platform_line_out_put("\n", 1ULL);
}

// whether the JSON `json` gives a game that reads and begins
static int plays(const char *json)
{
    const int read = (lines_of(json) == REDDO2D_READ) && (game_of() == REDDO2D_READ);
    if (!read)
    {
        refusal_said();
    }
    return read &&
           (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_world, .game = &s_game) == REDDO2D_READ);
}

static void stepped(unsigned int steps)
{
    for (unsigned int at = 0u; at < steps; at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
}

static void pressed(const char *key)
{
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = key, .down = 1u);
    stepped(1u);
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_world, .name = key, .down = 0u);
}

// the value of the global variable `name` as a whole number
static int global_of(const char *name)
{
    for (unsigned int at = 0u; at < s_game.count.globals; at += 1u)
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_game.globals[at].name, .other = name,
                       .cap = REDDO2D_CHAIN_BYTES))
        {
            // a value of the check is a small number
            return (int)(reddo2d_number_fixed(s_world.global[at]) / 65536);
        }
    }
    return -1;
}

// a map with one event, whose pages are `PAGES`
#define CHECK_MAP(pages_)                                                                                              \
    "{\n\"autoplayBgm\":false,\"displayName\":\"\",\"height\":2,\"note\":\"\",\"scrollType\":0,\"tilesetId\":1,"       \
    "\"width\":4,\n\"data\":[0,0,0,0,0,0,0,0],\n\"events\":[\nnull,\n{\"id\":1,\"name\":\"EV001\",\"note\":\"\","      \
    "\"pages\":[" pages_ "],\"x\":1,\"y\":0}\n]\n}"
#define CHECK_CONDITIONS(more_)                                                                                        \
    "{\"actorId\":1,\"actorValid\":false,\"itemId\":1,\"itemValid\":false,\"selfSwitchCh\":\"A\","                     \
    "\"selfSwitchValid\":false,\"switch1Id\":1,\"switch1Valid\":false,\"switch2Id\":1,\"switch2Valid\":false,"         \
    "\"variableId\":1,\"variableValid\":false,\"variableValue\":0" more_ "}"
// a page that the button starts, with the commands `list_`
#define CHECK_PAGE(conditions_, list_, trigger_)                                                                       \
    "{\"conditions\":" conditions_ ",\"directionFix\":false,\"image\":{\"tileId\":0,\"characterName\":\"\","           \
    "\"direction\":2,\"pattern\":1,\"characterIndex\":0},\"list\":[" list_                                             \
    "{\"code\":0,\"indent\":0,\"parameters\":[]}],\"moveFrequency\":3,\"moveRoute\":{\"list\":[{\"code\":0,"           \
    "\"parameters\":[]}],\"repeat\":true,\"skippable\":false,\"wait\":false},\"moveSpeed\":3,\"moveType\":0,"          \
    "\"priorityType\":1,\"stepAnime\":false,\"through\":false,\"trigger\":" trigger_ ",\"walkAnime\":true}"
#define CHECK_COMMAND(code_, parameters_) "{\"code\":" code_ ",\"indent\":0,\"parameters\":[" parameters_ "]},"
#define CHECK_DONE(list_) CHECK_MAP(CHECK_PAGE(CHECK_CONDITIONS(""), list_, "0"))

static void flow_checked(void)
{
    check_that(plays(CHECK_DONE(CHECK_COMMAND("121", "3,5,0") CHECK_COMMAND("122", "7,7,0,0,12") CHECK_COMMAND(
                   "122", "7,7,2,0,-3") CHECK_COMMAND("122", "8,8,0,1,7") CHECK_COMMAND("122", "8,8,4,0,4"))),
               "a map with switches and variables is a game");
    pressed("Right");
    stepped(40u);
    pressed("Z");
    stepped(4u);
    check_that((global_of("s3") == 1) && (global_of("s4") == 1) && (global_of("s5") == 1),
               "Control Switches turns on each switch of its range");
    check_that((global_of("v7") == 15) && (global_of("v8") == 3),
               "Control Variables takes a number away, and a division goes down to a whole number");
    check_that(global_of("busy") == 0, "the event ends, and the next one can start");
    check_that(plays(CHECK_DONE(
                   CHECK_COMMAND("122", "1,1,0,0,5") CHECK_COMMAND("111", "1,1,0,5,1") CHECK_COMMAND("122", "2,2,0,0,1")
                       CHECK_COMMAND("411", "") CHECK_COMMAND("122", "2,2,0,0,2") CHECK_COMMAND("412", "")
                           CHECK_COMMAND("112", "") CHECK_COMMAND("122", "3,3,1,0,1") CHECK_COMMAND("111", "1,3,0,4,0")
                               CHECK_COMMAND("113", "") CHECK_COMMAND("412", "") CHECK_COMMAND("413", "")
                                   CHECK_COMMAND("115", "") CHECK_COMMAND("122", "2,2,0,0,9"))),
               "a map with a branch and a loop is a game");
    pressed("Right");
    stepped(40u);
    pressed("Z");
    stepped(4u);
    check_that((global_of("v2") == 1) && (global_of("v3") == 4),
               "a branch takes its side, a loop breaks, and nothing runs after the end of the event");
}

static void pages_checked(void)
{
    check_that(plays(CHECK_MAP(CHECK_PAGE(
                   CHECK_CONDITIONS(""), CHECK_COMMAND("123", "\"A\",0"),
                   "0") ","
                        "{\"conditions\":{\"actorId\":1,\"actorValid\":false,\"itemId\":1,\"itemValid\":false,"
                        "\"selfSwitchCh\":\"A\",\"selfSwitchValid\":true,\"switch1Id\":1,\"switch1Valid\":false,"
                        "\"switch2Id\":1,\"switch2Valid\":false,\"variableId\":1,\"variableValid\":false,"
                        "\"variableValue\":0},\"directionFix\":false,\"image\":{\"tileId\":0,\"characterName\":"
                        "\"!Chest\",\"direction\":8,\"pattern\":1,\"characterIndex\":3},\"list\":["
                        "{\"code\":0,\"indent\":0,\"parameters\":[]}],\"moveFrequency\":3,\"moveRoute\":{"
                        "\"list\":[{\"code\":0,\"parameters\":[]}],\"repeat\":true,\"skippable\":false,"
                        "\"wait\":false},\"moveSpeed\":3,\"moveType\":0,\"priorityType\":0,\"stepAnime\":false,"
                        "\"through\":false,\"trigger\":0,\"walkAnime\":true}")),
               "an event with two pages is a game");
    check_that(lines_have("self.sprite_index.set(chars._21Chest_3.down)"), "a page shows its character");
    stepped(2u);
    const int solid = (s_world.flags[1] & REDDO2D_SOLID) != 0u;
    pressed("Right");
    stepped(40u);
    pressed("Z");
    stepped(4u);
    check_that(solid && (global_of("m1_e1_A") == 1) && ((s_world.flags[1] & REDDO2D_SOLID) == 0u) &&
                   (s_world.walk[REDDO2D_WALK_FACING][1] == REDDO2D_WAY_UP),
               "a self switch changes the page, and the event takes what the new page has");
}

static void texts_checked(void)
{
    check_that(plays(CHECK_DONE(CHECK_COMMAND("101", "\"Actor1\",2,1,0,\"Reid\"") CHECK_COMMAND(
                   "401", "\"Say \\\"hi\\\" [now]\"") CHECK_COMMAND("401", "\"You have \\\\V[7].\\\\.\\\\C[2]\"")
                                    CHECK_COMMAND("102", "[\"Yes\",\"No\"],1,0,2,0") CHECK_COMMAND("402", "0,\"Yes\"")
                                        CHECK_COMMAND("121", "1,1,0") CHECK_COMMAND("402", "1,\"No\"")
                                            CHECK_COMMAND("121", "2,2,0") CHECK_COMMAND("404", ""))),
               "a message with a choice is a game");
    check_that(lines_have("text \"Say &quot;hi&quot; [[now]\" \"You have [global.v7].{w=0.25}\" name \"Reid\" position "
                          "top background dim face faces.Actor1_2"),
               "a message has its lines, its marks, its name, its place and its face");
    check_that(lines_have("menu position right") && lines_have("choice \"Yes\"") &&
                   lines_have("cancel\ngoto m1_e1_p1_c"),
               "a choice has its branches, and a cancel goes to the one that the command names");
    check_that(notes_have("color_of_a_text"), "a color of a text has a note");
    check_that(plays(CHECK_DONE(CHECK_COMMAND("101", "\"\",0,0,2,\"\"")
                                    CHECK_COMMAND("401", "\"\\\\C[#7799CC]a\\\\C[0]b\""))) &&
                   lines_have("text \"{color=#7799CC}a{/color}b\""),
               "a color of a text is the color of a game, and the color 0 ends it");
    check_that(plays(CHECK_DONE(CHECK_COMMAND("102", "[\"Yes\",\"No\"],2") CHECK_COMMAND("402", "0,\"Yes\"")
                                    CHECK_COMMAND("402", "1,\"No\"") CHECK_COMMAND("404", ""))),
               "a menu whose cancel is past its last choice is a game");
    check_that(lines_have("menu position right\nchoice \"Yes\"\nchoice \"No\"\ncancel\nend\n"),
               "such a cancel takes no choice, and a menu with no place goes to the right");
    check_that(plays(CHECK_DONE(CHECK_COMMAND("102", "[\"Yes\"],-2,0,1,0") CHECK_COMMAND("402", "0,\"Yes\"")
                                    CHECK_COMMAND("403", "") CHECK_COMMAND("121", "1,1,0") CHECK_COMMAND("404", ""))) &&
                   lines_have("choice \"Yes\"\ncancel\nglobal.s1.set(true)\nend\n"),
               "a cancel with its own commands comes once");
    check_that(plays(CHECK_DONE(CHECK_COMMAND("102", "[\"Yes\"],-1,0,1,0") CHECK_COMMAND("402", "0,\"Yes\"")
                                    CHECK_COMMAND("404", ""))) &&
                   lines_have("choice \"Yes\"\nend\n"),
               "a menu that takes no cancel has none");
}

static void screens_checked(void)
{
    check_that(plays(CHECK_DONE(
                   CHECK_COMMAND("223", "[-68,-68,0,68],60,true") CHECK_COMMAND("224", "[255,255,255,170],8,false")
                       CHECK_COMMAND("225", "5,5,60,false") CHECK_COMMAND("236", "\"rain\",5,60,false") CHECK_COMMAND(
                           "236", "\"none\",5,60,false") CHECK_COMMAND("231", "1,\"Castle\",1,0,408,312,50,100,255,1")
                           CHECK_COMMAND("232", "1,\"\",1,0,0,0,100,100,0,0,30,true,2") CHECK_COMMAND("235", "1")
                               CHECK_COMMAND("241", "{\"name\":\"Theme 1\",\"volume\":90,\"pitch\":150,\"pan\":-50}")
                                   CHECK_COMMAND("242", "3") CHECK_COMMAND(
                                       "250", "{\"name\":\"Bell3\",\"volume\":45,\"pitch\":100,\"pan\":0}")
                                       CHECK_COMMAND("201", "0,2,5,6,8,0"))),
               "a map with the screen, a picture, sounds and a transfer is a game");
    check_that(lines_have("screen.tint(-68 -68 0 68 60)\nwait(60)") && lines_have("screen.flash(ffffffaa 8)") &&
                   lines_have("screen.weather(rain 5 60)") && lines_have("screen.weather(none 60)"),
               "the screen has the numbers of the commands");
    check_that(lines_have("picture.1.show(pictures.Castle 408 312)\npicture.1.origin(center)\npicture.1.scale(0.5 1)\n"
                          "picture.1.fade(1)\npicture.1.blend(additive)") &&
                   lines_have("picture.1.move(0 0 30 ease_out)"),
               "a picture has its place, its scale and its blend");
    check_that(lines_have("music.play(bgm_Theme_201 0.9 1.5 -0.5)") && lines_have("music.stop(s 3)") &&
                   lines_have("audio_play_sound(se_Bell3 0.45 1 0)"),
               "a sound has its volume, its pitch and its side");
    check_that(lines_have("player.x.set(240)\nplayer.y.set(288)\nplayer.facing.set(up)\nroom.goto(map2)"),
               "a transfer puts the player at its cell of the other map");
}

static void routes_checked(void)
{
    check_that(plays(CHECK_DONE(CHECK_COMMAND(
                   "205", "-1,{\"list\":[{\"code\":4},{\"code\":14,\"parameters\":[1,0]},{\"code\":15,"
                          "\"parameters\":[30]},{\"code\":29,\"parameters\":[5]},{\"code\":0}],"
                          "\"repeat\":false,\"skippable\":true,\"wait\":true}") CHECK_COMMAND("505", "{\"code\":4}")
                                    CHECK_COMMAND("205", "0,{\"list\":[{\"code\":1},{\"code\":0}],\"repeat\":false,"
                                                         "\"skippable\":false,\"wait\":false}"))),
               "a map with two routes is a game");
    check_that(lines_have("player.move(up skip)\nplayer.jump(1 0)\nwait(30)\nplayer.move_speed.set(6)"),
               "a route of the player has its steps at their place");
    check_that(lines_have("cutscene.start(m1_e1_p1_r1)") && lines_have("cutscene m1_e1_p1_r1\nm1.e1.move(down)\nend"),
               "a route with no wait runs beside its event");
}

static void scripts_checked(void)
{
    check_that(
        plays(CHECK_DONE(CHECK_COMMAND("121", "1,1,0") CHECK_COMMAND("355", "\"$gameVariables.setValue(1, -2);\"")
                             CHECK_COMMAND("655", "\"$gameSwitches.setValue(4,true); this.wait(20);\""))) &&
            lines_have("global.v1.set(-2)\nglobal.s4.set(true)\nwait(20)\nend\n") && (s_used.errs == 0u) &&
            (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = bytes_of(&s_supp),
                        .other = "script m1_e1_p1 2\nblank 54 none 0\nblank 59 semicolon 1\nblank 59 space 1\n",
                        .cap = 1u << 16u) != 0),
        "a script is lines of a game, and the format of its author is in the `.supp`");
    check_that(plays(CHECK_DONE(CHECK_COMMAND("101", "\"\",0,0,2,\"\"")
                                    CHECK_COMMAND("401", "\"a\\\\\\\\b {c} \\\\v[3]\\\\!\\\\QQ[1]\""))) &&
                   lines_have("text \"a\\b {{c} [global.v3]{w}\"") && notes_have("mark_of_a_text"),
               "a text has each of its marks by its pattern, and one with no pattern has a note");
}

static void calls_checked(void)
{
    check_that(
        plays(CHECK_DONE(
            CHECK_COMMAND("355", "\"$gameMap.event(1).setDirection(4); $gamePlayer.setOpacity(51);\"")
                CHECK_COMMAND("655", "\"$gamePlayer.locate(2, 3); $gameScreen.startTint([-68, 0,0,68], 60)\"")
                    CHECK_COMMAND("655", "\"$gameScreen.changeWeather('rain', 5, 60);\""))) &&
            lines_have("m1.e1.facing.set(left)\nplayer.image_alpha.set(0.2)\nplayer.x.set(96)\nplayer.y.set(144)\n"
                       "screen.tint(-68 0 0 68 60)\nscreen.weather(rain 5 60)\n") &&
            (s_used.errs == 0u),
        "the calls of the script reference are lines of a game, for the player and for an event");
    check_that(plays(CHECK_DONE(CHECK_COMMAND("111", "12,\"$gameVariables.value(3) >= -2\"") CHECK_COMMAND("412", "")
                                    CHECK_COMMAND("111", "12,\"!$gameSwitches.value(2)\"") CHECK_COMMAND("412", ""))) &&
                   lines_have("if global.v3.at_least(-2)\nend\nif global.s2.equal(false)\nend\n") &&
                   (s_used.errs == 0u),
               "a question of a script is a condition");
    check_that(
        plays(CHECK_DONE(CHECK_COMMAND("111", "12,\"$gameVariables.value(3) > 2 || x\"") CHECK_COMMAND("412", ""))) &&
            lines_have("if global.never.equal(true)\nend\n") && (s_used.errs == 0u) &&
            (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = bytes_of(&s_supp),
                        .other = "script m1_e1_p1 1\nstatement 1 \"$gameVariables.value(3) > 2 || x\"\n",
                        .cap = 1u << 16u) != 0),
        "a question with no record is in the `.supp`, and its branch goes to its `else`");
    check_that(plays(CHECK_DONE(CHECK_COMMAND("356", "\"add_event 9  6\"") CHECK_COMMAND(
                   "357", "\"Third/SRPG_core_MZ\",\"StartEnd\",\"Start it\",{\"key\":\"start\",\"at\":\"2\"}"))) &&
                   lines_have("plugin \"add_event\" \"9\" \"\" \"6\"\n") &&
                   lines_have("plugin \"StartEnd\" \"key\" \"start\" \"at\" \"2\" of \"Third/SRPG_core_MZ\" title "
                              "\"Start it\"\n") &&
                   (s_used.errs == 0u),
               "a command of a plugin is a step of the game with each of its parts, in the form of MV and of MZ");
}

static void party_checked(void)
{
    check_that(plays(CHECK_DONE(CHECK_COMMAND("125", "0,0,200") CHECK_COMMAND("125", "1,0,50") CHECK_COMMAND(
                   "126", "7,0,0,150") CHECK_COMMAND("127", "2,0,0,1,false") CHECK_COMMAND("127", "2,1,0,5,false")
                                    CHECK_COMMAND("122", "1,1,0,3,7,2") CHECK_COMMAND("122", "2,2,0,3,0,7")
                                        CHECK_COMMAND("111", "7,150,0") CHECK_COMMAND("122", "3,3,0,0,1")
                                            CHECK_COMMAND("412", "") CHECK_COMMAND("111", "9,2,false")
                                                CHECK_COMMAND("122", "3,3,0,0,9") CHECK_COMMAND("412", ""))),
               "a map with gold and things is a game");
    pressed("Right");
    stepped(40u);
    pressed("Z");
    stepped(4u);
    check_that((global_of("gold") == 150) && (global_of("v1") == 150),
               "the gold goes up and down, and a variable takes it");
    check_that((global_of("v2") == 150), "a count of a thing has no highest number");
    check_that((global_of("v3") == 1), "a count does not go below 0, and a branch asks for both");
    check_that(s_used.errs == 0u, "the gold and the things lose nothing");
}

static void members_checked(void)
{
    check_that(plays(CHECK_DONE(CHECK_COMMAND("129", "4,0,false") CHECK_COMMAND("129", "4,0,false") CHECK_COMMAND(
                   "122", "1,1,0,3,7,1") CHECK_COMMAND("129", "1,1,false") CHECK_COMMAND("122", "2,2,0,3,7,1")
                                    CHECK_COMMAND("111", "4,4,0") CHECK_COMMAND("122", "3,3,0,0,1")
                                        CHECK_COMMAND("412", "") CHECK_COMMAND("111", "4,1,0")
                                            CHECK_COMMAND("122", "4,4,0,0,1") CHECK_COMMAND("412", ""))),
               "a map with a party is a game");
    pressed("Right");
    stepped(40u);
    pressed("Z");
    stepped(4u);
    check_that((global_of("v1") == 3) && (global_of("v2") == 2),
               "the party has each actor once, and a remove takes one out");
    check_that((global_of("v3") == 1) && (global_of("v4") == 0), "a branch asks whether an actor is in the party");
    check_that(s_used.errs == 0u, "the party loses nothing");
}

// the curve of a parameter with `least` at the level 0 and `step` more at each level, onto `line`
static void curve_put(VerbaLinea *line, unsigned int least, unsigned int step)
{
    mmgr_line_ch(line, '[');
    for (unsigned int level = 0u; level < 100u; level += 1u)
    {
        mmgr_line_put(line, (level != 0u) ? "," : "");
        mmgr_line_decimal(line, least + (level * step), 1u);
    }
    mmgr_line_ch(line, ']');
}

// the texts of the classes and of the actors of the check
static void actors_made(void)
{
    static char classes[16384];
    VerbaLinea line = mmgr_line_over(classes, EMBED_SIZEOF(classes));
    mmgr_line_put(&line, "[\nnull");
    for (unsigned int number = 1u; number < 3u; number += 1u)
    {
        mmgr_line_put(&line, ",\n{\"id\":");
        mmgr_line_decimal(&line, number, 1u);
        mmgr_line_put(&line, ",\"expParams\":[30,20,30,30],\"traits\":[{\"code\":51,\"dataId\":1,\"value\":1}");
        mmgr_line_put(&line, (number == 2u) ? ",{\"code\":52,\"dataId\":1,\"value\":1}" : "");
        mmgr_line_put(&line, "],\"learnings\":");
        mmgr_line_put(&line, (number == 1u) ? "[{\"level\":1,\"note\":\"\",\"skillId\":8},"
                                              "{\"level\":3,\"note\":\"\",\"skillId\":9}]"
                                            : "[]");
        mmgr_line_put(&line, ",\"name\":\"\",\"note\":\"\",\"params\":[");
        for (unsigned int param = 0u; param < 8u; param += 1u)
        {
            mmgr_line_put(&line, (param != 0u) ? "," : "");
            curve_put(&line, (param == 0u) ? ((number == 1u) ? 400u : 100u) : 10u,
                      ((param == 0u) && (number == 1u)) ? 50u : 0u);
        }
        mmgr_line_put(&line, "]}");
    }
    mmgr_line_put(&line, "\n]");
    (void)mmgr_line_finish(&line);
    s_classes = classes;
    s_actors = "[\nnull,\n{\"id\":1,\"classId\":1,\"equips\":[0,0,0,0,0],\"traits\":[],\"initialLevel\":1,"
               "\"maxLevel\":99,\"name\":\"\"},\n{\"id\":2,\"classId\":1,\"equips\":[0,0,0,0,0],\"traits\":[],"
               "\"initialLevel\":3,\"maxLevel\":5,\"name\":\"\"},\nnull,\n{\"id\":4,\"classId\":2,"
               "\"equips\":[3,7,0,0,0],\"traits\":[],\"initialLevel\":1,\"maxLevel\":99,\"name\":\"\"}\n]";
}

// The commands `list_`, and then the variable `to_` with the value `part_` of the actor `actor_`
#define CHECK_ACTOR(to_, actor_, part_) CHECK_COMMAND("122", to_ "," to_ ",0,3,3," actor_ "," part_)
// the variable `to_` at 1 where the actor `actor_` has the thing `thing_` of the kind `kind_`, as a branch asks for it
#define CHECK_HAS(to_, actor_, kind_, thing_)                                                                          \
    CHECK_COMMAND("111", "4," actor_ "," kind_ "," thing_)                                                             \
    CHECK_COMMAND("122", to_ "," to_ ",0,0,1") CHECK_COMMAND("412", "")

// the commands of a page done by the player: 1, or 0 for a refusal
static int acted(const char *json)
{
    if (!plays(json))
    {
        return 0;
    }
    pressed("Right");
    stepped(40u);
    pressed("Z");
    stepped(4u);
    return 1;
}

static void actors_checked(void)
{
    actors_made();
    check_that(acted(CHECK_DONE(CHECK_ACTOR("1", "1", "2") CHECK_ACTOR("2", "2", "0") CHECK_ACTOR("3", "2", "4")
                                    CHECK_ACTOR("4", "2", "1") CHECK_HAS("5", "2", "3", "9")
                                        CHECK_HAS("6", "1", "3", "9") CHECK_HAS("7", "1", "2", "1"))) &&
                   (global_of("v1") == 450) && (global_of("v2") == 3) && (global_of("v3") == 550) &&
                   (global_of("v4") > 0) && (global_of("v5") == 1) && (global_of("v6") == 0) && (global_of("v7") == 1),
               "each actor starts at its level, with its points, its experience, its skills and its class");
    check_that(acted(CHECK_DONE(CHECK_COMMAND("311", "0,0,1,0,100,false") CHECK_ACTOR("1", "1", "2")
                                    CHECK_ACTOR("2", "2", "2") CHECK_ACTOR("3", "4", "2")
                                        CHECK_COMMAND("311", "0,1,1,0,9999,false") CHECK_ACTOR("4", "1", "2")
                                            CHECK_COMMAND("311", "0,2,0,0,9999,false") CHECK_ACTOR("5", "2", "2"))) &&
                   (global_of("v1") == 350) && (global_of("v2") == 450) && (global_of("v3") == 132) &&
                   (global_of("v4") == 1) && (global_of("v5") == 550),
               "a change of the points goes to the party or to one actor, and it stays from 1 to the most");
    check_that(
        acted(CHECK_DONE(
            CHECK_COMMAND("313", "0,1,0,5") CHECK_HAS("1", "1", "6", "5") CHECK_COMMAND("311", "0,1,1,0,9999,true")
                CHECK_ACTOR("2", "1", "2") CHECK_HAS("3", "1", "6", "1") CHECK_HAS("4", "1", "6", "5")
                    CHECK_COMMAND("311", "0,1,0,0,50,true") CHECK_ACTOR("5", "1", "2") CHECK_COMMAND("314", "0,1")
                        CHECK_ACTOR("6", "1", "2") CHECK_HAS("7", "1", "6", "1"))) &&
            (global_of("v1") == 1) && (global_of("v2") == 0) && (global_of("v3") == 1) && (global_of("v4") == 0) &&
            (global_of("v5") == 0) && (global_of("v6") == 450) && (global_of("v7") == 0),
        "an actor with no points has the state 1 alone, takes no points, and a recovery brings it back");
    check_that(acted(CHECK_DONE(CHECK_COMMAND("313", "0,1,0,1") CHECK_ACTOR("1", "1", "2") CHECK_COMMAND(
                   "313", "0,1,1,1") CHECK_ACTOR("2", "1", "2") CHECK_COMMAND("313", "0,1,0,7")
                                    CHECK_COMMAND("313", "0,2,0,7") CHECK_COMMAND("313", "0,1,1,7")
                                        CHECK_HAS("3", "1", "6", "7") CHECK_HAS("4", "2", "6", "7"))) &&
                   (global_of("v1") == 0) && (global_of("v2") == 1) && (global_of("v3") == 0) && (global_of("v4") == 1),
               "the state 1 takes the points away, its end gives one back, and each actor has its own states");
    check_that(
        acted(CHECK_DONE(CHECK_COMMAND("316", "0,1,0,0,2,false") CHECK_ACTOR("1", "1", "0") CHECK_HAS(
            "2", "1", "3", "9") CHECK_ACTOR("3", "1", "4") CHECK_COMMAND("316", "0,2,0,0,50,false")
                             CHECK_ACTOR("4", "2", "0") CHECK_COMMAND("315", "0,2,1,0,99999999,false")
                                 CHECK_ACTOR("5", "2", "0") CHECK_ACTOR("6", "2", "1") CHECK_ACTOR("7", "2", "2"))) &&
            (global_of("v1") == 3) && (global_of("v2") == 1) && (global_of("v3") == 550) && (global_of("v4") == 5) &&
            (global_of("v5") == 1) && (global_of("v6") == 0) && (global_of("v7") == 450),
        "a level brings its skills and its points, stops at the most of the actor, and goes down with the experience");
    check_that(acted(CHECK_DONE(CHECK_COMMAND("317", "0,1,0,0,0,25") CHECK_ACTOR("1", "1", "4")
                                    CHECK_COMMAND("317", "0,1,2,1,0,99") CHECK_ACTOR("2", "1", "6")
                                        CHECK_COMMAND("318", "0,1,0,20") CHECK_HAS("3", "1", "3", "20")
                                            CHECK_COMMAND("318", "0,1,1,20") CHECK_HAS("4", "1", "3", "20")
                                                CHECK_COMMAND("326", "0,1,0,0,300") CHECK_ACTOR("5", "1", "12")
                                                    CHECK_COMMAND("312", "0,1,1,0,4") CHECK_ACTOR("6", "1", "3"))) &&
                   (global_of("v1") == 475) && (global_of("v2") == 0) && (global_of("v3") == 1) &&
                   (global_of("v4") == 0) && (global_of("v5") == 100) && (global_of("v6") == 6),
               "a parameter, a skill, the magic points and the tactical points change, each inside its bounds");
    check_that(acted(CHECK_DONE(CHECK_COMMAND("321", "2,2,false") CHECK_ACTOR("1", "2", "0") CHECK_ACTOR("2", "2", "2")
                                    CHECK_COMMAND("321", "2,1,false") CHECK_ACTOR("3", "2", "0") CHECK_COMMAND(
                                        "321", "2,2,true") CHECK_ACTOR("4", "2", "0") CHECK_COMMAND("129", "2,0,true")
                                        CHECK_ACTOR("5", "2", "2") CHECK_HAS("6", "2", "2", "1"))) &&
                   (global_of("v1") == 1) && (global_of("v2") == 100) && (global_of("v3") == 3) &&
                   (global_of("v4") == 3) && (global_of("v5") == 550) && (global_of("v6") == 1),
               "each class has its own experience, a change can keep it, and an actor can start again");
    check_that(
        acted(CHECK_DONE(CHECK_COMMAND("320", "1,\"Ann\\tCo\"") CHECK_COMMAND("320", "1,\"Ann &\\\\ Co\"")
                             CHECK_HAS("1", "1", "1", "\"Ann &\\\\ Co\"") CHECK_HAS("2", "1", "1", "\"Bob\"")
                                 CHECK_COMMAND("101", "\"\",0,0,2") CHECK_COMMAND("401", "\"\\\\N[1] \\\\P[2]\""))) &&
            (global_of("v1") == 1) && (global_of("v2") == 0) &&
            lines_have("text \"[global.actors[1].name] [global.actors[global.party[1]].name]\""),
        "an actor takes a name, a branch asks for it, and a message shows it");
    check_that((s_used.errs == 1u) && notes_have("escape_in_a_text"),
               "an escape with no letter is a note, and the actors lose nothing else");
}

// the variable `to_` with the count that the party has of the thing `thing_` of the file `file_`, 1 for the weapons
#define CHECK_COUNT(to_, file_, thing_) CHECK_COMMAND("122", to_ "," to_ ",0,3," file_ "," thing_ ",0")

static void gear_checked(void)
{
    check_that(
        acted(CHECK_DONE(CHECK_ACTOR("1", "4", "4") CHECK_ACTOR("2", "4", "7") CHECK_HAS("3", "4", "4", "3")
                             CHECK_HAS("4", "4", "5", "7") CHECK_HAS("5", "4", "4", "2") CHECK_COMMAND("319", "4,1,0")
                                 CHECK_ACTOR("6", "4", "2") CHECK_COUNT("7", "1", "3"))) &&
            (global_of("v1") == 132) && (global_of("v2") == 15) && (global_of("v3") == 1) && (global_of("v4") == 1) &&
            (global_of("v5") == 0) && (global_of("v6") == 100) && (global_of("v7") == 1),
        "an actor starts with its gear, whose parameters add and whose rate multiplies, and takes it off");
    check_that(acted(CHECK_DONE(
                   CHECK_COMMAND("319", "1,1,2") CHECK_ACTOR("1", "1", "4") CHECK_COMMAND("127", "2,0,0,1,false")
                       CHECK_COMMAND("319", "1,1,2") CHECK_ACTOR("2", "1", "4") CHECK_COUNT("3", "1", "2")
                           CHECK_COMMAND("127", "3,0,0,1,false") CHECK_COMMAND("319", "1,1,3")
                               CHECK_ACTOR("4", "1", "4") CHECK_COUNT("5", "1", "2") CHECK_COUNT("6", "1", "3"))) &&
                   (global_of("v1") == 450) && (global_of("v2") == 500) && (global_of("v3") == 0) &&
                   (global_of("v4") == 517) && (global_of("v5") == 1) && (global_of("v6") == 0),
               "an actor puts on what the party has, and the party gets the other one back");
    check_that(acted(CHECK_DONE(CHECK_COMMAND("128", "7,0,0,1,false") CHECK_COMMAND("319", "1,2,7") CHECK_HAS(
                   "1", "1", "5", "7") CHECK_COUNT("2", "2", "7") CHECK_COMMAND("321", "4,1,false")
                                    CHECK_HAS("3", "4", "5", "7") CHECK_COUNT("4", "2", "7"))) &&
                   (global_of("v1") == 0) && (global_of("v2") == 1) && (global_of("v3") == 0) && (global_of("v4") == 2),
               "gear that a class cannot wear goes back to the party, at once and after a change of the class");
    check_that(
        acted(CHECK_DONE(
            CHECK_COMMAND("127", "2,0,0,1,false") CHECK_COMMAND("319", "1,1,2") CHECK_COMMAND("111", "9,2,false")
                CHECK_COMMAND("122", "1,1,0,0,1") CHECK_COMMAND("412", "") CHECK_COMMAND("111", "9,2,true")
                    CHECK_COMMAND("122", "2,2,0,0,1") CHECK_COMMAND("412", "") CHECK_COMMAND("127", "2,1,0,1,true")
                        CHECK_HAS("3", "1", "4", "2") CHECK_ACTOR("4", "1", "4"))) &&
            (global_of("v1") == 0) && (global_of("v2") == 1) && (global_of("v3") == 0) && (global_of("v4") == 450),
        "a branch can ask for the gear too, and a loss can take it from who wears it");
    check_that(acted(CHECK_DONE(CHECK_COMMAND("127", "4,0,0,1,false") CHECK_COMMAND("319", "1,1,4")
                                    CHECK_COMMAND("313", "0,1,0,5") CHECK_COMMAND("313", "0,2,0,5")
                                        CHECK_HAS("1", "1", "6", "5") CHECK_HAS("2", "2", "6", "5")
                                            CHECK_HAS("3", "1", "3", "30") CHECK_HAS("4", "2", "3", "30"))) &&
                   (global_of("v1") == 0) && (global_of("v2") == 1) && (global_of("v3") == 1) && (global_of("v4") == 0),
               "a trait of the gear keeps a state away, and another one gives a skill");
    check_that(
        acted(CHECK_DONE(CHECK_COMMAND("313", "0,1,0,8") CHECK_ACTOR("1", "1", "4") CHECK_COMMAND("313", "0,1,0,6")
                             CHECK_HAS("2", "1", "6", "8") CHECK_HAS("3", "1", "6", "6") CHECK_ACTOR("4", "1", "4")
                                 CHECK_COMMAND("313", "0,1,0,8") CHECK_HAS("5", "1", "6", "8"))) &&
            (global_of("v1") == 900) && (global_of("v2") == 0) && (global_of("v3") == 1) && (global_of("v4") == 450) &&
            (global_of("v5") == 0),
        "a state has its rate, goes with a restriction, and does not come while there is one");
    check_that(s_used.errs == 0u, "the gear loses nothing");
}

static void timer_checked(void)
{
    check_that(plays(CHECK_DONE(CHECK_COMMAND("124", "0,1") CHECK_COMMAND("111", "3,1,0") CHECK_COMMAND(
                   "122", "1,1,0,0,1") CHECK_COMMAND("412", "") CHECK_COMMAND("230", "30") CHECK_COMMAND("111", "3,0,1")
                                    CHECK_COMMAND("122", "2,2,0,0,1") CHECK_COMMAND("412", "") CHECK_COMMAND("124", "1")
                                        CHECK_COMMAND("111", "3,0,0") CHECK_COMMAND("122", "3,3,0,0,1")
                                            CHECK_COMMAND("412", ""))),
               "a map with a timer is a game");
    pressed("Right");
    stepped(40u);
    pressed("Z");
    stepped(60u);
    const int left = global_of("timer");
    check_that((global_of("v1") == 1) && (global_of("v2") == 1), "a timer counts its seconds down");
    check_that((global_of("timer_runs") == 0) && (global_of("v3") == 0) && (left > 20) && (left < 40),
               "a timer that stops keeps its time, and a branch no longer holds");
    stepped(30u);
    check_that(global_of("timer") == left, "a timer that stopped does not go on");
}

static void tiles_checked(void)
{
    static const char page[] = CHECK_DONE(CHECK_COMMAND("121", "1,1,0"));
    static char changed[sizeof(page) + 8u];
    static const char from[] = "\"tileId\":0";
    const char *const at = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = page, .cap = sizeof(page), .other = from,
                                      .other_len = sizeof(from) - 1u, .other_cap = sizeof(from));
    VerbaLinea line = mmgr_line_over(changed, sizeof(changed));
    (void)mmgr_line_put_n(&line, page, (embed_word)(at - page));
    mmgr_line_put(&line, "\"tileId\":144");
    mmgr_line_put(&line, at + sizeof(from) - 1u);
    (void)mmgr_line_finish(&line);
    check_that(plays(changed) && lines_have("self.sprite_index.set(tiles.1_144)") && (s_used.errs == 0u),
               "an event with the image of a tile shows that tile of its tileset");
}

static void notes_checked(void)
{
    check_that(plays(CHECK_DONE(CHECK_COMMAND("355", "\"any.thing(1)\"") CHECK_COMMAND("655", "\"x\"")
                                    CHECK_COMMAND("301", "0,1,false,false") CHECK_COMMAND("999", "1"))),
               "a map with a script is a game");
    check_that(EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = bytes_of(&s_supp),
                          .other = "script m1_e1_p1 1\nstatement 1 \"any.thing(1)\"\nstatement 2 \"x\"\n",
                          .cap = 1u << 16u) != 0,
               "a script with no call of the ruleset is in the `.supp`, under its place");
    check_that(notes_have("battle") && notes_have("code 999 has no line in a game yet: no_rule") && (s_used.errs == 2u),
               "each thing with no line has a note with its place");
}

// the word of the money of the project, which comes after `currency=` as a word of the check
static const char *s_currency;
// the files of the classes and of the actors, which come after `classes=` and `actors=` as words of the check
static const char *s_classes_path;
static const char *s_actors_path;
// the files of the things in the order of their bits, and the count of the places where an actor wears a thing
static const char *s_things_path[REDDO2D_RPGMAKER_FILES];
static const char *s_slots;
// the actors of the party at the start, which come after `party=` as a word of the check
static const char *s_party;
// the bytes of a file of a project at most
#define CHECK_FILE (1u << 24u)
static char s_file[CHECK_FILE];

// The file at `path` as its text of reddo into s_text: the answer
static unsigned int file_read(const char *path)
{
    unsigned long long size = 0ULL;
    unsigned int root = 0u;
    text_begun(&s_text);
    if (!platform_file_read(path, s_file, CHECK_FILE - 1u, &size))
    {
        return REDDO2D_TOO_LARGE;
    }
    // the size is below CHECK_FILE
    return EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = s_file, .length = (unsigned int)size,
                      .program = REDDO2D_JSON_RPGMAKER, .text_out = &s_text, .owner = g_view_owner, .root_out = &root,
                      .line_out = &s_line);
}

// the number in the name of the map at `path`, as 12 of `Map012.json`
static unsigned int map_number(const char *path)
{
    unsigned int number = 0u;
    // a path of the check is below 4096 bytes
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = 4096u);
    for (unsigned int at = (length > 8u) ? (length - 8u) : length; at < (length - 5u); at += 1u)
    {
        // a byte of the name is a digit, and the value has no sign
        number = (number * 10u) + (unsigned int)(path[at] - '0');
    }
    return number;
}

// The map at `path` with the common events at `commons` as a game that reads. The print has the counts, or the refusal
static void file_checked(const char *commons, const char *path)
{
    static const char *const s_heads[] = {
        "game rpg\nview 816 624\nspeed 60\nfont a.pen 16\natlas chars chars.atlas\natlas faces faces.atlas\n"
        "atlas tiles tiles.atlas\natlas pictures pictures.atlas\n",
        "global busy 0\nglobal never 0\nglobal before 0\nglobal operand 0\n"
        "object player solid true persistent true\nobject nobody\n"};
    const unsigned int map = map_number(path);
    const int given = (commons[0] != '-') && (commons[0] != '=');
    Reddo2dGameCounts counts;
    text_begun(&s_lines);
    text_begun(&s_notes);
    text_begun(&s_whole);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &s_used, .val = 0, .bytes = EMBED_SIZEOF(s_used));
    unsigned int answer = given ? file_read(commons) : REDDO2D_READ;
    if (given && (answer == REDDO2D_READ))
    {
        answer = EMBED_CALL(reddo2d_rpgmaker_event.commons, Reddo2dRpgmakerEventCfg, .text = bytes_of(&s_text),
                            .length = length_of(bytes_of(&s_text)), .map = map, .side = CHECK_SIDE,
                            .currency = s_currency, .text_out = &s_lines, .notes_out = &s_notes, .used = &s_used,
                            .owner = g_view_owner, .line_out = &s_line);
    }
    answer = (answer == REDDO2D_READ) ? file_read(path) : answer;
    if (answer == REDDO2D_READ)
    {
        answer = EMBED_CALL(reddo2d_rpgmaker_event.converted, Reddo2dRpgmakerEventCfg, .text = bytes_of(&s_text),
                            .length = length_of(bytes_of(&s_text)), .map = map, .side = CHECK_SIDE,
                            .currency = s_currency, .text_out = &s_lines, .notes_out = &s_notes, .used = &s_used,
                            .owner = g_view_owner, .line_out = &s_line);
    }
    const int converted = answer == REDDO2D_READ;
    mmgr_line_put(&s_whole.line, s_heads[0]);
    for (unsigned int at = 1u; at < REDDO2D_MAPS; at += 1u)
    {
        mmgr_line_put(&s_whole.line, "map map");
        mmgr_line_decimal(&s_whole.line, at, 1u);
        mmgr_line_put(&s_whole.line, " a.map\n");
    }
    mmgr_line_put(&s_whole.line, s_heads[1]);
    EMBED_CALL(reddo2d_rpgmaker_event.globals_put, Reddo2dRpgmakerEventCfg, .map = map, .party = s_party,
               .used = &s_used, .text_out = &s_whole);
    const char *const paths[2] = {s_classes_path, s_actors_path};
    unsigned int (*const calls[2])(const Reddo2dRpgmakerEventCfg *args) = {reddo2d_rpgmaker_event.classes,
                                                                           reddo2d_rpgmaker_event.actors};
    // the count of the places is a few digits
    const unsigned int slots = (s_slots != EMBED_NULL) ? (unsigned int)(s_slots[0] - '0') : 0u;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (s_used.actors != 0u) && (at < 2u); at += 1u)
    {
        answer = (paths[at] != EMBED_NULL) ? file_read(paths[at]) : REDDO2D_NO_CELL;
        answer = (answer == REDDO2D_READ)
                     ? EMBED_CALL(calls[at], Reddo2dRpgmakerEventCfg, .text = bytes_of(&s_text),
                                  .length = length_of(bytes_of(&s_text)), .map = map, .side = CHECK_SIDE,
                                  .slots = slots, .text_out = &s_whole, .notes_out = &s_notes, .used = &s_used,
                                  .owner = g_view_owner, .line_out = &s_line)
                     : answer;
    }
    for (unsigned int file = 0u; (answer == REDDO2D_READ) && (file < REDDO2D_RPGMAKER_FILES); file += 1u)
    {
        if (((s_used.files >> file) & 1u) != 0u)
        {
            answer = (s_things_path[file] != EMBED_NULL) ? file_read(s_things_path[file]) : REDDO2D_NO_CELL;
            answer = (answer == REDDO2D_READ)
                         ? EMBED_CALL(reddo2d_rpgmaker_event.things, Reddo2dRpgmakerEventCfg, .text = bytes_of(&s_text),
                                      .length = length_of(bytes_of(&s_text)), .map = map,
                                      .name = reddo2d_rpgmaker_files[file], .text_out = &s_whole, .notes_out = &s_notes,
                                      .used = &s_used, .owner = g_view_owner, .line_out = &s_line)
                         : answer;
        }
    }
    mmgr_line_put(&s_whole.line, bytes_of(&s_lines));
    const char *const text = bytes_of(&s_whole);
    unsigned long long bytes = 0ULL;
    if (converted && (answer == REDDO2D_READ))
    {
        answer = EMBED_CALL(reddo2d_game.counted, Reddo2dGameCfg, .text = text, .length = length_of(text),
                            .counts_out = &counts);
        bytes = (answer == REDDO2D_READ) ? EMBED_CALL(reddo2d_game.bytes, Reddo2dGameCfg, .counts = &counts) : 0ULL;
        answer = (bytes > EMBED_SIZEOF(s_cell)) ? REDDO2D_NO_CELL : answer;
    }
    if (converted && (answer == REDDO2D_READ))
    {
        EMBED_CALL(reddo2d_game.laid, Reddo2dGameCfg, .counts = &counts, .cell = s_cell, .game = &s_game);
        answer = EMBED_CALL(reddo2d_game.read, Reddo2dGameCfg, .text = text, .length = length_of(text), .game = &s_game,
                            .owner = g_view_owner, .line_out = &s_line);
    }
    char said[256];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    mmgr_line_put(&line, converted ? "file game " : "file ruleset ");
    mmgr_line_decimal(&line, answer, 1u);
    mmgr_line_put(&line, " at ");
    mmgr_line_decimal(&line, (answer == REDDO2D_READ) ? 0u : s_line, 1u);
    mmgr_line_put(&line, " lines ");
    mmgr_line_decimal(&line, s_used.marks, 1u);
    mmgr_line_put(&line, " notes ");
    mmgr_line_decimal(&line, s_used.errs, 1u);
    mmgr_line_ch(&line, '\n');
    (void)platform_line_out_put(said, mmgr_line_finish(&line));
    if (converted && (answer != REDDO2D_READ))
    {
        refusal_said();
    }
    (void)platform_line_out_put(bytes_of(&s_notes), length_of(bytes_of(&s_notes)));
    if (commons[0] == '=')
    {
        // the whole game, with the arrays of its actors
        (void)platform_line_out_put(bytes_of(&s_whole), length_of(bytes_of(&s_whole)));
    }
    check_that(answer == REDDO2D_READ, path);
}

int program_main(int word_count, char **words)
{
    (void)pool_made(POOL_BYTES);
    if (word_count > 2)
    {
        static const struct
        {
            const char *front;
            const char **value;
        } given[] = {{"currency=", &s_currency},     {"party=", &s_party},
                     {"items=", &s_things_path[0]},  {"weapons=", &s_things_path[1]},
                     {"armors=", &s_things_path[2]}, {"states=", &s_things_path[3]},
                     {"slots=", &s_slots},           {"classes=", &s_classes_path},
                     {"actors=", &s_actors_path}};
        for (int at = 2; at < word_count; at += 1)
        {
            int named = 0;
            for (unsigned int each = 0u; each < (EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0])); each += 1u)
            {
                if (EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = words[at], .cap = 4096u,
                               .other = given[each].front))
                {
                    *given[each].value = words[at] + length_of(given[each].front);
                    named = 1;
                }
            }
            if (named)
            {
                continue;
            }
            file_checked(words[1], words[at]);
        }
        platform_text_ended(&s_text);
        platform_text_ended(&s_lines);
        platform_text_ended(&s_notes);
        platform_text_ended(&s_supp);
        platform_text_ended(&s_whole);
        return check_ended();
    }
    flow_checked();
    pages_checked();
    texts_checked();
    screens_checked();
    routes_checked();
    scripts_checked();
    calls_checked();
    party_checked();
    members_checked();
    actors_checked();
    gear_checked();
    timer_checked();
    tiles_checked();
    notes_checked();
    platform_text_ended(&s_text);
    platform_text_ended(&s_lines);
    platform_text_ended(&s_notes);
    platform_text_ended(&s_supp);
    platform_text_ended(&s_whole);
    return check_ended();
}
