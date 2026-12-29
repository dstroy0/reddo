// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_game_package_test.c: the check of the word `package` of reddo (reddo_game_package.c). It makes a pack of a
// game. Then it makes a program of a game from each of three players: one of Windows, one of Linux and one of macOS.
// The program of Windows opens no console window, and that of macOS has its pack beside it.
//
// A game that does not read and a player that is not there each give a refusal, and no file changes. So do a file of
// another kind at the place of the package, and words that do not read
#include "../../../../../includes/reddo/reddo2d/game_pack.h"
#include "../../../../../includes/reddo/reddo2d/play.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../check/check.h"
#include "platform/platform.h"

#define CHECK_SAID 8192u
#define CHECK_PLAYER 1000u
// the place of the head in the player of Windows, and the place of its subsystem in the file
#define CHECK_HEAD 0x80u
#define CHECK_SUBSYSTEM (CHECK_HEAD + 0x5cu)

static char s_root[PATH_MAX_LEN];
static char s_said[CHECK_SAID];
static VerbaLinea s_line;
static Reddo2dPlay s_play;

static const char s_game[] = "game play\nview 32 24\natlas dot dot.skeleton\nobject ball sprite_index dot.dot.move\n";
static const char s_skeleton[] =
    "skeleton dot\nx -8\ny -8\nsize 16 16\nfps 2\nbone root\n"
    "slot root.body attachment square\nskin default\n"
    "attachment root.body.square region\nrect -4 -4 8 8 color ff0000ff\nend\nend\n"
    "animation move\ntime 0\nroot.translate(px 0 0)\ntime 1\nroot.translate(px 4 0)\nend\n";

void reddo_said(const ReddoCfg *args)
{
    mmgr_line_put(&s_line, args->text);
    (void)mmgr_line_finish(&s_line);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static int said_has(const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_said, .cap = CHECK_SAID, .other = part,
                      .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = CHECK_SAID));
}

// the path of `name` in the folder of the check, into `path`
static void path_of(const char *name, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
}

static void file_put(const char *name, const void *bytes, unsigned long long size)
{
    char path[PATH_MAX_LEN];
    path_of(name, path);
    check_that(platform_file_written(path, bytes, size), name);
}

static int there(const char *name)
{
    char path[PATH_MAX_LEN];
    unsigned long long size = 0ULL;
    path_of(name, path);
    return platform_file_size(path, &size);
}

// The word `package` with the game `game`, the file `out`, and then the option `option` with its value, both EMBED_NULL
// for none. The answer is the exit of the program
static int packaged(const char *game, const char *out, const char *option, const char *value)
{
    char paths[2][PATH_MAX_LEN];
    path_of(game, paths[0]);
    path_of(out, paths[1]);
    s_line = mmgr_line_over(s_said, EMBED_SIZEOF(s_said));
    // Explicit casts give the words as program_main takes them. The word reads them and writes none of them
    char *words[6] = {"reddo", "package", paths[0], paths[1], (char *)(embed_word)option, (char *)(embed_word)value};
    return EMBED_CALL(reddo_game_packaged, ReddoWordsCfg, .count = (option != EMBED_NULL) ? 6 : 4, .words = words);
}

// whether the file `name` opens as a pack whose game plays at the scale `scale` with no bake
static int plays(const char *name, unsigned int scale)
{
    char path[PATH_MAX_LEN];
    char game[REDDO2D_MAP_PATH_BYTES] = "";
    path_of(name, path);
    const unsigned int opened = EMBED_CALL(reddo2d_game_pack.opened, Reddo2dGamePackCfg, .path = path, .path_out = game,
                                           .path_room = EMBED_SIZEOF(game));
    const int packs = (opened == REDDO2D_READ) &&
                      (EMBED_CALL(reddo2d_game_pack.found, Reddo2dGamePackCfg, .path = "pack:/dot.skeleton",
                                  .kind = REDDO2D_PACK_TABLE, .scale = scale) != EMBED_NULL);
    const unsigned int answer = (opened == REDDO2D_READ)
                                    ? EMBED_CALL(reddo2d_play.made, Reddo2dPlayCfg, .play = &s_play, .path = game,
                                                 .scale = scale, .owner = g_view_owner)
                                    : opened;
    if (answer == REDDO2D_READ)
    {
        EMBED_CALL(reddo2d_play.ended, Reddo2dPlayCfg, .play = &s_play, .owner = g_view_owner);
    }
    reddo2d_game_pack.closed();
    return packs && (answer == REDDO2D_READ);
}

// The program `out` made with a player of the check, whose first bytes are `mark`. The first bytes of the program come
// back in `read`
static void program_made(const char *player, const char *out, const unsigned char *mark, unsigned char *read)
{
    static unsigned char s_player[CHECK_PLAYER];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_player, .val = 0x33u, .bytes = CHECK_PLAYER);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_player, .src = mark, .bytes = 4u);
    // the place of the head in four bytes, the head, and a program with a console
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_player + 0x3cu, .val = 0u, .bytes = 4u);
    s_player[0x3cu] = CHECK_HEAD;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_player + CHECK_HEAD, .src = "PE\0\0", .bytes = 4u);
    s_player[CHECK_SUBSYSTEM] = 3u;
    file_put(player, s_player, CHECK_PLAYER);
    char path[PATH_MAX_LEN];
    path_of(player, path);
    check_that(packaged("play.game", out, "--player", path) == 0, out);
    unsigned long long got = 0ULL;
    path_of(out, path);
    check_that(platform_file_read_at(path, 0ULL, read, CHECK_PLAYER, &got) && (got == CHECK_PLAYER),
               "the program has the bytes of its player");
}

static void programs_checked(void)
{
    static const unsigned char s_windows[] = {'M', 'Z', 0x90u, 0u};
    static const unsigned char s_linux[] = {0x7fu, 'E', 'L', 'F'};
    static const unsigned char s_macos[] = {0xcfu, 0xfau, 0xedu, 0xfeu};
    unsigned char read[CHECK_PLAYER];
    program_made("player.exe", "play.exe", s_windows, read);
    check_that((read[CHECK_SUBSYSTEM] == 2u) && (read[CHECK_SUBSYSTEM + 1u] == 0x33u),
               "a program of Windows opens no console window");
    check_that(plays("play.exe", 1u), "a program of Windows has its pack behind it");
    program_made("player", "play", s_linux, read);
    check_that((read[CHECK_SUBSYSTEM] == 3u) && plays("play", 1u) && !there("play.pack"),
               "a program of Linux has its pack behind it");
    program_made("player_mac", "play_mac", s_macos, read);
    check_that((read[CHECK_SUBSYSTEM] == 3u) && plays("play_mac.pack", 1u) && !plays("play_mac", 1u),
               "a program of macOS has its pack beside it");
    char path[PATH_MAX_LEN];
    path_of("player_mac", path);
    check_that(packaged("play.game", "play_mac", "--player", path) == 0, "a package takes the place of its last one");
}

static void refusals_checked(void)
{
    char path[PATH_MAX_LEN];
    file_put("bad.game", "game bad\nview 32 24\nwobble 3\n", 29ULL);
    check_that((packaged("bad.game", "bad.pack", EMBED_NULL, EMBED_NULL) == 1) &&
                   said_has("bad.game:3: a statement, a key, an event, a verb or a word has no meaning here\n"),
               "a game that does not read gives its line and its reason");
    check_that(!there("bad.pack"), "a refusal makes no file");
    file_put("taken.pack", s_skeleton, EMBED_SIZEOF(s_skeleton) - 1u);
    unsigned long long size = 0ULL;
    path_of("taken.pack", path);
    check_that((packaged("play.game", "taken.pack", EMBED_NULL, EMBED_NULL) == 1) && said_has("taken.pack is a file"),
               "a package does not write over a file with no game in it");
    check_that(platform_file_size(path, &size) && (size == (EMBED_SIZEOF(s_skeleton) - 1u)),
               "the file at the place of the package stays");
    path_of("none.exe", path);
    check_that((packaged("play.game", "none", "--player", path) == 1) && said_has("none.exe is no program") &&
                   !there("none"),
               "a player that is not there is a refusal");
    static const char *const s_scales[] = {"0", "33", "1,", "a", "1,,2", "2x"};
    int refused = 1;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_scales) / EMBED_SIZEOF(s_scales[0])); at += 1u)
    {
        refused = refused && (packaged("play.game", "scales.pack", "--scales", s_scales[at]) == 2) &&
                  said_has("Usage: reddo package");
    }
    check_that(refused && !there("scales.pack"), "a list of scales that does not read gives the usage");
    check_that(packaged("play.game", "scales.pack", "--wobble", "1") == 2, "a word that is no option gives the usage");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("game_package", s_root);
    file_put("play.game", s_game, EMBED_SIZEOF(s_game) - 1u);
    file_put("dot.skeleton", s_skeleton, EMBED_SIZEOF(s_skeleton) - 1u);
    check_that((packaged("play.game", "play1.pack", EMBED_NULL, EMBED_NULL) == 0) && said_has("Packaged ") &&
                   said_has("play1.pack, bytes: "),
               "a pack says its path and its bytes");
    // 1440 by 810 pixels hold 33 times the view, past the largest scale of a pack, and thus the scale 1 stays
    check_that(plays("play1.pack", 1u), "a pack of a game plays");
    check_that((packaged("play.game", "play2.pack", "--scales", "1,2,5") == 0) && plays("play2.pack", 5u) &&
                   plays("play2.pack", 2u) && !plays("play2.pack", 3u),
               "a pack has the pictures of the scales that a person gives");
    programs_checked();
    refusals_checked();
    return check_ended();
}
