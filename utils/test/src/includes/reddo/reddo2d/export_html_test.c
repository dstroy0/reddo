// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_html_test.c: the export of HTML against its page. The checks read the place of the page, its files, its
// settings and its refusals. web_player_test.mjs checks the player itself
#include "../../../check/check.h"
#include "base/system_calls/command_line_base_calls.h"
#include "codecs/base64/base64.h"
#include "platform/platform.h"
#include "reddo/reddo2d/export_internal.h"

// the room of a page of the check, and of a line of it in base64
#define CHECK_PAGE (8u << 20u)
#define CHECK_CODED 4096u

static char s_root[PATH_MAX_LEN];
static char s_page[CHECK_PAGE];
static unsigned long long s_size;
static Reddo2dExportSettings s_settings;
static Reddo2dSheet s_sheet;
static unsigned int s_line;
static unsigned int s_step;

// a skeleton with an image in a folder, and one that no attachment shows beside it
static const char s_text[] =
    "skeleton box\nsize 40 40\nfps 10\nimages pics\naudio sounds\nbone root\nslot root.a attachment square\n"
    "skin default\nattachment root.a.square region path in/red width 8 height 8\nend\nskin blue\nend\n"
    "event step audio far/step\nevent again audio far/step\nevent idle audio idle\n"
    "animation move\ntime 0\nevent step\nevent again\nroot.translate(px 0 0)\nend\n"
    "animation still\ntime 0\nroot.translate(px 0 0)\nend\n";
// the same with an image that is on no disk, at the line 8
static const char s_lost[] = "skeleton box\nsize 40 40\nfps 10\nimages pics\nbone root\nslot root.a attachment square\n"
                             "skin default\nattachment root.a.square region path gone width 8 height 8\nend\n";

// a sound that is on no disk, at the line 5
static const char s_silent[] = "skeleton box\nsize 40 40\nfps 10\nbone root\nevent step audio gone\n"
                               "animation move\ntime 0\nevent step\nend\n";

// the path of `relative` in the folder of the check into `path`
static void path_of(const char *relative, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, relative);
    (void)mmgr_line_finish(&line);
}

static embed_word length_of(const char *text)
{
    return EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_PAGE);
}

static void file_put(const char *relative, const char *text)
{
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    check_that(platform_file_written(path, text, length_of(text)) != 0, "a file of the check writes");
}

// the page `relative` read: 1 where it is there
static int page_read(const char *relative)
{
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    s_size = 0ULL;
    const int whole = platform_file_read(path, s_page, CHECK_PAGE - 1u, &s_size);
    s_page[whole ? s_size : 0ULL] = '\0';
    return whole;
}

static int page_has(const char *text)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_page, .cap = (embed_word)s_size, .other = text,
                      .other_cap = CHECK_CODED);
}

// 1 where the page has the line of the name `name` and of `text`, each in base64
static int page_pairs(const char *name, const char *text)
{
    char line[CHECK_CODED];
    const char *const parts[2] = {name, text};
    embed_word at = 0u;
    for (unsigned int part = 0u; part < 2u; part += 1u)
    {
        // Explicit cast reads the text as its bytes
        const long long coded = base64_encode(&(EngineBytesRequest){.in = (const unsigned char *)parts[part],
                                                                    .in_bytes = length_of(parts[part]),
                                                                    .out = (unsigned char *)line + at,
                                                                    .out_capacity = CHECK_CODED - at - 2u});
        // the room holds each line of the check, and a count is not below 0
        at += (coded > 0) ? (embed_word)coded : 0u;
        line[at] = (part == 0u) ? ' ' : '\n';
        at += 1u;
    }
    line[at] = '\0';
    return page_has(line);
}

// the skeleton `text` exported to `out` in the folder of the check
static unsigned int exported(const char *text, const char *out)
{
    static const unsigned int s_pins[1] = {0u};
    char path[PATH_MAX_LEN];
    path_of(out, path);
    // a text of the check is a few hundred bytes
    return EMBED_CALL(reddo2d_export.ran, Reddo2dExportCfg, .text = text, .length = (unsigned int)length_of(text),
                      .folder = s_root, .out = path, .settings_read = &s_settings, .animation = 1u, .skin = 1u,
                      .pins_read = s_pins, .pins = 1u, .sheet = &s_sheet, .owner = g_view_owner, .line_out = &s_line,
                      .step_out = &s_step);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("export_html", s_root);
    char inner[PATH_MAX_LEN];
    path_of("pics/in", inner);
    (void)platform_folders_made(inner, 0755u);
    // the export puts the bytes of an image in the page as they are
    file_put("pics/in/red.png", "the bytes of an image");
    path_of("sounds/far", inner);
    (void)platform_folders_made(inner, 0755u);
    file_put("sounds/far/step.wav", "the bytes of a sound");
    file_put("sounds/idle.wav", "a sound that nothing plays");
    file_put("pics/other.png", "an image that nothing shows");
    EMBED_CALL(reddo2d_export_settings.begun, Reddo2dExportSettingsCfg, .settings = &s_settings,
               .format = REDDO2D_FORMAT_HTML);
    if (bundled_web_parts_count() < 2u)
    {
        check_that(exported(s_text, "") == REDDO2D_WEB_MISSING, "a program with no web player refuses the export");
        return check_ended();
    }
    check_that((exported(s_text, "") == REDDO2D_READ) && page_read("box.html"),
               "a folder takes a page with the name of the skeleton");
    check_that(page_pairs("page/skeleton", s_text), "the page has the text of the skeleton");
    check_that(page_pairs("page/pics/in/red.png", "the bytes of an image"), "the page has an image that shows");
    check_that(page_pairs("page/sounds/far/step.wav", "the bytes of a sound") &&
                   !page_pairs("page/sounds/idle.wav", "a sound that nothing plays"),
               "the page has the sound of a key, and no sound that nothing plays");
    check_that((exported(s_silent, "silent.html") == REDDO2D_UNREAD) && (s_line == 5u),
               "a sound that is on no disk is a refusal at the line of its event");
    check_that((exported(s_text, "") == REDDO2D_READ) && page_read("box.html"), "the page writes again");
    check_that(!page_pairs("page/pics/other.png", "an image that nothing shows"),
               "an image that nothing shows stays out");
    check_that(page_pairs("animation", "still") && page_pairs("skin", "blue") && page_pairs("pin", "default"),
               "the page starts with the animation, the skin and the pinned skins");
    check_that(!page_has("<!--parts-->") && page_has("id=\"module\"") && page_has("</html>"), "the page is whole");
    check_that(!page_pairs("background", "#102030"), "a transparent page has no background");
    s_settings.has_background = 1u;
    s_settings.background = 0xff102030u;
    check_that((exported(s_text, "shown") == REDDO2D_READ) && page_read("shown.html") &&
                   page_pairs("background", "#102030"),
               "a path takes the end of a page, and the page has its background");
    check_that((exported(s_text, "named.html") == REDDO2D_READ) && page_read("named.html"),
               "a path with its end stays as it is");
    check_that((exported(s_lost, "") == REDDO2D_NAME_UNKNOWN) && (s_line == 8u),
               "an image on no disk is a refusal at its attachment");
    check_that(exported("skeleton box\nnothing\n", "") != REDDO2D_READ, "a text that does not read is a refusal");
    return check_ended();
}
