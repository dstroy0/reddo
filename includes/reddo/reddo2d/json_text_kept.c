// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_kept.c: the bytes of a text that its JSON file has no place for (json_text.h). JSON has no comments, and
// thus the lines of map_text_kept.c are a string in the first member of the root:
//
//     {"reddo.text":"add 3 \"; made by hand\\n\"\n", "compressionlevel":-1,
//
// Tiled, LDtk and the runtime of DragonBones read the members that they know and pass by each other one. The file with
// no such member has the same bytes before and after it. A property list of Cocos2d is XML, and its comment has the
// lines.
//
// A root that is a list, or an object with no members, has no place for it. A file of GameMaker has none too, as nobody
// tells what its loader does with another member. The export then gives a note
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_text_internal.h"
#include "map_words.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

// The member up to its string, and the two bytes after that
#define KEPT_MEMBER "\"reddo.text\":\""
#define KEPT_MEMBER_END "\","
#define KEPT_MEMBER_LENGTH ((unsigned int)(EMBED_SIZEOF(KEPT_MEMBER) - 1u))
#define KEPT_END_LENGTH ((unsigned int)(EMBED_SIZEOF(KEPT_MEMBER_END) - 1u))
// the bytes that come before the root, which has the mark of UTF-8 in it, and those that a string has as an escape
#define KEPT_BEFORE "\xef\xbb\xbf \t\r\n"
#define KEPT_BLANKS " \t\r\n"
#define KEPT_ESCAPED                                                                                                   \
    "\"\\\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e\x0f\x10\x11\x12\x13\x14\x15\x16\x17\x18\x19\x1a\x1b" \
    "\x1c\x1d\x1e\x1f"

// The place after the brace of the root of `file`, or 0 for a root with no members
static unsigned int kept_root(StatementWord file)
{
    // the spans lie inside the file
    const unsigned int brace = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = file.text,
                                                        .cap = file.length, .other = KEPT_BEFORE);
    if ((brace >= file.length) || (file.text[brace] != '{'))
    {
        return 0u;
    }
    const unsigned int first = brace + 1u +
                               (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = file.text + brace + 1u,
                                                        .cap = file.length - brace - 1u, .other = KEPT_BLANKS);
    return ((first < file.length) && (file.text[first] == '"')) ? (brace + 1u) : 0u;
}

// the bytes `bytes` in a string of JSON
static void kept_string_put(VerbaLinea *out, StatementWord bytes)
{
    unsigned int at = 0u;
    while (at < bytes.length)
    {
        // the span lies inside the bytes
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = bytes.text + at,
                                                            .cap = bytes.length - at, .other = KEPT_ESCAPED);
        (void)mmgr_line_put_n(out, bytes.text + at, plain);
        at += plain;
        if (at < bytes.length)
        {
            const char byte = bytes.text[at];
            const int named = (byte == '"') || (byte == '\\') || (byte == '\n');
            mmgr_line_put(out, named ? "\\" : "\\u");
            if (named)
            {
                mmgr_line_ch(out, (byte == '\n') ? 'n' : byte);
            }
            else
            {
                // Explicit cast gives the byte with no sign
                mmgr_line_hex(out, (embed_u8)byte, 4u);
            }
            at += 1u;
        }
    }
}

// The bytes of the string `string` of JSON onto `out`, as kept_string_put makes it. The answer is 0 for another escape
static int kept_string_taken(VerbaLinea *out, StatementWord string)
{
    unsigned int at = 0u;
    int known = 1;
    while (known && (at < string.length))
    {
        // the span lies inside the string
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = string.text + at,
                                                            .cap = string.length - at, .other = "\\");
        (void)mmgr_line_put_n(out, string.text + at, plain);
        at += plain;
        if (at >= string.length)
        {
            break;
        }
        const char letter = ((at + 1u) < string.length) ? string.text[at + 1u] : '\0';
        if (letter == 'u')
        {
            char digits[5] = "";
            known = (string.length - at) >= 6u;
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = digits, .src = string.text + at + 2u, .bytes = known ? 4u : 0u);
            const embed_word byte = EMBED_CALL(cellul.to_ulong_in, TransfiguroCfg, .src = digits, .base = 16u);
            known = known && (byte != 0u) && (byte < 0x20u);
            // the comparison above holds the byte
            mmgr_line_ch(out, (char)byte);
            at += 6u;
            continue;
        }
        known = (letter == '"') || (letter == '\\') || (letter == 'n');
        mmgr_line_ch(out, (letter == 'n') ? '\n' : letter);
        at += 2u;
    }
    return known;
}

// the string that begins at the byte `at` of `file`, up to its quote
static StatementWord kept_string(StatementWord file, unsigned int at)
{
    unsigned int next = at;
    int open = 1;
    while (open)
    {
        // the span lies inside the file
        next += (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = file.text + next,
                                         .cap = file.length - next, .other = "\"\\");
        // an escape has two bytes at least, and the second one can be a quote
        open = ((next + 1u) < file.length) && (file.text[next] == '\\');
        next += open ? 2u : 0u;
    }
    return (StatementWord){file.text + at, next - at};
}

// the two calls of a JSON file
static unsigned int kept_json_imported(const void *args, StatementWord file, PlatformText *text, PlatformText *notes)
{
    unsigned int line = 0u;
    unsigned int root = 0u;
    Reddo2dJsonTextCfg own = *(const Reddo2dJsonTextCfg *)args;
    own.text = file.text;
    own.length = file.length;
    own.text_out = text;
    own.notes_out = notes;
    own.root_out = (notes != EMBED_NULL) ? own.root_out : &root;
    own.line_out = &line;
    return reddo2d_json_text_imported(&own);
}

static unsigned int kept_json_exported(const void *args, StatementWord text, PlatformText *file)
{
    unsigned int line = 0u;
    unsigned int root = 0u;
    Reddo2dJsonTextCfg own = *(const Reddo2dJsonTextCfg *)args;
    own.text = text.text;
    own.length = text.length;
    own.keeps = 1;
    own.text_out = file;
    own.notes_out = EMBED_NULL;
    own.root_out = &root;
    own.line_out = &line;
    return reddo2d_json_text_exported(&own);
}

// the whole text `text` as a word, empty with no cell
static StatementWord kept_bytes(PlatformText *text)
{
    const char *const bytes = platform_text_bytes(text);
    // the text is below REDDO2D_FILE_BYTES, its bound
    return (StatementWord){(bytes != EMBED_NULL) ? bytes : "",
                           (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(text) : 0u};
}

// A note for a text with bytes that its file has no place for
static void kept_noted(const Reddo2dJsonTextCfg *args)
{
    if (args->notes_out != EMBED_NULL)
    {
        mmgr_line_put(&args->notes_out->line, "1: ");
        mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.text-own"));
        mmgr_line_ch(&args->notes_out->line, '\n');
    }
}

unsigned int json_kept_put(const Reddo2dJsonTextCfg *args, StatementWord file)
{
    const Reddo2dKeptWay way = {args, args->owner, kept_json_imported, kept_json_exported};
    const int listed = args->program == REDDO2D_JSON_COCOS;
    const unsigned int brace = (args->program == REDDO2D_JSON_GAMEMAKER) ? 0u : kept_root(file);
    VerbaLinea *const out = &args->text_out->line;
    PlatformText lines;
    platform_text_begun(&lines, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer = map_kept_found(&way, (StatementWord){args->text, args->length}, file, &lines);
    const StatementWord kept = (answer == REDDO2D_READ) ? kept_bytes(&lines) : (StatementWord){"", 0u};
    (void)mmgr_line_put_n(out, file.text, brace);
    if ((kept.length != 0u) && !listed && (brace == 0u))
    {
        kept_noted(args);
    }
    if ((kept.length != 0u) && (brace != 0u))
    {
        mmgr_line_put(out, KEPT_MEMBER);
        kept_string_put(out, kept);
        mmgr_line_put(out, KEPT_MEMBER_END);
    }
    (void)mmgr_line_put_n(out, file.text + brace, file.length - brace);
    map_kept_comment_put(out, listed ? kept : (StatementWord){"", 0u});
    platform_text_ended(&lines);
    return (answer != REDDO2D_READ) ? answer : (mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_TOO_LARGE);
}

unsigned int json_kept_import(const Reddo2dJsonTextCfg *args, int *taken)
{
    const StatementWord file = {args->text, args->length};
    const unsigned int brace = kept_root(file);
    const unsigned int from = brace + KEPT_MEMBER_LENGTH;
    Reddo2dKept listed;
    *taken = 0;
    if ((args->program == REDDO2D_JSON_COCOS) && map_words_ready() && map_kept_split(file, &listed))
    {
        const Reddo2dKeptWay way = {args, args->owner, kept_json_imported, kept_json_exported};
        return map_kept_taken(&way, &listed, args->text_out, args->notes_out, taken);
    }
    if ((brace == 0u) || (file.length < (from + KEPT_END_LENGTH)) ||
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = file.text + brace, .other = KEPT_MEMBER,
                    .bytes = KEPT_MEMBER_LENGTH) != 0))
    {
        return REDDO2D_READ;
    }
    const StatementWord string = kept_string(file, from);
    const unsigned int after = from + string.length + KEPT_END_LENGTH;
    unsigned int answer = REDDO2D_READ;
    if ((after <= file.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = file.text + from + string.length,
                                              .other = KEPT_MEMBER_END, .bytes = KEPT_END_LENGTH) == 0))
    {
        const Reddo2dKeptWay way = {args, args->owner, kept_json_imported, kept_json_exported};
        PlatformText bare;
        PlatformText lines;
        platform_text_begun(&bare, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        platform_text_begun(&lines, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        (void)mmgr_line_put_n(&bare.line, file.text, brace);
        (void)mmgr_line_put_n(&bare.line, file.text + after, file.length - after);
        if (kept_string_taken(&lines.line, string))
        {
            const Reddo2dKept kept = {.file = file, .bare = kept_bytes(&bare), .statements = kept_bytes(&lines)};
            answer = map_kept_taken(&way, &kept, args->text_out, args->notes_out, taken);
        }
        platform_text_ended(&lines);
        platform_text_ended(&bare);
    }
    return answer;
}
