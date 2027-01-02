// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// web_files_test.c: the check of the files of a page of the web player (web_files.h). A page writes its files too, as a
// shadow does (shadow.h), and thus a file grows, gets shorter and goes
#include "../../../../../../includes/reddo/web/web_files.c"
#include "../../../check/check.h"

// whether the file `path` of the page has the `size` bytes at `bytes`
static int file_is(const char *path, const char *bytes, embed_word size)
{
    const WebFile *const file = EMBED_CALL(web_files.found, WebFilesCfg, .path = path);
    return (file != EMBED_NULL) && (file->size == size) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = file->bytes, .other = bytes, .bytes = size) == 0);
}

static int written(const char *path, embed_word at, const char *bytes, embed_word size)
{
    return EMBED_CALL(web_files.written, WebFilesCfg, .path = path, .data = bytes, .at = at, .size = size,
                      .owner = g_program_owner);
}

// the names of a list, one after the other, with a slash after that of a folder
static void listed(void *context, const char *name, int folder)
{
    // Explicit cast reads the context as the line that the check gave
    VerbaLinea *const line = (VerbaLinea *)context;
    mmgr_line_put(line, name);
    mmgr_line_put(line, folder ? "/ " : " ");
}

static void writes_checked(void)
{
    check_that(written("page/one", 0u, "abc", 3u) && file_is("page/one", "abc", 3u), "a write makes a new file");
    check_that(written("page/one", 3u, "defgh", 5u) && file_is("page/one", "abcdefgh", 8u), "a file grows at its end");
    check_that(written("page/one", 2u, "XY", 2u) && file_is("page/one", "abXYefgh", 8u), "a write goes over old bytes");
    check_that(written("page/one", 10u, "z", 1u) && file_is("page/one", "abXYefgh\0\0z", 11u),
               "the bytes before a later write are 0");
    check_that(EMBED_CALL(web_files.cut, WebFilesCfg, .path = "page/one", .size = 4u) &&
                   file_is("page/one", "abXY", 4u),
               "a cut keeps the first bytes");
    check_that(!EMBED_CALL(web_files.cut, WebFilesCfg, .path = "page/one", .size = 5u), "a cut past the end refuses");
    check_that(!written("", 0u, "a", 1u), "a file with no path refuses");
}

static void folders_checked(void)
{
    char names[256];
    VerbaLinea line = mmgr_line_over(names, EMBED_SIZEOF(names));
    const int made = written("page/art/a", 0u, "a", 1u) && written("page/two", 0u, "b", 1u) &&
                     written("page/art/b", 0u, "c", 1u) && written("page/artful/c", 0u, "d", 1u);
    const int there = EMBED_CALL(web_files.listed, WebFilesCfg, .path = "page", .each = listed, .context = &line);
    check_that(made && there && (mmgr_line_finish(&line) != 0u), "a folder gives its files");
    check_text(names, line.at, "one art/ two artful/ ", "a folder inside is there once, wherever its files stand");
}

static void removal_checked(void)
{
    const unsigned int rows = s_files_count;
    check_that(EMBED_CALL(web_files.removed, WebFilesCfg, .path = "page/two") &&
                   (EMBED_CALL(web_files.found, WebFilesCfg, .path = "page/two") == EMBED_NULL),
               "a file goes");
    check_that(!EMBED_CALL(web_files.removed, WebFilesCfg, .path = "page/two"), "a file that went does not go again");
    check_that(written("page/three", 0u, "new", 3u) && (s_files_count == rows) && file_is("page/three", "new", 3u),
               "a new file takes the row of one that went");
}

int program_main(int argument_count, char **argument_values)
{
    (void)argument_count;
    (void)argument_values;
    (void)pool_made(POOL_BYTES);
    writes_checked();
    folders_checked();
    removal_checked();
    return check_ended();
}
