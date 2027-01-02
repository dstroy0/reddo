// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// text_kept.c: the bytes of a text as lines of comment at the end of its file (text_kept.h). The first line has the
// name of them. It has the word `cut` after that for a file with no line end at its end, as the lines need one there
#include "text_kept.h"
#include "map_text_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

// the name of the lines, and the one of a file with no line end at its end
#define KEPT_NAME " reddo.text\n"
#define KEPT_NAME_CUT " reddo.text cut\n"
// the bytes of a mark at most
#define KEPT_MARK 8u

// what the export of a file with the lines takes: the call with no lines, and the mark
typedef struct
{
    const Reddo2dKeptWay *way;
    const char *mark;
} KeptLined;

static unsigned int kept_length(const char *word)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = EMBED_SIZEOF(KEPT_NAME_CUT));
}

// whether the bytes `bytes` begin with the terminated word `word`
static int kept_begins(StatementWord bytes, const char *word)
{
    const unsigned int length = kept_length(word);
    return (bytes.length >= length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes.text, .other = word, .bytes = length) == 0);
}

// the whole text `text` as a word, empty with no cell
static StatementWord kept_bytes(PlatformText *text)
{
    const char *const bytes = platform_text_bytes(text);
    // the text is below REDDO2D_FILE_BYTES, its bound
    return (StatementWord){(bytes != EMBED_NULL) ? bytes : "",
                           (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(text) : 0u};
}

static void kept_text_begun(PlatformText *text, const CellOwner *owner)
{
    platform_text_begun(text, REDDO2D_FILE_BYTES, platform_owner_place(owner), PLATFORM_TIER_MOVABLE);
}

// The lines for the statements `statements` after the file `file`, onto `out`
static void kept_lines_put(VerbaLinea *out, StatementWord file, const char *mark, StatementWord statements)
{
    const int cut = (file.length != 0u) && (file.text[file.length - 1u] != '\n');
    unsigned int at = 0u;
    mmgr_line_put(out, cut ? "\n" : "");
    mmgr_line_put(out, mark);
    mmgr_line_put(out, cut ? KEPT_NAME_CUT : KEPT_NAME);
    while (at < statements.length)
    {
        // each statement has its line end
        const unsigned int next = statement_line(statements.text, statements.length, at).next;
        mmgr_line_put(out, mark);
        mmgr_line_ch(out, ' ');
        (void)mmgr_line_put_n(out, statements.text + at, next - at);
        at = next;
    }
}

unsigned int reddo2d_text_kept_put(const Reddo2dTextKeptCfg *args)
{
    PlatformText file;
    PlatformText statements;
    kept_text_begun(&file, args->way->owner);
    kept_text_begun(&statements, args->way->owner);
    const StatementWord out = kept_bytes(args->text_out);
    // the write of the lines can move the bytes of the output, and thus the file is a text of its own
    (void)mmgr_line_put_n(&file.line, out.text, out.length);
    const StatementWord own = kept_bytes(&file);
    const unsigned int answer = map_kept_found(args->way, (StatementWord){args->text, args->length}, own, &statements);
    const StatementWord kept = (answer == REDDO2D_READ) ? kept_bytes(&statements) : (StatementWord){"", 0u};
    if ((kept.length != 0u) && (args->mark[0] != '\0'))
    {
        kept_lines_put(&args->text_out->line, own, args->mark, kept);
    }
    else if ((kept.length != 0u) && (args->notes_out != EMBED_NULL))
    {
        mmgr_line_put(&args->notes_out->line, "1: ");
        mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.text-own"));
        mmgr_line_ch(&args->notes_out->line, '\n');
    }
    platform_text_ended(&statements);
    platform_text_ended(&file);
    return answer;
}

// the file of the text `text` with its lines
static unsigned int kept_lined(const void *args, StatementWord text, PlatformText *file)
{
    const KeptLined *const lined = (const KeptLined *)args;
    const unsigned int answer = lined->way->exported(lined->way->args, text, file);
    return (answer == REDDO2D_READ)
               ? EMBED_CALL(reddo2d_text_kept_put, Reddo2dTextKeptCfg, .way = lined->way, .text = text.text,
                            .length = text.length, .mark = lined->mark, .text_out = file)
               : answer;
}

// the text of a file with no lines
static unsigned int kept_lined_imported(const void *args, StatementWord file, PlatformText *text, PlatformText *notes)
{
    const KeptLined *const lined = (const KeptLined *)args;
    return lined->way->imported(lined->way->args, file, text, notes);
}

// The place of the first of the lines with the mark `mark` at the end of `file`, REDDO2D_NONE for a file with none.
// Each line after it is a comment too
static unsigned int kept_lines_at(StatementWord file, const char *mark)
{
    unsigned int end = ((file.length != 0u) && (file.text[file.length - 1u] == '\n')) ? file.length : 0u;
    while (end != 0u)
    {
        const char *const before =
            EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = file.text, .cap = end - 1u, .byte = '\n');
        // the line end lies inside the file
        const unsigned int from = (before != EMBED_NULL) ? ((unsigned int)(before - file.text) + 1u) : 0u;
        const StatementWord line = {file.text + from, end - from};
        if (!kept_begins(line, mark))
        {
            return REDDO2D_NONE;
        }
        const unsigned int past = kept_length(mark);
        const StatementWord name = {line.text + past, line.length - past};
        if (kept_begins(name, KEPT_NAME) || kept_begins(name, KEPT_NAME_CUT))
        {
            return from;
        }
        end = from;
    }
    return REDDO2D_NONE;
}

unsigned int reddo2d_text_kept_taken(const Reddo2dTextKeptCfg *args)
{
    const StatementWord file = {args->text, args->length};
    const unsigned int from = (args->mark[0] != '\0') ? kept_lines_at(file, args->mark) : REDDO2D_NONE;
    *args->taken_out = 0;
    if (from == REDDO2D_NONE)
    {
        return REDDO2D_READ;
    }
    const unsigned int past = kept_length(args->mark);
    const int cut = kept_begins((StatementWord){file.text + from + past, file.length - from - past}, KEPT_NAME_CUT);
    PlatformText statements;
    kept_text_begun(&statements, args->way->owner);
    unsigned int at = statement_line(file.text, file.length, from).next;
    while (at < file.length)
    {
        // kept_lines_at found the mark at each line, and a blank comes after it
        const unsigned int next = statement_line(file.text, file.length, at).next;
        const unsigned int own = ((next - at) > past) ? (at + past + 1u) : next;
        (void)mmgr_line_put_n(&statements.line, file.text + own, next - own);
        at = next;
    }
    const KeptLined lined = {args->way, args->mark};
    const Reddo2dKeptWay way = {&lined, args->way->owner, kept_lined_imported, kept_lined};
    const Reddo2dKept kept = {.file = file,
                              .bare = {file.text, (cut && (from != 0u)) ? (from - 1u) : from},
                              .statements = kept_bytes(&statements)};
    const unsigned int answer = map_kept_taken(&way, &kept, args->text_out, args->notes_out, args->taken_out);
    platform_text_ended(&statements);
    return answer;
}
