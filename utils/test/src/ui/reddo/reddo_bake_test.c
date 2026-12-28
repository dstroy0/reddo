// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_bake_test.c: the cases of one source, named below.
// Each function of the source gets a case that shows what it does. The source:
// ui/reddo/reddo_bake.c
//
// The word `bake` of reddo writes the sheet of a skeleton into a folder. For a game, it writes the sheet of each
// skeleton that an atlas of the game names. It passes an atlas that names a sheet. A refusal goes to the errors with
// its path, its line and its reason. The source is a source of reddo and not of the library, and so the suite compiles
// it in
#include "../../../../../ui/reddo/reddo_bake.c"
#include "../../check/check.h"
#include "platform/platform.h"
#include "text/messages/messages.h"

// the file `name` of the folder `root` written with the string `text`
static void case_file(const char *root, const char *name, const char *text)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = root, .relative = name, .joined = path);
    check_that(platform_file_written(path, text, cellul.len(&(CatenaFinitaCfg){.src = text, .cap = POOL_BYTES})),
               "the file of the case is written");
}

// what the command wrote on its errors
static char s_err_text[1u << 16u];
static VerbaLinea s_err = {s_err_text, EMBED_SIZEOF(s_err_text), 0ULL};
// the folder of the case
static char s_root[PATH_MAX_LEN];

// the errors of reddo, which main.c writes to the standard error, kept for the case
void reddo_said(const ReddoCfg *args)
{
    mmgr_line_put(&s_err, args->text);
    (void)mmgr_line_finish(&s_err);
}

// a refusal of reddo, which main.c gives the program. No case asks for one
int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// a skeleton of one square that moves, which bakes into one page
static const char s_square[] = "skeleton dot\n"
                               "x -8\n"
                               "y -8\n"
                               "size 16 16\n"
                               "fps 2\n"
                               "bone root\n"
                               "slot root.body attachment square\n"
                               "skin default\n"
                               "attachment root.body.square region\n"
                               "rect -4 -4 8 8 color ff0000ff\n"
                               "end\n"
                               "end\n"
                               "animation move\n"
                               "time 0\n"
                               "root.translate(px 0 0)\n"
                               "time 1\n"
                               "root.translate(px 4 0)\n"
                               "end\n";

// The words `reddo bake` with the `count` words after them. The answer is the exit of the program
static int baked(const char *path, const char *folder, int count)
{
    // Explicit casts give the words as program_main takes them. The bake reads its words and writes none of them
    char *words[4] = {"reddo", "bake", (char *)(embed_word)path, (char *)(embed_word)folder};
    return EMBED_CALL(reddo_baked, ReddoWordsCfg, .count = count + 1, .words = words);
}

// the path of `name` in the folder of the case, into `out`
static void at_root(const char *name, char *out)
{
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = name, .joined = out);
}

// whether the file at `name` in the folder of the case is there
static int there(const char *name)
{
    char path[PATH_MAX_LEN];
    at_root(name, path);
    unsigned long long size = 0ULL;
    return platform_file_size(path, &size);
}

static void a_skeleton_bakes_its_atlas_and_page_into_the_folder_checked(void)
{
    char path[PATH_MAX_LEN];
    char out[PATH_MAX_LEN];
    check_folder("programs_skeleton", s_root);
    case_file(s_root, "dot.skeleton", s_square);
    at_root("dot.skeleton", path);
    at_root("out", out);
    check_that(baked(path, out, 3) == 0, "a skeleton bakes its atlas and page into the folder");
    check_that(there("out/dot.atlas"), "a skeleton bakes its atlas and page into the folder");
    check_that(there("out/dot.png"), "a skeleton bakes its atlas and page into the folder");
    check_that(cellul.eq(&(CatenaFinitaCfg){.src = s_err_text, .other = "", .cap = POOL_BYTES}),
               "a skeleton bakes its atlas and page into the folder");
}

static void a_game_bakes_each_skeleton_that_its_atlases_name_and_passes_a_sheet_checked(void)
{
    char path[PATH_MAX_LEN];
    char out[PATH_MAX_LEN];
    check_folder("programs_game", s_root);
    at_root("art", path);
    check_that(platform_folders_made(path, 0755u),
               "a game bakes each skeleton that its atlases name and passes a sheet");
    case_file(s_root, "art/dot.skeleton", s_square);
    case_file(s_root, "fight.game", "game fight\nview 32 24\natlas dot art/dot.skeleton\natlas old old.atlas\n");
    at_root("fight.game", path);
    at_root("out", out);
    check_that(baked(path, out, 3) == 0, "a game bakes each skeleton that its atlases name and passes a sheet");
    check_that(there("out/dot.atlas"), "a game bakes each skeleton that its atlases name and passes a sheet");
    check_that(there("out/dot.png"), "a game bakes each skeleton that its atlases name and passes a sheet");
    check_that(!there("out/old.atlas"), "a game bakes each skeleton that its atlases name and passes a sheet");
    check_that(cellul.eq(&(CatenaFinitaCfg){.src = s_err_text, .other = "", .cap = POOL_BYTES}),
               "a game bakes each skeleton that its atlases name and passes a sheet");
}

static void a_game_that_does_not_read_gives_its_line_and_its_reason_checked(void)
{
    char path[PATH_MAX_LEN];
    char out[PATH_MAX_LEN];
    check_folder("programs_game_bad", s_root);
    case_file(s_root, "bad.game", "game bad\nview 32 24\nwobble 3\n");
    at_root("bad.game", path);
    at_root("out", out);
    check_that(baked(path, out, 3) == 1, "a game that does not read gives its line and its reason");
    check_that(cellul.find(&(CatenaFinitaCfg){
                   .src = s_err_text,
                   .cap = POOL_BYTES,
                   .other = "bad.game:3: a statement, a key, an event, a verb or a word has no meaning here\n",
                   .other_cap = POOL_BYTES}) != EMBED_NULL,
               "a game that does not read gives its line and its reason");
    check_that(!there("out"), "a game that does not read gives its line and its reason");
}

static void a_skeleton_of_a_game_that_does_not_read_fails_the_bake_and_the_next_still_bakes_checked(void)
{
    char path[PATH_MAX_LEN];
    char out[PATH_MAX_LEN];
    check_folder("programs_game_lost", s_root);
    case_file(s_root, "dot.skeleton", s_square);
    case_file(s_root, "lost.game", "game lost\nview 32 24\natlas gone gone.skeleton\natlas dot dot.skeleton\n");
    at_root("lost.game", path);
    at_root("out", out);
    check_that(baked(path, out, 3) == 1,
               "a skeleton of a game that does not read fails the bake and the next still bakes");
    check_that(cellul.find(&(CatenaFinitaCfg){.src = s_err_text,
                                              .cap = POOL_BYTES,
                                              .other = "gone.skeleton: a file does not read\n",
                                              .other_cap = POOL_BYTES}) != EMBED_NULL,
               "a skeleton of a game that does not read fails the bake and the next still bakes");
    check_that(there("out/dot.atlas"),
               "a skeleton of a game that does not read fails the bake and the next still bakes");
}

static void a_game_that_is_not_there_does_not_read_checked(void)
{
    char path[PATH_MAX_LEN];
    char out[PATH_MAX_LEN];
    check_folder("programs_game_none", s_root);
    at_root("none.game", path);
    at_root("out", out);
    check_that(baked(path, out, 3) == 1, "a game that is not there does not read");
    check_that(cellul.find(&(CatenaFinitaCfg){.src = s_err_text,
                                              .cap = POOL_BYTES,
                                              .other = "none.game: a file does not read\n",
                                              .other_cap = POOL_BYTES}) != EMBED_NULL,
               "a game that is not there does not read");
}

static void a_bake_with_no_folder_gives_its_usage_checked(void)
{
    check_that(baked("dot.skeleton", EMBED_NULL, 2) == 2, "a bake with no folder gives its usage");
    check_that(cellul.find(&(CatenaFinitaCfg){.src = s_err_text,
                                              .cap = POOL_BYTES,
                                              .other = command_line_message("reddo.bake-usage"),
                                              .other_cap = POOL_BYTES}) != EMBED_NULL,
               "a bake with no folder gives its usage");
}

// the cases, in the order that they run
static void (*const s_cases[])(void) = {
    a_skeleton_bakes_its_atlas_and_page_into_the_folder_checked,
    a_game_bakes_each_skeleton_that_its_atlases_name_and_passes_a_sheet_checked,
    a_game_that_does_not_read_gives_its_line_and_its_reason_checked,
    a_skeleton_of_a_game_that_does_not_read_fails_the_bake_and_the_next_still_bakes_checked,
    a_game_that_is_not_there_does_not_read_checked,
    a_bake_with_no_folder_gives_its_usage_checked};

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    for (unsigned int at = 0u; at < (unsigned int)(EMBED_SIZEOF(s_cases) / EMBED_SIZEOF(s_cases[0])); at += 1u)
    {
        s_err.at = 0ULL;
        s_err_text[0] = '\0';
        s_cases[at]();
    }
    return check_ended();
}
