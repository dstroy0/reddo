// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_map_text.c: the files of Tiled at the command line. `reddo import level.tmx` writes the map text `level.map`
// beside its file (map_text.h). A TSX gives a `.tileset`, and a TX gives a `.template`. `reddo export level.map
// <folder> tiled` writes the file of Tiled into the folder.
//
// An import goes through the record `<file>.import` beside its file (import_record.h). Thus a map text that a person
// changed stays, and the new one goes beside it. The record has the whole name of the file, as a map and a tileset can
// have one name with two ends
#include "../../includes/reddo/reddo2d/import_record.h"
#include "../../includes/reddo/reddo2d/map_text.h"
#include "base/system_calls/command_line_base_calls.h"
#include "reddo.h"
#include "reddo_started.h"

// the ends of the names of the files of Tiled and of the map texts, each at the code of its root
static const char *const s_tiled_ends[] = {".tmx", ".tsx", ".tx"};
static const char *const s_text_ends[] = {".map", ".tileset", ".template"};
#define MAP_TEXT_ENDS (EMBED_SIZEOF(s_text_ends) / EMBED_SIZEOF(s_text_ends[0]))
_Static_assert((MAP_TEXT_ENDS == (REDDO2D_MAP_TEXT_TEMPLATE + 1u)) &&
                   (EMBED_SIZEOF(s_tiled_ends) == EMBED_SIZEOF(s_text_ends)),
               "each root of a map text must have its two ends");

// The place of the end of the path `path` among the ends `ends`, REDDO2D_NONE for none of them
static unsigned int map_end_found(const char *path, const char *const *ends)
{
    unsigned int found = REDDO2D_NONE;
    for (unsigned int at = 0u; at < MAP_TEXT_ENDS; at += 1u)
    {
        found = reddo_path_ends(path, ends[at]) ? at : found;
    }
    return found;
}

int reddo_map_is(const char *path, int text)
{
    return map_end_found(path, text ? s_text_ends : s_tiled_ends) != REDDO2D_NONE;
}

// The file at `path` read whole into a cell, which goes into `bytes` for the caller to give back, with its size into
// `size`. The answer is REDDO2D_READ, or a refusal with no cell
static unsigned int map_file_read(const char *path, char **bytes, unsigned long long *size)
{
    *bytes = EMBED_NULL;
    if (!platform_file_size(path, size))
    {
        return REDDO2D_UNREAD;
    }
    if (*size >= REDDO2D_FILE_BYTES)
    {
        return REDDO2D_TOO_LARGE;
    }
    // a file below its bound has a size that an embed_word holds
    char *const cell = (char *)g_platform_guard->temporary_buf_alloc((embed_word)*size + 1u, g_reddo_owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    if (!platform_file_read(path, cell, *size, size))
    {
        g_platform_guard->buf_release(cell, g_reddo_owner);
        return REDDO2D_UNREAD;
    }
    cell[*size] = '\0';
    *bytes = cell;
    return REDDO2D_READ;
}

// Each note `<line>: <text>` of `notes` said for the file at `path`. A line of 0 names no line
static void map_notes_said(const char *path, PlatformText *notes)
{
    const char *const text = platform_text_bytes(notes);
    // the notes are below REDDO2D_FILE_BYTES, which a size holds
    const embed_word size = (text != EMBED_NULL) ? (embed_word)platform_text_size(notes) : 0u;
    embed_word at = 0u;
    while (at < size)
    {
        const embed_word length =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text + at, .cap = size - at, .other = "\n");
        const embed_word digits =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text + at, .cap = length, .other = ":");
        const int lined = (digits != 1u) || (text[at] != '0');
        char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
        VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
        mmgr_line_put(&line, path);
        mmgr_line_put(&line, lined ? ":" : "");
        (void)mmgr_line_put_n(&line, text + at, lined ? digits : 0u);
        mmgr_line_put(&line, ": note");
        // the rest of the note begins at its colon
        (void)mmgr_line_put_n(&line, text + at + digits, length - digits);
        mmgr_line_ch(&line, '\n');
        (void)mmgr_line_finish(&line);
        EMBED_CALL(reddo_said, ReddoCfg, .text = said);
        at += length + 1u;
    }
}

// The path `path` cut into its folder, `.` for none, and the name of its file. 1, or 0 for a path past its bound
static int map_path_cut(const char *path, char *folder, char *name)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = PATH_MAX_LEN);
    const char *const slash = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path, .cap = length, .byte = '/');
    const char *const back = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path, .cap = length, .byte = '\\');
    // the later one of the two marks of a folder
    const char *const last = ((slash == EMBED_NULL) || ((back != EMBED_NULL) && (back > slash))) ? back : slash;
    const char *const own = (last != EMBED_NULL) ? (last + 1) : path;
    VerbaLinea line = mmgr_line_over(folder, PATH_MAX_LEN);
    // the mark of the root of a tree stays with its folder
    (void)mmgr_line_put_n(&line, path, (embed_word)(own - path));
    mmgr_line_put(&line, (last == EMBED_NULL) ? "." : "");
    const int fits = mmgr_line_finish(&line) != 0u;
    return EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = name, .src = own, .cap = REDDO2D_CHAIN_BYTES) && fits;
}

// The name `name` with the end `end` in place of its last one, into `out` of PATH_MAX_LEN bytes. 1, or 0 past its bound
static int map_name_ended(const char *name, const char *end, char *out)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    const char *const dot = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = name, .cap = length, .byte = '.');
    VerbaLinea line = mmgr_line_over(out, PATH_MAX_LEN);
    (void)mmgr_line_put_n(&line, name, (dot != EMBED_NULL) ? (embed_word)(dot - name) : length);
    mmgr_line_put(&line, end);
    return mmgr_line_finish(&line) != 0u;
}

// The map text `text` of the file at `path` written beside it through its record. The answer is REDDO2D_READ, or a
// refusal
static unsigned int map_text_recorded(const char *path, const char *bytes, unsigned long long size, PlatformText *text)
{
    char folder[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    char file[PATH_MAX_LEN];
    char record_path[PATH_MAX_LEN];
    char put[REDDO2D_ART_PATH];
    Reddo2dImportRecord record;
    const char *const made = platform_text_bytes(text);
    const unsigned int kind = map_end_found(path, s_tiled_ends);
    if (kind == REDDO2D_NONE)
    {
        // the caller gives a file of Tiled alone
        return REDDO2D_UNKNOWN;
    }
    if ((made == EMBED_NULL) || !map_path_cut(path, folder, name) || !map_name_ended(name, s_text_ends[kind], file))
    {
        return (made == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TEXT_LONG;
    }
    VerbaLinea line = mmgr_line_over(record_path, EMBED_SIZEOF(record_path));
    mmgr_line_put(&line, path);
    mmgr_line_put(&line, ".import");
    const int fits = mmgr_line_finish(&line) != 0u;
    unsigned int answer =
        EMBED_CALL(reddo2d_import_record.begun, Reddo2dImportRecordCfg, .record = &record, .folder = folder,
                   .name = name, .kind = "tiled", .source = name, .bytes = bytes, .size = size, .owner = g_reddo_owner,
                   .text_place = platform_owner_place(g_reddo_owner));
    if (answer == REDDO2D_READ)
    {
        answer =
            fits ? EMBED_CALL(reddo2d_import_record.put, Reddo2dImportRecordCfg, .record = &record, .bytes = made,
                              .size = platform_text_size(text), .path = file, .owner = g_reddo_owner, .path_out = put)
                 : REDDO2D_TEXT_LONG;
    }
    const unsigned int ended =
        EMBED_CALL(reddo2d_import_record.ended, Reddo2dImportRecordCfg, .record = &record,
                   .path = (answer == REDDO2D_READ) ? record_path : EMBED_NULL, .owner = g_reddo_owner);
    if ((answer == REDDO2D_READ) && (ended == REDDO2D_READ))
    {
        char said[PATH_MAX_LEN];
        line = mmgr_line_over(said, EMBED_SIZEOF(said));
        command_line_message_put(&(MessageCfg){.id = "reddo.import-spine-written",
                                               .out = &line,
                                               .names = (const char *const[]){"file"},
                                               .values = (const char *const[]){put},
                                               .count = 1u});
        mmgr_line_ch(&line, '\n');
        (void)mmgr_line_finish(&line);
        EMBED_CALL(reddo_said, ReddoCfg, .text = said);
    }
    return (answer == REDDO2D_READ) ? ended : answer;
}

int reddo_map_imported(const char *path)
{
    char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int line = 0u;
    unsigned int answer = map_file_read(path, &bytes, &size);
    if (answer != REDDO2D_READ)
    {
        return reddo_file_refused(path, 0u, answer);
    }
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the file is below REDDO2D_FILE_BYTES, which an unsigned int holds
    answer = EMBED_CALL(reddo2d_map_text.imported, Reddo2dMapTextCfg, .text = bytes, .length = (unsigned int)size,
                        .text_out = &text, .notes_out = &notes, .owner = g_reddo_owner, .line_out = &line);
    map_notes_said(path, &notes);
    answer = (answer == REDDO2D_READ) ? map_text_recorded(path, bytes, size, &text) : answer;
    platform_text_ended(&notes);
    platform_text_ended(&text);
    g_platform_guard->buf_release(bytes, g_reddo_owner);
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}

// The file of Tiled `text` of the map text at `path` written into the folder `folder`, which the call makes. The answer
// is REDDO2D_READ, or a refusal
static unsigned int map_file_written(const char *path, const char *folder, unsigned int root, PlatformText *text)
{
    char from[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    char file[PATH_MAX_LEN];
    char out[PATH_MAX_LEN];
    const char *const bytes = platform_text_bytes(text);
    if ((bytes == EMBED_NULL) || !map_path_cut(path, from, name) || !map_name_ended(name, s_tiled_ends[root], file))
    {
        return (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TEXT_LONG;
    }
    VerbaLinea line = mmgr_line_over(out, EMBED_SIZEOF(out));
    mmgr_line_put(&line, folder);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, file);
    if (mmgr_line_finish(&line) == 0u)
    {
        return REDDO2D_TEXT_LONG;
    }
    const int written = platform_folder_made(folder) && platform_file_written(out, bytes, platform_text_size(text));
    return written ? REDDO2D_READ : REDDO2D_UNWRITTEN;
}

int reddo_map_exported(const char *path, const char *folder)
{
    char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int line = 0u;
    unsigned int root = REDDO2D_NONE;
    unsigned int answer = map_file_read(path, &bytes, &size);
    if (answer != REDDO2D_READ)
    {
        return reddo_file_refused(path, 0u, answer);
    }
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the file is below REDDO2D_FILE_BYTES, which an unsigned int holds
    answer = EMBED_CALL(reddo2d_map_text.exported, Reddo2dMapTextCfg, .text = bytes, .length = (unsigned int)size,
                        .text_out = &text, .owner = g_reddo_owner, .root_out = &root, .line_out = &line);
    answer = (answer == REDDO2D_READ) ? map_file_written(path, folder, root, &text) : answer;
    platform_text_ended(&text);
    g_platform_guard->buf_release(bytes, g_reddo_owner);
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}
