// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_export_test.c: the word `export` of reddo (ui/reddo/reddo_export.c) on a folder of its own. One skeleton
// exports into a folder and into a file. A folder of skeletons exports each of them, and a settings file alone gives
// both paths. A word with no paths, a folder with no skeleton and a skeleton that does not read are refusals
#include "../../../../../ui/reddo/reddo.h"
#include "../../check/check.h"

// the bytes of the texts of one run at most
#define CHECK_SAID 8192u

static char s_root[PATH_MAX_LEN];
static char s_said[CHECK_SAID];
static VerbaLinea s_line;

void reddo_said(const ReddoCfg *args)
{
    mmgr_line_put(&s_line, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    mmgr_line_put(&s_line, args->text);
    return 1;
}

static const char s_one[] =
    "skeleton one\nsize 16 16\nfps 2\nbone root\nslot root.box attachment square\nskin default\n"
    "attachment root.box.square region\nrect 0 0 8 8 color ff0000ff\nend\nend\n"
    "animation move\ntime 0\nroot.translate(px 0 0)\ntime 1\nroot.translate(px 4 0)\nend\n";
static const char s_two[] =
    "skeleton two\nsize 16 16\nfps 2\nbone root\nslot root.box attachment square\nskin default\n"
    "attachment root.box.square region\nrect 0 0 4 4 color 00ff00ff\nend\nend\n"
    "animation move\ntime 0\nroot.translate(px 0 0)\ntime 1\nroot.translate(px 2 0)\nend\n";

// the path `relative` in the folder of the check into `path`
static void path_of(const char *relative, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, relative);
    (void)mmgr_line_finish(&line);
}

static void text_written(const char *relative, const char *text)
{
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    check_that(
        platform_file_written(path, text, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_SAID)),
        relative);
}

// 1 where the file `relative` has bytes. The file goes, and thus the next look sees the next export alone
static int file_took(const char *relative)
{
    char path[PATH_MAX_LEN];
    unsigned long long size = 0ULL;
    path_of(relative, path);
    const int there = platform_file_size(path, &size) && (size != 0ULL);
    return there && platform_file_removed(path);
}

// 1 where the last run said the text `part`
static int said_has(const char *part)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = CHECK_SAID);
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_said, .cap = CHECK_SAID, .other = part, .other_len = length)
               ? 1
               : 0;
}

// `reddo export` on the skeleton `input` and the output `out` in the folder of the check, EMBED_NULL for neither. A
// `word` with a dot is a settings file there. The answer is the exit of the program
// the change of the next export for its option --set, EMBED_NULL for none
static char *s_change;
// 1 for the option --export-all of the next export
static int s_every;

static int exported(const char *input, const char *out, const char *word)
{
    static char s_paths[3][PATH_MAX_LEN];
    char program[] = "reddo";
    char name[] = "export";
    char plain[] = "json+pack";
    const int filed =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = word, .cap = PATH_MAX_LEN, .byte = '.') != EMBED_NULL;
    char set[] = "--set";
    char every[] = "--export-all";
    char *words[7] = {program, name, EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL};
    int count = 2;
    if (input != EMBED_NULL)
    {
        path_of(input, s_paths[0]);
        path_of(out, s_paths[1]);
        words[2] = s_paths[0];
        words[3] = s_paths[1];
        count = 4;
    }
    path_of(word, s_paths[2]);
    words[count] = filed ? s_paths[2] : plain;
    s_line = mmgr_line_over(s_said, EMBED_SIZEOF(s_said));
    // a check gives one of the two options at most
    words[count + 1] = s_every ? every : set;
    words[count + 2] = s_change;
    const ReddoWordsCfg given = {(s_change != EMBED_NULL) ? (count + 3) : (count + 1 + s_every), words};
    const int answer = reddo_exported(&given);
    (void)mmgr_line_finish(&s_line);
    return answer;
}

// a settings file `relative` of the class `class_word` with the members `members`, and the paths `input` and `out` in
// the folder of the check
static void settings_written(const char *relative, const char *class_word, const char *members, const char *input,
                             const char *out)
{
    char text[CHECK_SAID];
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "{\"class\":\"");
    mmgr_line_put(&line, class_word);
    mmgr_line_put(&line, "\",");
    mmgr_line_put(&line, members);
    mmgr_line_put(&line, "\"output\":\"");
    path_of(out, path);
    mmgr_line_put(&line, path);
    mmgr_line_put(&line, "\",\"input\":\"");
    path_of(input, path);
    mmgr_line_put(&line, path);
    mmgr_line_put(&line, "\"}");
    (void)mmgr_line_finish(&line);
    text_written(relative, text);
}

static void one_checked(void)
{
    check_that((exported("in/one.skeleton", "data", "json") == 0) && file_took("data/one.json"),
               "a skeleton exports as a JSON into a folder");
    text_written("png.export.json", "{\"class\":\"export-png\",\"animationType\":\"all\",\"fps\":2}");
    check_that((exported("in/one.skeleton", "frames", "png.export.json") == 0) && file_took("frames/move_0.png") &&
                   file_took("frames/move_1.png"),
               "the frames of a skeleton go into the folder");
    text_written("gif.export.json", "{\"class\":\"export-gif\",\"animationType\":\"all\",\"fps\":2}");
    check_that((exported("in/one.skeleton", "gifs/play.gif", "gif.export.json") == 0) && file_took("gifs/play.gif"),
               "an output with the end of its format is the path of the file");
}

// 1 where the file `relative` has the text `part`. The file goes
static int file_said(const char *relative, const char *part)
{
    static char s_read[CHECK_SAID];
    char path[PATH_MAX_LEN];
    unsigned long long got = 0ULL;
    path_of(relative, path);
    const int read = platform_file_read(path, s_read, EMBED_SIZEOF(s_read) - 1u, &got);
    s_read[read ? got : 0ULL] = '\0';
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = CHECK_SAID);
    const int has =
        EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_read, .cap = CHECK_SAID, .other = part, .other_len = length)
            ? 1
            : 0;
    return file_took(relative) && has;
}

// an animation with `export false`, which an export leaves out until --export-all
static void every_checked(void)
{
    text_written("kept.skeleton", "skeleton kept\nsize 4 4\nfps 2\nbone root\nanimation shown\ntime 0\n"
                                  "root.rotate(deg 1)\nend\nanimation behind export false\ntime 0\n"
                                  "root.rotate(deg 5)\nend\n");
    check_that((exported("kept.skeleton", "kept", "json") == 0) && !file_said("kept/kept.json", "behind"),
               "an animation with no export stays out");
    s_every = 1;
    check_that((exported("kept.skeleton", "kept", "json") == 0) && file_said("kept/kept.json", "behind"),
               "the option --export-all exports it too");
    s_every = 0;
}

// the output of a settings file with no root is a path from the folder of the skeleton
static void beside_checked(void)
{
    char text[CHECK_SAID];
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    path_of("in/one.skeleton", path);
    mmgr_line_put(&line, "{\"class\":\"export-json\",\"packAtlas\":{},\"output\":\"../beside\",\"input\":\"");
    mmgr_line_put(&line, path);
    mmgr_line_put(&line, "\"}");
    (void)mmgr_line_finish(&line);
    text_written("beside.export.json", text);
    check_that((exported(EMBED_NULL, EMBED_NULL, "beside.export.json") == 0) && file_took("beside/one.json"),
               "an output with no root goes from the folder of the skeleton");
}

static void folder_checked(void)
{
    char quick[] = "fps=8";
    char wrong[] = "fsp=1";
    s_change = quick;
    check_that((exported("in/one.skeleton", "quick", "png.export.json") == 0) && file_took("quick/move_0.png") &&
                   file_took("quick/move_3.png"),
               "the option --set changes a member of the settings file");
    s_change = wrong;
    check_that((exported("in/one.skeleton", "quick", "png.export.json") == 1) && said_has("fsp=1"),
               "a change with a name that Spine does not have is a refusal");
    s_change = EMBED_NULL;
    check_that((exported("in", "all", "json") == 0) && file_took("all/one.json") && file_took("all/two.json"),
               "a folder exports each skeleton in it, and no other file");
    check_that((exported("in", "drawn", "png.export.json") == 0) && file_took("drawn/one/move_0.png") &&
                   file_took("drawn/two/move_0.png"),
               "the images of each skeleton go into a folder with its name");
    text_written("two.export.json", "{\"class\":\"export-gif\",\"animationType\":\"all\",\"skeletonType\":\"single\","
                                    "\"skeleton\":\"two\",\"fps\":2}");
    check_that((exported("in", "chosen", "two.export.json") == 0) && file_took("chosen/two/two.gif") &&
                   !file_took("chosen/one/one.gif"),
               "the skeleton that the settings name exports alone");
}

static void settings_checked(void)
{
    settings_written("own.export.json", "export-png", "\"animationType\":\"all\",\"fps\":2,", "in/one.skeleton",
                     "own/run-");
    check_that((exported(EMBED_NULL, EMBED_NULL, "own.export.json") == 0) && file_took("own/run-move_0.png"),
               "a settings file alone gives the skeleton and the begin of each path");
    settings_written("each.export.json", "export-json", "\"packAtlas\":{},", "in", "each");
    check_that((exported(EMBED_NULL, EMBED_NULL, "each.export.json") == 0) && file_took("each/one.json") &&
                   file_took("each/two.json"),
               "the input of a settings file can be a folder");
}

// two skeletons of one name, in files of two names
static void alike_checked(void)
{
    check_that((exported("same", "same_out", "json") == 1) && said_has("b.skeleton") && !said_has("a.skeleton") &&
                   file_took("same_out/one.json"),
               "a second skeleton of one name is a refusal, and the file of the first one stays");
    check_that((exported("same", "same_drawn", "png.export.json") == 0) && file_took("same_drawn/a/move_0.png") &&
                   file_took("same_drawn/b/move_0.png"),
               "the images of two skeletons of one name go into two folders");
}

static void refused_checked(void)
{
    check_that((exported(EMBED_NULL, EMBED_NULL, "json") == 1) && said_has("json+pack"),
               "a word with no paths is a refusal");
    check_that((exported(EMBED_NULL, EMBED_NULL, "png.export.json") == 1) && said_has("png.export.json"),
               "a settings file with no input is a refusal");
    char path[PATH_MAX_LEN];
    path_of("bare", path);
    (void)platform_folders_made(path, 0755u);
    check_that((exported("bare", "none", "json") == 1) && said_has("bare"), "a folder with no skeleton is a refusal");
    text_written("in/bad.skeleton", "skeleton bad\nbone\n");
    check_that((exported("in", "rest", "json") == 1) && said_has("bad.skeleton:2") && file_took("rest/one.json") &&
                   file_took("rest/two.json") && !file_took("rest/bad.json"),
               "a skeleton that does not read does not stop the others");
}

int program_main(int argument_count, char **argument_values)
{
    (void)argument_count;
    (void)argument_values;
    (void)pool_made(POOL_BYTES);
    check_folder("reddo_export", s_root);
    // a JSON takes a back slash as an escape, and each system takes a slash
    char *back = EMBED_NULL;
    while ((back = (char *)EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = s_root, .cap = PATH_MAX_LEN, .byte = '\\')) !=
           EMBED_NULL)
    {
        *back = '/';
    }
    char path[PATH_MAX_LEN];
    path_of("in", path);
    (void)platform_folders_made(path, 0755u);
    text_written("in/two.skeleton", s_two);
    text_written("in/one.skeleton", s_one);
    text_written("in/note.txt", "a note\n");
    path_of("same", path);
    (void)platform_folders_made(path, 0755u);
    text_written("same/a.skeleton", s_one);
    text_written("same/b.skeleton", s_one);
    const embed_word before = mmgr_owner_in_use(g_reddo_owner);
    one_checked();
    every_checked();
    beside_checked();
    folder_checked();
    settings_checked();
    alike_checked();
    refused_checked();
    check_that(mmgr_owner_in_use(g_reddo_owner) == before, "each cell of the exports goes back");
    return check_ended();
}
