// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_asset_package.c: the run-time packages of RPG Maker, the RTP. They are folders on the computer with the images
// that come with RPG Maker. A project can use an image of theirs with no copy of its own.
//
// The search goes through these folders, in this order:
// - the folder of `--rtp` of an import;
// - each folder of the variables of the environment that the player of EasyRPG reads, with a semicolon between two;
// - for XP, VX and VX Ace, the folder of each name that `Game.ini` of the project gives. It is in the common files
//   of Windows, in `Enterbrain` and then the folder of an engine.
#include "../../includes/reddo/reddo2d/statement.h"
#include "base/system_calls/command_line_base_calls.h"
#include "reddo.h"

// the start of a path of XP, VX or VX Ace, which goes up from the folder of the data
#define PACKAGE_UP "../"
// the bytes of a variable of the environment at most, with the zero at its end
#define PACKAGE_VARIABLE 4096u

// the variables with the folders of 2000, those of 2003, and those of each version
static const char *const s_variables[] = {"RPG2K_RTP_PATH", "RPG2K3_RTP_PATH", "RPG_RTP_PATH"};
// the variables with the folder of the common files, and the folders of the engines of XP, VX and VX Ace
static const char *const s_commons[] = {"CommonProgramFiles(x86)", "CommonProgramFiles"};
static const char *const s_engines[] = {"/Enterbrain/RGSS/", "/Enterbrain/RGSS2/", "/Enterbrain/RGSS3/"};
#define PACKAGE_COUNT(table) ((unsigned int)(EMBED_SIZEOF(table) / EMBED_SIZEOF((table)[0])))

// the folder of the word `--rtp` of the run, which the words of the program keep
static const char *s_folder;

void reddo_asset_package_set(const char *folder)
{
    s_folder = folder;
}

// A file of a package: its path inside the folder of the package, and its end
typedef struct
{
    const char *own;
    const char *end;
} PackageFile;

// Whether the folder of the first `length` bytes at `folder`, then `inside`, has the file, with its path into `whole`
static int package_has(const char *folder, embed_word length, StatementWord inside, const PackageFile *file,
                       char *whole)
{
    unsigned long long size = 0ULL;
    VerbaLinea line = mmgr_line_over(whole, PATH_MAX_LEN);
    (void)mmgr_line_put_n(&line, folder, length);
    (void)mmgr_line_put_n(&line, inside.text, inside.length);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, file->own);
    mmgr_line_put(&line, file->end);
    return (length != 0u) && (mmgr_line_finish(&line) != 0u) && platform_file_size(whole, &size);
}

// whether a folder of the list `list` has the file, with its path into `whole`
static int package_listed(const char *list, embed_word length, const PackageFile *file, char *whole)
{
    int found = 0;
    embed_word at = 0u;
    while (!found && (at < length))
    {
        const embed_word own =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = list + at, .cap = length - at, .other = ";");
        found = package_has(list + at, own, (StatementWord){"", 0u}, file, whole);
        at += own + 1u;
    }
    return found;
}

// whether the package `name` of an engine has the file, with its path into `whole`
static int package_named(StatementWord name, const PackageFile *file, char *whole)
{
    int found = 0;
    for (unsigned int at = 0u; !found && (at < (PACKAGE_COUNT(s_commons) * PACKAGE_COUNT(s_engines))); at += 1u)
    {
        char common[PATH_MAX_LEN];
        char folder[PATH_MAX_LEN];
        VerbaLinea line = mmgr_line_over(folder, EMBED_SIZEOF(folder));
        const int is =
            platform_environment(s_commons[at / PACKAGE_COUNT(s_engines)], common, EMBED_SIZEOF(common)) != 0ULL;
        if (is)
        {
            mmgr_line_put(&line, common);
            mmgr_line_put(&line, s_engines[at % PACKAGE_COUNT(s_engines)]);
            found = package_has(folder, mmgr_line_finish(&line), name, file, whole);
        }
    }
    return found;
}

// Whether a package that `Game.ini` of the project names has the file, with its path into `whole`. The data of the
// project is in the folder `data`. A key `RTP`, or `RTP1` to `RTP3`, has the name of a package
static int package_chosen(const char *data, const PackageFile *file, char *whole)
{
    char path[PATH_MAX_LEN];
    char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, data);
    mmgr_line_put(&line, "/../Game.ini");
    if ((mmgr_line_finish(&line) == 0u) || (reddo_asset_read(path, &bytes, &size) != REDDO2D_READ))
    {
        return 0;
    }
    int found = 0;
    // a file that reads is below REDDO2D_FILE_BYTES
    const embed_word end = (embed_word)size;
    for (embed_word at = 0u; !found && (at < end);)
    {
        const char *const row = bytes + at;
        const embed_word length =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = row, .cap = end - at, .other = "\r\n");
        const embed_word key = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = row, .cap = length, .other = "=");
        const int names = ((key == 3u) || (key == 4u)) &&
                          (EMBED_CALL(memor.cmp, MemoriaCfg, .src = row, .other = "RTP", .bytes = 3u) == 0);
        if (names && ((key + 1u) < length))
        {
            // a row of a file is below REDDO2D_FILE_BYTES
            found = package_named((StatementWord){row + key + 1u, (unsigned int)(length - key - 1u)}, file, whole);
        }
        at += length + 1u;
    }
    g_platform_guard->buf_release(bytes, g_reddo_owner);
    return found;
}

int reddo_asset_package_found(const char *data, const char *path, const char *end, char *whole)
{
    const int ruby =
        EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = path, .cap = PATH_MAX_LEN, .other = PACKAGE_UP) != 0;
    const PackageFile file = {ruby ? (path + EMBED_SIZEOF(PACKAGE_UP) - 1u) : path, end};
    int found = (s_folder != EMBED_NULL) &&
                package_has(s_folder, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_folder, .cap = PATH_MAX_LEN),
                            (StatementWord){"", 0u}, &file, whole);
    for (unsigned int at = 0u; !found && (at < PACKAGE_COUNT(s_variables)); at += 1u)
    {
        char list[PACKAGE_VARIABLE];
        // the length is below PACKAGE_VARIABLE
        const embed_word length = (embed_word)platform_environment(s_variables[at], list, EMBED_SIZEOF(list));
        found = package_listed(list, length, &file, whole);
    }
    return found || (ruby && package_chosen(data, &file, whole));
}
