// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_pack_test.c: the words `pack` and `unpack` of reddo (ui/reddo/reddo_pack.c) on a folder of its own. A folder of
// two images packs under a name, and with a settings file and changes of it. The atlas unpacks into the same images.
// Words that name no pack, and files that do not read, are refusals.
//
// The check has the source of the words, as a run of reddo reads its words one time
#include "../../../../../includes/reddo/reddo2d/png_write.h"
#include "../../../../../ui/reddo/reddo_pack.c"
#include "../../check/check.h"
#include "platform/platform.h"

// the bytes of the texts of one run at most, the sides of an image, and the words of one run at most
#define CHECK_SAID 8192u
#define CHECK_SIDE 16u
#define CHECK_WORDS 16u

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

// the path `relative` in the folder of the check into `path`
static void path_of(const char *relative, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, relative);
    (void)mmgr_line_finish(&line);
}

static void folder_made(const char *relative)
{
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    (void)platform_folders_made(path, 0755u);
}

static void text_written(const char *relative, const char *text)
{
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    check_that(
        platform_file_written(path, text, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_SAID)),
        relative);
}

// 1 where the file `relative` has the text `part`
static int file_has(const char *relative, const char *part)
{
    static char s_read[CHECK_SAID];
    char path[PATH_MAX_LEN];
    unsigned long long got = 0ULL;
    path_of(relative, path);
    return platform_file_read(path, s_read, EMBED_SIZEOF(s_read), &got) &&
           (EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_read, .cap = (embed_word)got, .other = part,
                       .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = CHECK_SAID)) !=
            EMBED_FALSE);
}

static int file_there(const char *relative)
{
    char path[PATH_MAX_LEN];
    unsigned long long size = 0ULL;
    path_of(relative, path);
    return platform_file_size(path, &size) && (size != 0ULL);
}

// 1 where the last run said the text `part`
static int said_has(const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_said, .cap = CHECK_SAID, .other = part,
                      .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = CHECK_SAID)) !=
           EMBED_FALSE;
}

// The words of `given`, with a blank between two, run as those of a command line after `reddo` and `name`. A word that
// starts with a slash is a path in the folder of the check. The answer is the exit of the program
static int ran(int (*word)(const ReddoWordsCfg *args), const char *name, const char *given)
{
    static char s_texts[CHECK_WORDS][PATH_MAX_LEN];
    char *words[CHECK_WORDS];
    int count = 2;
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_texts[0], .src = "reddo", .cap = PATH_MAX_LEN);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_texts[1], .src = name, .cap = PATH_MAX_LEN);
    for (const char *at = given; (*at != 0) && (count < (int)CHECK_WORDS); count += 1)
    {
        const embed_word length =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = at, .cap = CHECK_SAID, .other = " ");
        VerbaLinea line = mmgr_line_over(s_texts[count], PATH_MAX_LEN);
        mmgr_line_put(&line, (*at == '/') ? s_root : "");
        (void)mmgr_line_put_n(&line, at, length);
        (void)mmgr_line_finish(&line);
        at += length;
        at += (*at == ' ') ? 1 : 0;
    }
    for (int at = 0; at < count; at += 1)
    {
        words[at] = s_texts[at];
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &s_words, .val = 0, .bytes = EMBED_SIZEOF(s_words));
    s_line = mmgr_line_over(s_said, EMBED_SIZEOF(s_said));
    const int answer = word(&(ReddoWordsCfg){.count = count, .words = words});
    (void)mmgr_line_finish(&s_line);
    return answer;
}

static int packed(const char *given)
{
    return ran(reddo_packed, "pack", given);
}

static int unpacked(const char *given)
{
    return ran(reddo_unpacked, "unpack", given);
}

// a PNG `relative` of one color
static void image_written(const char *relative, Color color)
{
    static Color s_pixels[CHECK_SIDE * CHECK_SIDE];
    for (unsigned int at = 0u; at < (CHECK_SIDE * CHECK_SIDE); at += 1u)
    {
        s_pixels[at] = color;
    }
    const Raster own = {.width = CHECK_SIDE, .height = CHECK_SIDE, .pixels = s_pixels};
    const Raster *const raster = &own;
    static unsigned char s_bytes[CHECK_SAID];
    char path[PATH_MAX_LEN];
    unsigned long long size = 0ULL;
    path_of(relative, path);
    const unsigned int answer = EMBED_CALL(reddo2d_png.written, Reddo2dPngCfg, .width = raster->width,
                                           .height = raster->height, .raster = raster, .out = s_bytes,
                                           .room = EMBED_SIZEOF(s_bytes), .size_out = &size, .owner = g_view_owner);
    (void)((answer == REDDO2D_READ) && platform_file_written(path, s_bytes, size));
}

static void packed_checked(void)
{
    check_that((packed("/images /named ui") == 0) && file_there("named/ui.png") && file_has("named/ui.atlas", "red") &&
                   file_has("named/ui.atlas", "deep/green"),
               "a name packs each image of the folder and of the folders in it");
    text_written("small.json", "{\"paddingX\":0,\"paddingY\":0,\"scale\":[0.5]}");
    check_that((packed("/images /filed /small.json") == 0) && file_has("filed/small.atlas", "bounds:0,0,8,8"),
               "a settings file gives its values, and the atlas has the name of the file");
    check_that((packed("/images /filed /small.json own") == 0) && file_there("filed/own.atlas"),
               "a name after a settings file is the name of the atlas");
    check_that((packed("/images /set ui --set scale=[0.25] --set premultiplyAlpha=false") == 0) &&
                   !file_has("set/ui.atlas", "pma:true") && file_has("set/ui.atlas", ",4,4"),
               "each --set changes one member of the settings");
}

static void projects_checked(void)
{
    static const char s_skeleton[] = "skeleton one\nsize 16 16\nimages images\nbone root\n"
                                     "slot root.box attachment red\nskin default\n"
                                     "attachment root.box.red mesh path red width 16 height 16\n"
                                     "uvs 0 0 0.5 0 0.5 1\ntriangles 0 1 2\nvertices 0 0 8 0 8 16\nend\nend\n";
    text_written("one.skeleton", s_skeleton);
    text_written("two.skeleton", s_skeleton);
    check_that((packed("/images /project ui --project /one.skeleton") == 0) && file_has("project/ui.atlas", "red\n"),
               "a skeleton gives the boxes of its meshes");
    check_that((packed("/images /wild ui --project /*.skeleton") == 0) && (s_words.projects_count == 2u) &&
                   file_there("wild/ui.atlas"),
               "a path with a wildcard gives each skeleton of the folder");
    check_that(packed("/images /none ui --project /*.nothing") == 2, "a wildcard with no file is a refusal");
}

static void unpacked_checked(void)
{
    check_that((unpacked("/named/ui.atlas /back") == 0) && file_there("back/red.png") &&
                   file_there("back/deep/green.png"),
               "each image of the atlas goes back into its folder");
    check_that((unpacked("/named/ui.atlas /paged /named --unpremultiply") == 0) && (s_words.straight == 1u) &&
                   file_there("paged/red.png"),
               "the pages can be in a folder of their own, with straight colors");
}

static void refused_checked(void)
{
    check_that((packed("/images /out") == 2) && said_has("reddo pack"), "a pack with no name says its usage");
    check_that((packed("/images /out ui own more") == 2) && said_has("reddo pack"),
               "a pack with a word too many says its usage");
    check_that((packed("/images /out ui --set") == 2) && (packed("/images /out ui --project") == 2),
               "an option with no value says the usage");
    check_that(packed("/images /out ui --unpremultiply") == 2, "an option of unpack is none of pack");
    check_that((packed("/images /out ui --set nothing=1") == 1) && said_has("nothing=1: "),
               "a change of no member says the change and the reason");
    text_written("bad.json", "{\n\"scale\": nothing }");
    check_that((packed("/images /out /bad.json") == 1) && said_has("bad.json:2: "),
               "a settings file that does not read says its line");
    check_that((packed("/not_there /out ui") == 1) && said_has("not_there"),
               "a folder that is not there says its path");
    check_that((unpacked("/named/ui.atlas") == 2) && said_has("reddo unpack"),
               "an unpack with no folder says its usage");
    check_that(unpacked("/named/ui.atlas /out --set pma=true") == 2, "an option of pack is none of unpack");
    check_that((unpacked("/not_there.atlas /out") == 1) && said_has("not_there.atlas"),
               "an atlas that is not there says its path");
}

int program_main(int argument_count, char **argument_values)
{
    (void)argument_count;
    (void)argument_values;
    (void)pool_made(POOL_BYTES);
    check_folder("reddo_pack", s_root);
    folder_made("images/deep");
    image_written("images/red.png", 0xffff0000u);
    image_written("images/deep/green.png", 0xff00ff00u);
    const embed_word before = mmgr_owner_in_use(g_reddo_owner);
    packed_checked();
    projects_checked();
    unpacked_checked();
    refused_checked();
    check_that(mmgr_owner_in_use(g_reddo_owner) == before, "each cell of the packs goes back");
    return check_ended();
}
