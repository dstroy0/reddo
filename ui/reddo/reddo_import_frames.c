// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_import_frames.c: the atlas for a game from a file with frames (pixel_atlas.h). `reddo import walk.gif` writes
// `walk.atlas` and its page `walk.png` beside the file. An atlas with more pages has `walk_2.png` and so on. The files
// are a GIF, an animated PNG, a FLIC film, a file of Aseprite and a sprite text.
//
// Each file goes through the record `walk.import` (import_record.h). The atlas and its pages are one set, as the atlas
// names its pages. A person can change one of them, and another program can have a file of such a name there. The whole
// set then goes beside them
#include "../../includes/reddo/pixel/pixel_atlas.h"
#include "../../includes/reddo/reddo2d/import_record.h"
#include "../../includes/reddo/reddo2d/png_write.h"
#include "base/system_calls/command_line_base_calls.h"
#include "reddo.h"
#include "reddo_started.h"

// An import of one file: its folder, its name with no end, and its record. `beside` is 1 for a set that goes beside
// files that stay, and `asked` is 1 once the import knows that
typedef struct
{
    char folder[PATH_MAX_LEN];
    char stem[REDDO2D_CHAIN_BYTES];
    Reddo2dImportRecord record;
    int beside;
    int asked;
} FramesImport;

int reddo_frames_is(const char *path)
{
    static const char *const s_ends[] = {".gif", ".apng", ".fli", ".flc", ".aseprite", ".ase", ".sprite", ".rpx"};
    int is = 0;
    for (unsigned int at = 0u; !is && (at < (EMBED_SIZEOF(s_ends) / EMBED_SIZEOF(s_ends[0]))); at += 1u)
    {
        is = reddo_path_ends(path, s_ends[at]);
    }
    return is;
}

// The name of the page `page` into `out` of REDDO2D_CHAIN_BYTES bytes, or for REDDO2D_NONE that of the atlas: 1, or 0
// past its bound
static int frames_named(const FramesImport *import, unsigned int page, char *out)
{
    VerbaLinea line = mmgr_line_over(out, REDDO2D_CHAIN_BYTES);
    mmgr_line_put(&line, import->stem);
    if ((page != 0u) && (page != REDDO2D_NONE))
    {
        mmgr_line_ch(&line, '_');
        mmgr_line_decimal(&line, page + 1u, 1u);
    }
    mmgr_line_put(&line, (page == REDDO2D_NONE) ? ".atlas" : ".png");
    return mmgr_line_finish(&line) != 0u;
}

// whether a file of the set of `pages` pages is there and is not that of the last import
static int frames_changed(FramesImport *import, unsigned int pages)
{
    int changed = 0;
    for (unsigned int at = 0u; !changed && (at <= pages); at += 1u)
    {
        char name[REDDO2D_CHAIN_BYTES];
        changed = frames_named(import, (at == pages) ? REDDO2D_NONE : at, name) &&
                  EMBED_CALL(reddo2d_import_record.changed, Reddo2dImportRecordCfg, .record = &import->record,
                             .path = name, .owner = g_reddo_owner);
    }
    return changed;
}

// The `size` bytes at `bytes` as the file of the page `page`, or as the atlas, through the record. The name of the file
// goes into `out` of REDDO2D_CHAIN_BYTES bytes. The answer is that of the put
static unsigned int frames_put(FramesImport *import, unsigned int page, const void *bytes, unsigned long long size,
                               char *out)
{
    char name[REDDO2D_CHAIN_BYTES];
    char beside[REDDO2D_ART_PATH];
    char put[REDDO2D_ART_PATH];
    unsigned int answer = frames_named(import, page, name) ? REDDO2D_READ : REDDO2D_TEXT_LONG;
    if ((answer == REDDO2D_READ) && import->beside)
    {
        answer = EMBED_CALL(reddo2d_import_record.renamed, Reddo2dImportRecordCfg, .record = &import->record,
                            .path = name, .path_out = beside);
    }
    if (answer == REDDO2D_READ)
    {
        answer = EMBED_CALL(reddo2d_import_record.put, Reddo2dImportRecordCfg, .record = &import->record,
                            .bytes = bytes, .size = size, .path = import->beside ? beside : name,
                            .against = import->beside ? name : EMBED_NULL, .owner = g_reddo_owner, .path_out = put);
    }
    if (answer == REDDO2D_READ)
    {
        reddo_asset_written(put);
        answer = EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = out, .src = put, .cap = REDDO2D_CHAIN_BYTES)
                     ? REDDO2D_READ
                     : REDDO2D_TEXT_LONG;
    }
    return answer;
}

// The page `raster` as a PNG file into a cell, which goes into `bytes` for the caller to give back, with its size into
// `size`. The answer is REDDO2D_READ, or a refusal
static unsigned int frames_png(const Raster *raster, unsigned char **bytes, unsigned long long *size)
{
    const unsigned long long room =
        EMBED_CALL(reddo2d_png.bound, Reddo2dPngCfg, .width = raster->width, .height = raster->height);
    // the bound of a page fits a size, as its pixels do
    *bytes = (room != 0ULL) ? (unsigned char *)g_platform_guard->temporary_buf_alloc((embed_word)room, g_reddo_owner)
                            : EMBED_NULL;
    if (*bytes == EMBED_NULL)
    {
        return (room == 0ULL) ? REDDO2D_RANGE : REDDO2D_NO_CELL;
    }
    return EMBED_CALL(reddo2d_png.written, Reddo2dPngCfg, .width = raster->width, .height = raster->height,
                      .raster = raster, .out = *bytes, .room = room, .size_out = size, .owner = g_reddo_owner);
}

// the page `page` as a PNG file. It is the PixelAtlasPage of the import
static unsigned int frames_page_put(void *context, unsigned int page, unsigned int pages, const Raster *raster,
                                    char *name)
{
    // Explicit cast reads the context as the import that made the atlas
    FramesImport *const import = (FramesImport *)context;
    if (!import->asked)
    {
        import->beside = frames_changed(import, pages);
        import->asked = 1;
    }
    unsigned char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int answer = frames_png(raster, &bytes, &size);
    answer = (answer == REDDO2D_READ) ? frames_put(import, page, bytes, size, name) : answer;
    if (bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(bytes, g_reddo_owner);
    }
    return answer;
}

// The atlas of `sprite` with its pages, and the record of the import at `record`. The answer is REDDO2D_READ, or a
// refusal
static unsigned int frames_atlas_put(FramesImport *import, const PixelSprite *sprite, const char *record)
{
    char name[REDDO2D_CHAIN_BYTES];
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer =
        EMBED_CALL(pixel_atlas.made, PixelAtlasCfg, .sprite = sprite, .name = import->stem, .page_put = frames_page_put,
                   .context = import, .text_out = &text, .owner = g_reddo_owner);
    const char *const bytes = (answer == REDDO2D_READ) ? platform_text_bytes(&text) : EMBED_NULL;
    answer = ((answer == REDDO2D_READ) && (bytes == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    answer =
        (answer == REDDO2D_READ) ? frames_put(import, REDDO2D_NONE, bytes, platform_text_size(&text), name) : answer;
    platform_text_ended(&text);
    const unsigned int ended =
        EMBED_CALL(reddo2d_import_record.ended, Reddo2dImportRecordCfg, .record = &import->record,
                   .path = (answer == REDDO2D_READ) ? record : EMBED_NULL, .owner = g_reddo_owner);
    return (answer == REDDO2D_READ) ? ended : answer;
}

int reddo_frames_imported(const char *path)
{
    FramesImport import;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &import, .val = 0, .bytes = EMBED_SIZEOF(import));
    char name[REDDO2D_CHAIN_BYTES];
    char record[PATH_MAX_LEN];
    char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    if (!reddo_asset_path_cut(path, import.folder, name))
    {
        return reddo_file_refused(path, 0u, REDDO2D_TEXT_LONG);
    }
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    const char *const dot = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = name, .cap = length, .byte = '.');
    const embed_word stem = (dot != EMBED_NULL) ? (embed_word)(dot - name) : length;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = import.stem, .src = name, .bytes = stem);
    VerbaLinea line = mmgr_line_over(record, EMBED_SIZEOF(record));
    mmgr_line_put(&line, import.folder);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, import.stem);
    mmgr_line_put(&line, ".import");
    unsigned int answer = (mmgr_line_finish(&line) != 0u) ? reddo_asset_read(path, &bytes, &size) : REDDO2D_TEXT_LONG;
    if (answer == REDDO2D_READ)
    {
        answer =
            EMBED_CALL(reddo2d_import_record.begun, Reddo2dImportRecordCfg, .record = &import.record,
                       .folder = import.folder, .name = import.stem, .kind = "frames", .source = name, .bytes = bytes,
                       .size = size, .owner = g_reddo_owner, .text_place = platform_owner_place(g_reddo_owner));
        g_platform_guard->buf_release(bytes, g_reddo_owner);
        PixelSprite *const sprite = (answer == REDDO2D_READ) ? pixel_file_read(path) : EMBED_NULL;
        if (sprite != EMBED_NULL)
        {
            answer = frames_atlas_put(&import, sprite, record);
            pixel_sprite_free(sprite);
        }
        else
        {
            (void)EMBED_CALL(reddo2d_import_record.ended, Reddo2dImportRecordCfg, .record = &import.record,
                             .owner = g_reddo_owner);
            answer = (answer == REDDO2D_READ) ? REDDO2D_UNREAD : answer;
        }
    }
    return (answer == REDDO2D_READ) || reddo_file_refused(path, 0u, answer);
}
