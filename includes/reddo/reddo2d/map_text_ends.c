// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_ends.c: the line ends of a map text and of its file (map_text.h).
//
// A file can have the line ends of Windows, a carriage return before each line feed. Its map text then has them too,
// and the export gives them back. The import and the export work on a copy with line feeds alone. A file with both
// kinds goes in as it is, and the note of the import says that it does not come back
#include "map_text_internal.h"
#include "platform/platform_pool.h"

#define ENDS_RETURN '\r'
#define ENDS_FEED '\n'

typedef unsigned int (*MapTextCall)(const Reddo2dMapTextCfg *args);

// Whether each line end of the `length` bytes at `text` is the pair of Windows, with one at least
static int ends_paired(const char *text, unsigned int length)
{
    unsigned int at = 0u;
    unsigned int pairs = 0u;
    while (at < length)
    {
        const char *const feed =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text + at, .cap = length - at, .byte = ENDS_FEED);
        // the line end lies inside the text
        const unsigned int stop = (feed != EMBED_NULL) ? (unsigned int)(feed - text) : length;
        const char *const back =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text + at, .cap = stop - at, .byte = ENDS_RETURN);
        const int paired = (back != EMBED_NULL) && ((back + 1) == feed);
        if ((feed == EMBED_NULL) ? (back != EMBED_NULL) : !paired)
        {
            return 0;
        }
        pairs += paired ? 1u : 0u;
        at = stop + 1u;
    }
    return pairs != 0u;
}

// the lines of the `length` bytes at `text` onto `out`, each up to its first byte `from` and then with `end`
static void ends_put(VerbaLinea *out, const char *text, unsigned int length, embed_u8 from, const char *end)
{
    unsigned int at = 0u;
    while (at < length)
    {
        const char *const found =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text + at, .cap = length - at, .byte = from);
        // the line end lies inside the text
        const unsigned int stop = (found != EMBED_NULL) ? (unsigned int)(found - text) : length;
        (void)mmgr_line_put_n(out, text + at, stop - at);
        mmgr_line_put(out, (found != EMBED_NULL) ? end : "");
        at = stop + 1u;
    }
}

// The call `call` of a text with the line ends of Windows. The answer is that of the call, or REDDO2D_NO_CELL
static unsigned int ends_called(const Reddo2dMapTextCfg *args, MapTextCall call)
{
    PlatformText plain;
    PlatformText out;
    if (args->out != EMBED_NULL)
    {
        *args->line_out = 0u;
        return REDDO2D_UNKNOWN;
    }
    platform_text_begun(&plain, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&out, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    ends_put(&plain.line, args->text, args->length, ENDS_RETURN, "");
    const char *const text = platform_text_bytes(&plain);
    Reddo2dMapTextCfg own = *args;
    own.text = text;
    // the copy is no longer than the text
    own.length = (unsigned int)platform_text_size(&plain);
    own.text_out = &out;
    unsigned int answer = (text != EMBED_NULL) ? call(&own) : REDDO2D_NO_CELL;
    if (answer == REDDO2D_READ)
    {
        const char *const bytes = platform_text_bytes(&out);
        answer = (bytes != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
        // the text is below REDDO2D_FILE_BYTES, its bound
        ends_put(&args->text_out->line, (bytes != EMBED_NULL) ? bytes : "",
                 (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&out) : 0u, ENDS_FEED, "\r\n");
        answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(&args->text_out->line)) ? REDDO2D_TOO_LARGE : answer;
    }
    platform_text_ended(&out);
    platform_text_ended(&plain);
    return answer;
}

// the bytes that one flush of a comparison takes
#define ENDS_STAGE 4096u

// The file that a comparison has for an output, and the bytes of it that came so far
typedef struct
{
    const char *file;
    unsigned int length;
    unsigned int at;
} EndsCompared;

// the flush of that output: 1 where the next `size` bytes of the file are those at `bytes`. Another byte ends the
// output
static int ends_compared(void *context, const char *bytes, embed_word size)
{
    // Explicit cast reads the context as the file of the comparison
    EndsCompared *const trip = (EndsCompared *)context;
    const int same =
        (size <= (trip->length - trip->at)) &&
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = trip->file + trip->at, .other = bytes, .bytes = size) == 0);
    // the bytes lie inside the file, whose length is an unsigned int
    trip->at += same ? (unsigned int)size : 0u;
    return same;
}

// whether the call `call` of `args` gives each byte of its file
static int ends_gives(const Reddo2dMapTextCfg *args, MapTextCall call)
{
    char stage[ENDS_STAGE];
    unsigned int line = 0u;
    EndsCompared trip = {args->file, args->file_length, 0u};
    VerbaLinea out = mmgr_line_over(stage, EMBED_SIZEOF(stage));
    out.flush = ends_compared;
    out.context = &trip;
    Reddo2dMapTextCfg own = *args;
    own.out = &out;
    own.text_out = EMBED_NULL;
    own.notes_out = EMBED_NULL;
    own.line_out = &line;
    return (call(&own) == REDDO2D_READ) && (mmgr_line_flush(&out) != EMBED_FALSE) && (trip.at == args->file_length);
}

int reddo2d_map_text_import_gives(const Reddo2dMapTextCfg *args)
{
    return ends_gives(args, reddo2d_map_text_imported);
}

int reddo2d_map_text_export_gives(const Reddo2dMapTextCfg *args)
{
    return ends_gives(args, reddo2d_map_text_exported);
}

unsigned int reddo2d_map_text_imported(const Reddo2dMapTextCfg *args)
{
    return ends_paired(args->text, args->length) ? ends_called(args, map_text_import) : map_text_import(args);
}

unsigned int reddo2d_map_text_exported(const Reddo2dMapTextCfg *args)
{
    const MapTextCall call = (args->version != EMBED_NULL) ? map_text_versioned : map_text_export;
    const unsigned int answer = ends_paired(args->text, args->length) ? ends_called(args, call) : call(args);
    if (answer == REDDO2D_READ)
    {
        map_past_noted(args);
    }
    return answer;
}
