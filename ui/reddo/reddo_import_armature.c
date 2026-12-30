// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_import_armature.c: the skeletons that an import of DragonBones gives beside its text (reddo_asset_text.c).
//
// `reddo import hero_ske.json` writes the skeleton of each armature. A file with one armature gives `hero.skeleton`,
// and one with more gives a skeleton with the name of each. The texture atlas `hero_tex.json` gives `hero.atlas`, an
// atlas of Spine for the same page. The regions of the page go into the folder `images`, as they do for a skeleton of
// Spine.
//
// Each file goes through the record `hero.import` (import_record.h). Thus a file that a person changed stays, and the
// new one goes beside it
#include "../../includes/reddo/reddo2d/armature_convert.h"
#include "../../includes/reddo/reddo2d/import_record.h"
#include "../../includes/reddo/reddo2d/json_text.h"
#include "../../includes/reddo/reddo2d/spine.h"
#include "base/system_calls/command_line_base_calls.h"
#include "reddo.h"
#include "reddo_started.h"

// the ends of the names of the two files of DragonBones, and the folder of the images of a skeleton
#define ARMATURE_FILE_END "_ske.json"
static const char s_atlas_file[] = "_tex.json";
static const char s_images[] = "./images/";

// An import of the armatures of one file. `path` is the path of the file, `folder` its folder, and `stem` its name with
// no end. `atlas` is the text of the texture atlas, empty for none. Then come the notes and the record of the import
typedef struct
{
    const char *path;
    char folder[PATH_MAX_LEN];
    char stem[REDDO2D_CHAIN_BYTES];
    PlatformText atlas;
    PlatformText notes;
    Reddo2dImportRecord record;
} ArmatureImport;

// `folder`, a slash, `stem` and `end` as one path into `out` of PATH_MAX_LEN bytes. 1, or 0 past its bound
static int armature_path(char *out, const char *folder, const char *stem, const char *end)
{
    VerbaLinea line = mmgr_line_over(out, PATH_MAX_LEN);
    mmgr_line_put(&line, folder);
    mmgr_line_put(&line, (folder[0] != '\0') ? "/" : "");
    mmgr_line_put(&line, stem);
    mmgr_line_put(&line, end);
    return mmgr_line_finish(&line) != 0u;
}

// The text of the texture atlas beside the file onto `atlas` of the import. 1, also where there is no such file, or 0
// with the refusal said
static int armature_atlas_read(ArmatureImport *import)
{
    char path[PATH_MAX_LEN];
    char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int root = 0u;
    unsigned int line = 0u;
    if (!armature_path(path, import->folder, import->stem, s_atlas_file) || !platform_file_size(path, &size))
    {
        return 1;
    }
    unsigned int answer = reddo_asset_read(path, &bytes, &size);
    if (answer == REDDO2D_READ)
    {
        // a file that reads is below REDDO2D_FILE_BYTES
        answer = EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = bytes, .length = (unsigned int)size,
                            .program = REDDO2D_JSON_DRAGONBONES, .text_out = &import->atlas,
                            .notes_out = &import->notes, .owner = g_reddo_owner, .root_out = &root, .line_out = &line);
        g_platform_guard->buf_release(bytes, g_reddo_owner);
    }
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}

// The `size` bytes at `bytes` as the file `name` of the folder of the import, through its record: the answer of the put
static unsigned int armature_file_put(ArmatureImport *import, const char *name, PlatformText *text)
{
    char put[REDDO2D_ART_PATH];
    const char *const bytes = platform_text_bytes(text);
    const unsigned int answer =
        (bytes != EMBED_NULL)
            ? EMBED_CALL(reddo2d_import_record.put, Reddo2dImportRecordCfg, .record = &import->record, .bytes = bytes,
                         .size = platform_text_size(text), .path = name, .owner = g_reddo_owner, .path_out = put)
            : REDDO2D_NO_CELL;
    if (answer == REDDO2D_READ)
    {
        reddo_asset_written(put);
    }
    return answer;
}

// The atlas of Spine from the texture atlas of the import, as the file `<stem>.atlas`: the answer
static unsigned int armature_atlas_put(ArmatureImport *import)
{
    char name[PATH_MAX_LEN];
    unsigned int line = 0u;
    const char *const bytes = platform_text_bytes(&import->atlas);
    if ((bytes == EMBED_NULL) || !armature_path(name, "", import->stem, ".atlas"))
    {
        return (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TEXT_LONG;
    }
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the text is below REDDO2D_FILE_BYTES, its bound
    unsigned int answer = EMBED_CALL(reddo2d_armature_convert.atlas, Reddo2dArmatureConvertCfg, .atlas = bytes,
                                     .atlas_length = (unsigned int)platform_text_size(&import->atlas),
                                     .text_out = &text, .owner = g_reddo_owner, .line_out = &line);
    answer = (answer == REDDO2D_READ) ? armature_file_put(import, name, &text) : answer;
    platform_text_ended(&text);
    return answer;
}

// the regions of the atlas of the import cut into its folder of images: 1, or 0 with the refusal said
static int armature_images_cut(ArmatureImport *import)
{
    char path[PATH_MAX_LEN];
    char refused[REDDO2D_ART_PATH] = {'\0'};
    unsigned int line = 0u;
    // the cut takes the atlas with the name of the file of Spine
    const unsigned int answer = armature_path(path, import->folder, import->stem, ".json")
                                    ? EMBED_CALL(reddo2d_spine.cut, Reddo2dSpineCfg, .path = path, .images = s_images,
                                                 .notes_out = &import->notes, .owner = g_reddo_owner, .line_out = &line,
                                                 .path_out = refused, .record = &import->record)
                                    : REDDO2D_TEXT_LONG;
    return (answer == REDDO2D_READ) || reddo_file_refused((refused[0] != '\0') ? refused : import->path, line, answer);
}

// The name `name` of an armature as the name of a file into `out`. A slash and a colon part folders, and each becomes a
// line
static void armature_file_named(const char *name, char *out)
{
    static const char s_parts[] = "/\\:*?\"<>|";
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    VerbaLinea line = mmgr_line_over(out, REDDO2D_CHAIN_BYTES);
    embed_word at = 0u;
    while (at < length)
    {
        const embed_word plain =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = name + at, .cap = length - at, .other = s_parts);
        (void)mmgr_line_put_n(&line, name + at, plain);
        at += plain;
        mmgr_line_put(&line, (at < length) ? "_" : "");
        at += (at < length) ? 1u : 0u;
    }
    (void)mmgr_line_finish(&line);
}

// The JSON of Spine `json` as the text of the skeleton `name`, into the file `<name>.skeleton`: the answer
static unsigned int armature_skeleton_put(ArmatureImport *import, const char *name, PlatformText *json)
{
    char file[PATH_MAX_LEN];
    unsigned int line = 0u;
    unsigned int boxed = 0u;
    const char *const bytes = platform_text_bytes(json);
    if ((bytes == EMBED_NULL) || !armature_path(file, "", name, ".skeleton"))
    {
        return (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TEXT_LONG;
    }
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the text is below REDDO2D_FILE_BYTES, its bound
    unsigned int answer =
        EMBED_CALL(reddo2d_spine.imported, Reddo2dSpineCfg, .text = bytes,
                   .length = (unsigned int)platform_text_size(json), .name = name, .text_out = &text,
                   .owner = g_reddo_owner, .line_out = &line, .notes_out = &import->notes, .boxed_out = &boxed);
    if ((answer == REDDO2D_READ) && (boxed == 0u))
    {
        answer = EMBED_CALL(reddo2d_spine.boxed, Reddo2dSpineCfg, .text_out = &text, .owner = g_reddo_owner,
                            .line_out = &line);
    }
    answer = (answer == REDDO2D_READ) ? armature_file_put(import, file, &text) : answer;
    platform_text_ended(&text);
    return answer;
}

// Each armature of the `length` bytes at `text`, the text of the import, as a skeleton. 1, or 0 with each refusal said
static int armature_skeletons_put(ArmatureImport *import, const char *text, unsigned int length)
{
    const char *const atlas = platform_text_bytes(&import->atlas);
    // the text is below REDDO2D_FILE_BYTES, its bound
    const unsigned int atlas_length = (unsigned int)platform_text_size(&import->atlas);
    unsigned int count = 1u;
    int whole = 1;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        char name[REDDO2D_CHAIN_BYTES] = {'\0'};
        char file[REDDO2D_CHAIN_BYTES];
        unsigned int line = 0u;
        PlatformText json;
        platform_text_begun(&json, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
        unsigned int answer =
            EMBED_CALL(reddo2d_armature_convert.skeleton, Reddo2dArmatureConvertCfg, .text = text, .length = length,
                       .atlas = (atlas_length != 0u) ? atlas : EMBED_NULL, .atlas_length = atlas_length, .armature = at,
                       .text_out = &json, .notes_out = &import->notes, .name_out = name, .count_out = &count,
                       .owner = g_reddo_owner, .line_out = &line);
        armature_file_named((count > 1u) ? name : import->stem, file);
        answer = (answer == REDDO2D_READ) ? armature_skeleton_put(import, file, &json) : answer;
        platform_text_ended(&json);
        whole = ((answer == REDDO2D_READ) || reddo_file_refused(import->path, line, answer)) && whole;
    }
    return whole;
}

int reddo_armature_imported(const ReddoArmatureCfg *args)
{
    ArmatureImport import;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &import, .val = 0, .bytes = EMBED_SIZEOF(import));
    char name[REDDO2D_CHAIN_BYTES];
    char record[PATH_MAX_LEN];
    import.path = args->path;
    const embed_word end = EMBED_SIZEOF(ARMATURE_FILE_END) - 1u;
    const int cut = reddo_asset_path_cut(args->path, import.folder, name);
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    if (!cut || (length <= end))
    {
        return reddo_file_refused(args->path, 0u, REDDO2D_TEXT_LONG);
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = import.stem, .src = name, .bytes = length - end);
    import.stem[length - end] = '\0';
    if (!armature_path(record, import.folder, import.stem, ".import"))
    {
        return reddo_file_refused(args->path, 0u, REDDO2D_TEXT_LONG);
    }
    platform_text_begun(&import.atlas, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&import.notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    int whole = armature_atlas_read(&import);
    const int atlased = platform_text_size(&import.atlas) != 0ULL;
    unsigned int answer = EMBED_CALL(reddo2d_import_record.begun, Reddo2dImportRecordCfg, .record = &import.record,
                                     .folder = import.folder, .name = import.stem, .kind = "dragonbones",
                                     .source = name, .bytes = args->bytes, .size = args->size, .owner = g_reddo_owner,
                                     .text_place = platform_owner_place(g_reddo_owner));
    if (answer == REDDO2D_READ)
    {
        answer = atlased ? armature_atlas_put(&import) : REDDO2D_READ;
        whole = ((answer == REDDO2D_READ) || reddo_file_refused(args->path, 0u, answer)) && whole;
        whole = (!atlased || armature_images_cut(&import)) && whole;
        whole = armature_skeletons_put(&import, args->text, args->length) && whole;
        answer = REDDO2D_READ;
    }
    const unsigned int ended =
        EMBED_CALL(reddo2d_import_record.ended, Reddo2dImportRecordCfg, .record = &import.record,
                   .path = (answer == REDDO2D_READ) ? record : EMBED_NULL, .owner = g_reddo_owner);
    answer = (answer == REDDO2D_READ) ? ended : answer;
    reddo_asset_notes_said(args->path, &import.notes);
    platform_text_ended(&import.notes);
    platform_text_ended(&import.atlas);
    return ((answer == REDDO2D_READ) || reddo_file_refused(args->path, 0u, answer)) && whole;
}
