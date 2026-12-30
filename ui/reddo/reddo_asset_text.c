// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_asset_text.c: the files of other programs that go into a text of reddo at the command line, and back.
//
// - `reddo import level.tmx` writes the map text `level.map` beside its file (map_text.h). A TSX gives a `.tileset`,
// and
//   a TX gives a `.template`. `reddo export level.map <folder> tiled` writes the file of Tiled into the folder.
// - `reddo import hero.aseprite` writes the sprite text `hero.sprite` (sprite_text.h), and `reddo export hero.sprite
//   <folder> aseprite` writes the file of Aseprite.
// - A `.yy` file of GameMaker and a `.ldtk` file of LDtk give a text by what their root is (json_text.h). A room is a
//   `.map`, and `reddo export start.map <folder> gamemaker` writes its file.
// - A `_ske.json` and a `_tex.json` of DragonBones give an `.armature` and a `.textureatlas`, and `reddo export
//   hero.armature <folder> dragonbones` writes the file. The import gives the skeletons too (reddo_import_armature.c).
//
// An import goes through the record `<file>.import` beside its file (import_record.h). Thus a text that a person
// changed stays, and the new one goes beside it. The record has the whole name of the file, as a map and a tileset can
// have one name with two ends
#include "../../includes/reddo/reddo2d/import_record.h"
#include "../../includes/reddo/reddo2d/json_text.h"
#include "../../includes/reddo/reddo2d/map_convert.h"
#include "../../includes/reddo/reddo2d/map_project.h"
#include "../../includes/reddo/reddo2d/map_room.h"
#include "../../includes/reddo/reddo2d/map_text.h"
#include "../../includes/reddo/reddo2d/sprite_text.h"
#include "base/system_calls/command_line_base_calls.h"
#include "reddo.h"
#include "reddo_started.h"

// the ends of the names of a program at most
#define ASSET_ENDS 7u

// What an import or an export takes: the bytes of a file or of a text, its output and its notes. `root` is the place of
// its root among the ends of the program. `line` is the line or the byte of a refusal
typedef struct
{
    const char *bytes;
    unsigned int length;
    PlatformText *text;
    PlatformText *notes;
    unsigned int root;
    unsigned int line;
} AssetTrip;

// The files of a program. `word` is its word for an export and in a record. `ends` has the ends of its files, and
// `texts` has the end of the text for each of them. Then come its import and its export
typedef struct
{
    const char *word;
    const char *ends[ASSET_ENDS];
    const char *texts[ASSET_ENDS];
    unsigned int (*imported)(AssetTrip *trip);
    unsigned int (*exported)(AssetTrip *trip);
} AssetProgram;

static unsigned int asset_map_imported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_map_text.imported, Reddo2dMapTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                      .line_out = &trip->line);
}

static unsigned int asset_map_exported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_map_text.exported, Reddo2dMapTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .owner = g_reddo_owner, .root_out = &trip->root, .line_out = &trip->line);
}

static unsigned int asset_sprite_imported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_sprite_text.imported, Reddo2dSpriteTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                      .line_out = &trip->line);
}

static unsigned int asset_sprite_exported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_sprite_text.exported, Reddo2dSpriteTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .owner = g_reddo_owner, .line_out = &trip->line);
}

// the trip `trip` as a cfg of the text of a JSON file of the program `program`
static Reddo2dJsonTextCfg asset_json(AssetTrip *trip, unsigned int program)
{
    return (Reddo2dJsonTextCfg){.text = trip->bytes,
                                .length = trip->length,
                                .program = program,
                                .text_out = trip->text,
                                .notes_out = trip->notes,
                                .owner = g_reddo_owner,
                                .root_out = &trip->root,
                                .line_out = &trip->line};
}

static unsigned int asset_gamemaker_imported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_GAMEMAKER);
    return reddo2d_json_text.imported(&json);
}

static unsigned int asset_gamemaker_exported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_GAMEMAKER);
    return reddo2d_json_text.exported(&json);
}

static unsigned int asset_ldtk_imported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_LDTK);
    return reddo2d_json_text.imported(&json);
}

static unsigned int asset_ldtk_exported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_LDTK);
    return reddo2d_json_text.exported(&json);
}

static unsigned int asset_dragonbones_imported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_DRAGONBONES);
    return reddo2d_json_text.imported(&json);
}

static unsigned int asset_dragonbones_exported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_DRAGONBONES);
    return reddo2d_json_text.exported(&json);
}

static const AssetProgram s_programs[] = {
    {"tiled", {".tmx", ".tsx", ".tx"}, {".map", ".tileset", ".template"}, asset_map_imported, asset_map_exported},
    {"aseprite", {".aseprite", ".ase"}, {".sprite", ".sprite"}, asset_sprite_imported, asset_sprite_exported},
    {"gamemaker",
     {".yy", ".yy", ".yy", ".yy", ".yy", ".yy", ".yy"},
     {".map", ".tileset", ".sprite", ".level", ".asset", ".asset", ".asset"},
     asset_gamemaker_imported,
     asset_gamemaker_exported},
    {"ldtk",
     {".ldtk", EMBED_NULL, EMBED_NULL, ".ldtkl"},
     {".map", ".tileset", ".sprite", ".level", ".asset", ".asset", ".asset"},
     asset_ldtk_imported,
     asset_ldtk_exported},
    {"dragonbones",
     {EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, "_ske.json", "_tex.json"},
     {".asset", ".asset", ".asset", ".asset", ".armature", ".textureatlas", ".asset"},
     asset_dragonbones_imported,
     asset_dragonbones_exported}};
#define ASSET_PROGRAMS (EMBED_SIZEOF(s_programs) / EMBED_SIZEOF(s_programs[0]))

// The program whose files have the end of the path `path`, with the place of that end into `end`. EMBED_NULL is none
static const AssetProgram *asset_program_found(const char *path, unsigned int *end)
{
    const AssetProgram *found = EMBED_NULL;
    for (unsigned int at = 0u; at < (ASSET_PROGRAMS * ASSET_ENDS); at += 1u)
    {
        const AssetProgram *const program = &s_programs[at / ASSET_ENDS];
        const char *const own = program->ends[at % ASSET_ENDS];
        const int is = (own != EMBED_NULL) && reddo_path_ends(path, own);
        found = is ? program : found;
        *end = is ? (at % ASSET_ENDS) : *end;
    }
    return found;
}

int reddo_asset_is(const char *path)
{
    unsigned int end = 0u;
    return asset_program_found(path, &end) != EMBED_NULL;
}

// the program of the word `word` of an export, EMBED_NULL for none
static const AssetProgram *asset_program_named(const char *word)
{
    const AssetProgram *found = EMBED_NULL;
    for (unsigned int at = 0u; at < ASSET_PROGRAMS; at += 1u)
    {
        found = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = s_programs[at].word, .cap = PATH_MAX_LEN)
                    ? &s_programs[at]
                    : found;
    }
    return found;
}

int reddo_asset_word(const char *word)
{
    return asset_program_named(word) != EMBED_NULL;
}

unsigned int reddo_asset_read(const char *path, char **bytes, unsigned long long *size)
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

void reddo_asset_notes_said(const char *path, PlatformText *notes)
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

int reddo_asset_path_cut(const char *path, char *folder, char *name)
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

// The name `name` with the end `end` in place of its end `own`, into `out` of PATH_MAX_LEN bytes. With EMBED_NULL for
// `own` that is the end after its last point. 1, or 0 past its bound
static int asset_name_ended(const char *name, const char *own, const char *end, char *out)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    const embed_word last =
        (own != EMBED_NULL) ? EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = own, .cap = REDDO2D_CHAIN_BYTES) : 0u;
    const char *const dot = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = name, .cap = length, .byte = '.');
    const embed_word stem = (dot != EMBED_NULL) ? (embed_word)(dot - name) : length;
    VerbaLinea line = mmgr_line_over(out, PATH_MAX_LEN);
    (void)mmgr_line_put_n(&line, name, ((last != 0u) && (last <= length)) ? (length - last) : stem);
    mmgr_line_put(&line, end);
    return mmgr_line_finish(&line) != 0u;
}

void reddo_asset_written(const char *file)
{
    char said[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    command_line_message_put(&(MessageCfg){.id = "reddo.import-spine-written",
                                           .out = &line,
                                           .names = (const char *const[]){"file"},
                                           .values = (const char *const[]){file},
                                           .count = 1u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
}

// The text `text` of the file at `path` written beside it through its record. `program` is the program of the file, and
// `end` is the place of its end. `own` is the end of the name of the file. The answer is REDDO2D_READ, or a refusal
static unsigned int asset_text_recorded(const AssetProgram *program, unsigned int end, const char *own,
                                        const char *path, const char *bytes, unsigned long long size,
                                        PlatformText *text)
{
    char folder[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    char file[PATH_MAX_LEN];
    char record_path[PATH_MAX_LEN];
    char put[REDDO2D_ART_PATH];
    Reddo2dImportRecord record;
    const char *const made = platform_text_bytes(text);
    if ((made == EMBED_NULL) || !reddo_asset_path_cut(path, folder, name) ||
        !asset_name_ended(name, own, program->texts[end], file))
    {
        return (made == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TEXT_LONG;
    }
    VerbaLinea line = mmgr_line_over(record_path, EMBED_SIZEOF(record_path));
    mmgr_line_put(&line, path);
    mmgr_line_put(&line, ".import");
    const int fits = mmgr_line_finish(&line) != 0u;
    unsigned int answer =
        EMBED_CALL(reddo2d_import_record.begun, Reddo2dImportRecordCfg, .record = &record, .folder = folder,
                   .name = name, .kind = program->word, .source = name, .bytes = bytes, .size = size,
                   .owner = g_reddo_owner, .text_place = platform_owner_place(g_reddo_owner));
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
        reddo_asset_written(put);
    }
    return (answer == REDDO2D_READ) ? ended : answer;
}

int reddo_asset_imported(const char *path)
{
    unsigned int end = 0u;
    int skinned = 1;
    const AssetProgram *const program = asset_program_found(path, &end);
    char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int answer = (program != EMBED_NULL) ? reddo_asset_read(path, &bytes, &size) : REDDO2D_UNKNOWN;
    if (answer != REDDO2D_READ)
    {
        return reddo_file_refused(path, 0u, answer);
    }
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the file is below REDDO2D_FILE_BYTES, which an unsigned int holds
    AssetTrip trip = {.bytes = bytes, .length = (unsigned int)size, .text = &text, .notes = &notes, .root = end};
    answer = program->imported(&trip);
    reddo_asset_notes_said(path, &notes);
    answer = (answer == REDDO2D_READ)
                 ? asset_text_recorded(program, trip.root, program->ends[end], path, bytes, size, &text)
                 : answer;
    const char *const made = platform_text_bytes(&text);
    if ((answer == REDDO2D_READ) && (made != EMBED_NULL) && (trip.root == REDDO2D_JSON_SKELETON) &&
        (program->imported == asset_dragonbones_imported))
    {
        // the text is below REDDO2D_FILE_BYTES, its bound
        skinned = reddo_armature_imported(&(ReddoArmatureCfg){.path = path,
                                                              .bytes = bytes,
                                                              .size = size,
                                                              .text = made,
                                                              .length = (unsigned int)platform_text_size(&text)});
    }
    platform_text_ended(&notes);
    platform_text_ended(&text);
    g_platform_guard->buf_release(bytes, g_reddo_owner);
    return ((answer == REDDO2D_READ) || reddo_file_refused(path, trip.line, answer)) && skinned;
}

// The file `text` of the text at `path` written into the folder `folder` with the end `end`. The call makes the folder.
// The answer is REDDO2D_READ, or a refusal
static unsigned int asset_file_written(const char *path, const char *folder, const char *end, PlatformText *text)
{
    char from[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    char file[PATH_MAX_LEN];
    char out[PATH_MAX_LEN];
    const char *const bytes = platform_text_bytes(text);
    if ((bytes == EMBED_NULL) || !reddo_asset_path_cut(path, from, name) ||
        !asset_name_ended(name, EMBED_NULL, end, file))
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

// The levels of the `length` bytes at `bytes`, each as a file of Tiled in the folder `folder`. The bytes are the text
// of a project of LDtk or of a room of GameMaker at `path`. The file has the name of its level. 1, or 0 with the
// refusal said
static int asset_levels_exported(const char *path, const char *folder, const char *bytes, unsigned int length)
{
    unsigned int count = 1u;
    unsigned int answer = REDDO2D_READ;
    unsigned int line = 0u;
    Reddo2dMapProject project;
    const int found = EMBED_CALL(reddo2d_map_project.found, Reddo2dMapProjectCfg, .path = path, .project = &project,
                                 .owner = g_reddo_owner);
    for (unsigned int level = 0u; (answer == REDDO2D_READ) && (level < count); level += 1u)
    {
        PlatformText map;
        PlatformText notes;
        PlatformText file;
        char name[REDDO2D_CHAIN_BYTES];
        char own[REDDO2D_CHAIN_BYTES];
        platform_text_begun(&map, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
        platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
        platform_text_begun(&file, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
        answer = EMBED_CALL(reddo2d_map_convert.level, Reddo2dMapConvertCfg, .text = bytes, .length = length,
                            .level = level, .text_out = &map, .notes_out = &notes, .name_out = name,
                            .count_out = &count, .file = found ? reddo2d_map_project_file : EMBED_NULL,
                            .context = &project, .owner = g_reddo_owner, .line_out = &line);
        // a level with no layer in the project has a note, and the others go on
        const int left = answer == REDDO2D_UNKNOWN;
        const char *const text = (answer == REDDO2D_READ) ? platform_text_bytes(&map) : EMBED_NULL;
        reddo_asset_notes_said(path, &notes);
        // the map is below REDDO2D_FILE_BYTES, its bound
        AssetTrip trip = {.bytes = text, .length = (unsigned int)platform_text_size(&map), .text = &file};
        answer =
            (text != EMBED_NULL) ? asset_map_exported(&trip) : ((answer == REDDO2D_READ) ? REDDO2D_NO_CELL : answer);
        // the end that the write takes off, as a level can have a point in its name
        VerbaLinea named = mmgr_line_over(own, EMBED_SIZEOF(own));
        mmgr_line_put(&named, name);
        mmgr_line_put(&named, s_programs[0].texts[0]);
        answer = ((answer == REDDO2D_READ) && (mmgr_line_finish(&named) == 0u)) ? REDDO2D_TEXT_LONG : answer;
        answer = (answer == REDDO2D_READ) ? asset_file_written(own, folder, s_programs[0].ends[0], &file) : answer;
        answer = left ? REDDO2D_READ : answer;
        platform_text_ended(&file);
        platform_text_ended(&notes);
        platform_text_ended(&map);
    }
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}

// The map text of Tiled of the `length` bytes at `bytes`, at `path`, as the file of a room of GameMaker in the folder
// `folder`. 1, or 0 with the refusal said
static int asset_room_exported(const char *path, const char *folder, const char *bytes, unsigned int length)
{
    PlatformText room;
    PlatformText notes;
    PlatformText file;
    char name[REDDO2D_CHAIN_BYTES];
    char own[PATH_MAX_LEN];
    unsigned int line = 0u;
    const int named = reddo_asset_path_cut(path, own, name) && asset_name_ended(name, EMBED_NULL, "", own);
    platform_text_begun(&room, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&file, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer =
        named ? EMBED_CALL(reddo2d_map_room.put, Reddo2dMapRoomCfg, .text = bytes, .length = length, .name = own,
                           .text_out = &room, .notes_out = &notes, .owner = g_reddo_owner, .line_out = &line)
              : REDDO2D_TEXT_LONG;
    reddo_asset_notes_said(path, &notes);
    const char *const text = (answer == REDDO2D_READ) ? platform_text_bytes(&room) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    AssetTrip trip = {.bytes = text, .length = (unsigned int)platform_text_size(&room), .text = &file};
    answer =
        (text != EMBED_NULL) ? asset_gamemaker_exported(&trip) : ((answer == REDDO2D_READ) ? REDDO2D_NO_CELL : answer);
    answer = (answer == REDDO2D_READ) ? asset_file_written(path, folder, ".yy", &file) : answer;
    platform_text_ended(&file);
    platform_text_ended(&notes);
    platform_text_ended(&room);
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}

int reddo_asset_exported(const char *path, const char *folder, const char *word)
{
    const AssetProgram *const program = asset_program_named(word);
    char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int answer = (program != EMBED_NULL) ? reddo_asset_read(path, &bytes, &size) : REDDO2D_UNKNOWN;
    if (answer != REDDO2D_READ)
    {
        return reddo_file_refused(path, 0u, answer);
    }
    // A text of another program goes out as Tiled level by level, and one of Tiled goes out as a room. The file is
    // below REDDO2D_FILE_BYTES
    const int other =
        EMBED_CALL(reddo2d_map_convert.is, Reddo2dMapConvertCfg, .text = bytes, .length = (unsigned int)size);
    const int roomed = !other && (program->exported == asset_gamemaker_exported);
    if (roomed || (other && (program == &s_programs[0])))
    {
        const int gone = roomed ? asset_room_exported(path, folder, bytes, (unsigned int)size)
                                : asset_levels_exported(path, folder, bytes, (unsigned int)size);
        g_platform_guard->buf_release(bytes, g_reddo_owner);
        return gone;
    }
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the file is below REDDO2D_FILE_BYTES, which an unsigned int holds
    AssetTrip trip = {.bytes = bytes, .length = (unsigned int)size, .text = &text};
    answer = program->exported(&trip);
    answer = ((answer == REDDO2D_READ) && ((trip.root >= ASSET_ENDS) || (program->ends[trip.root] == EMBED_NULL)))
                 ? REDDO2D_UNKNOWN
                 : answer;
    answer = (answer == REDDO2D_READ) ? asset_file_written(path, folder, program->ends[trip.root], &text) : answer;
    platform_text_ended(&text);
    g_platform_guard->buf_release(bytes, g_reddo_owner);
    return (answer == REDDO2D_READ) || reddo_file_refused(path, trip.line, answer);
}
