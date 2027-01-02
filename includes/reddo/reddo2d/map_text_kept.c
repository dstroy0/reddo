// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_kept.c: the bytes of a map text that its file has no place for (map_text.h). Those are a comment, an empty
// line, other blanks, the words after an `end` and the lines after the root. The export puts them in one comment of XML
// at the end of the file:
//
//     <!--reddo.text
//     indent "\t"
//     add 3 "; made by hand\n"
//     change 9 5 1 " of the ground"
//     drop 12
//     -->
//
// A number names a line of the text that the import makes of the file, from 0 on. `add` has a line before it. `change`
// has the bytes that the line keeps at its start and at its end, and the bytes between them. `drop` is a line that the
// text does not have. `indent` has the blanks for each depth, before the lines get their numbers.
//
// The import takes the lines in again where its export then gives each byte of the file. After a change of the file it
// does not, and the comment is then one like any other.
//
// The JSON of Tiled has the same lines in a member of its root (json_text_kept.c)
#include "map_text_internal.h"
#include "map_words.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

// the two ends of the comment
#define KEPT_OPENS "<!--reddo.text\n"
#define KEPT_CLOSES "-->\n"
#define KEPT_OPENS_LENGTH ((unsigned int)(EMBED_SIZEOF(KEPT_OPENS) - 1u))
#define KEPT_CLOSES_LENGTH ((unsigned int)(EMBED_SIZEOF(KEPT_CLOSES) - 1u))
// the blanks for each depth of a text of the import, and the words of a statement of the comment at most
#define KEPT_INDENT "  "
#define KEPT_WORDS 5u
// the bytes of a text that one read of a comparison takes
#define KEPT_PIECE 4096u

// A walk over the lines of a text, each with its line end. `line` is the next one, with no bytes after the last.
// `place` counts the lines before it. `depth` and `past` tell whether the root has its end before the line
typedef struct
{
    StatementWord text;
    StatementWord line;
    unsigned int place;
    unsigned int depth;
    int past;
} KeptWalk;

// the line from the byte `at` of `text` on, with its line end
static StatementWord kept_line(StatementWord text, unsigned int at)
{
    const StatementLine line = statement_line(text.text, text.length, at);
    // the last line can have no line end
    const unsigned int next = (line.next < text.length) ? line.next : text.length;
    return (StatementWord){text.text + at, (at < text.length) ? (next - at) : 0u};
}

static KeptWalk kept_walk(StatementWord text)
{
    return (KeptWalk){.text = text, .line = kept_line(text, 0u)};
}

static void kept_next(KeptWalk *walk)
{
    const StatementLine line = statement_line(walk->line.text, walk->line.length, 0u);
    const int ends = (walk->depth != 0u) && statement_begins(line, map_word_at(MAP_WORD_END));
    walk->depth += map_text_opens(line) ? 1u : 0u;
    walk->depth -= ends ? 1u : 0u;
    walk->past = walk->past || (ends && (walk->depth == 0u));
    // the line lies inside the text
    walk->line = kept_line(walk->text, (unsigned int)((walk->line.text + walk->line.length) - walk->text.text));
    walk->place += 1u;
}

// whether the line `line` is a row of tiles
static int kept_row(StatementWord line)
{
    const StatementLine own = statement_line(line.text, line.length, 0u);
    return (own.length != 0u) && (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = own.text, .at = 0u) != EMBED_FALSE);
}

// whether the file has no place for the line of `walk`: an empty one, a comment, or one after the root
static int kept_extra(const KeptWalk *walk)
{
    const StatementLine own = statement_line(walk->line.text, walk->line.length, 0u);
    return (walk->line.length != 0u) &&
           ((own.length == 0u) || (own.text[0] == ';') || (walk->past && !map_past_root(own)));
}

static int kept_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

// The bytes `bytes` in the letters of a statement. A comment of XML cannot have two hyphens, and thus the first of two
// is a letter
static void kept_letters_put(VerbaLinea *out, StatementWord bytes)
{
    unsigned int at = 0u;
    while (at < bytes.length)
    {
        const char *const two = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = bytes.text + at,
                                           .cap = bytes.length - at, .other = "--", .other_len = 2u, .other_cap = 2u);
        // the hyphens lie inside the bytes
        const unsigned int plain = (two != EMBED_NULL) ? (unsigned int)(two - (bytes.text + at)) : (bytes.length - at);
        map_letters_put(out, (StatementWord){bytes.text + at, plain});
        mmgr_line_put(out, (two != EMBED_NULL) ? "\\m" : "");
        at += plain + ((two != EMBED_NULL) ? 1u : 0u);
    }
}

// The bytes `bytes` in those letters, in double quotes. A bar is a letter too, as Phaser takes a line with two of them
// for an image
static void kept_quoted_put(VerbaLinea *out, StatementWord bytes)
{
    unsigned int at = 0u;
    mmgr_line_ch(out, '"');
    while (at < bytes.length)
    {
        const char *const bar = (const char *)EMBED_CALL(memor.chr, MemoriaCfg, .src = bytes.text + at, .val = '|',
                                                         .bytes = bytes.length - at);
        // the bar lies inside the bytes
        const unsigned int plain = (bar != EMBED_NULL) ? (unsigned int)(bar - (bytes.text + at)) : (bytes.length - at);
        kept_letters_put(out, (StatementWord){bytes.text + at, plain});
        mmgr_line_put(out, (bar != EMBED_NULL) ? "\\p" : "");
        at += plain + ((bar != EMBED_NULL) ? 1u : 0u);
    }
    mmgr_line_ch(out, '"');
}

// The blanks for each depth of the text `text`, by its first statement inside the root. The import gives `made` for the
// same file
static StatementWord kept_indent(StatementWord text, StatementWord made)
{
    KeptWalk own = kept_walk(text);
    KeptWalk other = kept_walk(made);
    while ((other.line.length != 0u) && (other.depth == 0u))
    {
        kept_next(&other);
    }
    while ((own.line.length != 0u) && ((own.depth == 0u) || kept_extra(&own)))
    {
        kept_next(&own);
    }
    const StatementLine line = statement_line(own.line.text, own.line.length, 0u);
    const StatementLine same = statement_line(other.line.text, other.line.length, 0u);
    const int is = (line.length != 0u) && (own.depth == 1u) && !own.past && !other.past &&
                   kept_same(statement_line_word(line), statement_line_word(same));
    // the line lies inside the text
    return is ? (StatementWord){own.line.text, (unsigned int)(line.text - own.line.text)}
              : (StatementWord){KEPT_INDENT, 2u};
}

// the text `made` of an import onto `out`, with the blanks `indent` for each depth
static void kept_indented_put(VerbaLinea *out, StatementWord made, StatementWord indent)
{
    KeptWalk walk = kept_walk(made);
    while (walk.line.length != 0u)
    {
        // the blanks lie inside the line
        const unsigned int blanks = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = walk.line.text,
                                                             .cap = walk.line.length, .other = " ");
        for (unsigned int at = 0u; at < (blanks / 2u); at += 1u)
        {
            (void)mmgr_line_put_n(out, indent.text, indent.length);
        }
        (void)mmgr_line_put_n(out, walk.line.text + blanks, walk.line.length - blanks);
        kept_next(&walk);
    }
}

// The bytes at the ends of `own` and `other` that are the same, `most` at most
static unsigned int kept_back(StatementWord own, StatementWord other, unsigned int most)
{
    unsigned int back = 0u;
    unsigned int step = most;
    while (step != 0u)
    {
        // a step that holds goes on from there, and one that does not is half as long the next time
        const unsigned int next = ((most - back) < step) ? (most - back) : step;
        const int same = EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text + own.length - back - next,
                                    .other = other.text + other.length - back - next, .bytes = next) == 0;
        back += same ? next : 0u;
        step = (same && (back == most)) ? 0u : (same ? step : (next / 2u));
    }
    return back;
}

static void kept_word_put(VerbaLinea *out, unsigned int word, unsigned int place)
{
    mmgr_line_put(out, map_word_at(word));
    mmgr_line_ch(out, ' ');
    mmgr_line_decimal(out, place, 1u);
}

// the statements that make the text `text` of the text `made` onto `out`
static void kept_found(StatementWord text, StatementWord made, VerbaLinea *out)
{
    KeptWalk own = kept_walk(text);
    KeptWalk other = kept_walk(made);
    while ((own.line.length != 0u) || (other.line.length != 0u))
    {
        const int both = (own.line.length != 0u) && (other.line.length != 0u);
        const int same = both && kept_same(own.line, other.line);
        const int adds = !same && ((other.line.length == 0u) || kept_extra(&own) ||
                                   (both && kept_row(own.line) && !kept_row(other.line)));
        const int drops = !same && !adds && ((own.line.length == 0u) || (kept_row(other.line) && !kept_row(own.line)));
        if (adds)
        {
            kept_word_put(out, MAP_WORD_ADD, other.place);
            mmgr_line_ch(out, ' ');
            kept_quoted_put(out, own.line);
        }
        else if (drops)
        {
            kept_word_put(out, MAP_WORD_DROP, other.place);
        }
        else if (!same)
        {
            const unsigned int most = (own.line.length < other.line.length) ? own.line.length : other.line.length;
            // the offset lies inside the two lines
            const unsigned int first = (unsigned int)EMBED_CALL(cellul.diff, CatenaFinitaCfg, .src = own.line.text,
                                                                .other = other.line.text, .cap = most);
            const unsigned int front = (first < most) ? first : most;
            const unsigned int back = kept_back(own.line, other.line, most - front);
            kept_word_put(out, MAP_WORD_CHANGE, other.place);
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, front, 1u);
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, back, 1u);
            mmgr_line_ch(out, ' ');
            kept_quoted_put(out, (StatementWord){own.line.text + front, own.line.length - front - back});
        }
        mmgr_line_put(out, same ? "" : "\n");
        if (!drops)
        {
            kept_next(&own);
        }
        if (!adds)
        {
            kept_next(&other);
        }
    }
}

// The next statement from the byte `next` of `statements` on into `words`, which holds KEPT_WORDS, with the place of
// its line into `place`. The answer is its count of words, 0 at the end and for a statement that does not read
static unsigned int kept_statement(StatementWord statements, unsigned int *next, StatementWord *words, double *place)
{
    unsigned int count = 0u;
    if (*next >= statements.length)
    {
        return 0u;
    }
    const StatementLine line = statement_line(statements.text, statements.length, *next);
    *next = line.next;
    const int read = (statement_words_put(line.text, line.length, words, KEPT_WORDS, &count) == REDDO2D_READ) &&
                     (count > 1u) && (count <= KEPT_WORDS) && (statement_number(words[1], place) == REDDO2D_READ);
    return read ? count : 0u;
}

// The line `line` with the change `words` onto `out`. The answer is 0 for a change that does not fit the line
static int kept_change_put(VerbaLinea *out, StatementWord line, const StatementWord *words)
{
    unsigned int front = 0u;
    unsigned int back = 0u;
    const int fits = (map_whole(words[2], MAP_SIDE_MOST, &front) == REDDO2D_READ) &&
                     (map_whole(words[3], MAP_SIDE_MOST, &back) == REDDO2D_READ) &&
                     (((unsigned long long)front + back) <= line.length);
    if (fits)
    {
        (void)mmgr_line_put_n(out, line.text, front);
        map_unquoted_put(out, words[4]);
        (void)mmgr_line_put_n(out, line.text + line.length - back, back);
    }
    return fits;
}

// The text that the statements `statements` make of the text `made`, onto `out`. The answer is 0 for statements that
// are not for that text
static int kept_taken(StatementWord statements, StatementWord made, VerbaLinea *out)
{
    KeptWalk walk = kept_walk(made);
    StatementWord words[KEPT_WORDS] = {{"", 0u}};
    double place = 0.0;
    unsigned int next = 0u;
    unsigned int count = kept_statement(statements, &next, words, &place);
    int fits = 1;
    while (fits && ((walk.line.length != 0u) || (count != 0u)))
    {
        const int here = (count != 0u) && (place == (double)walk.place);
        if (!here)
        {
            // a statement after the last line has no place
            fits = walk.line.length != 0u;
            (void)mmgr_line_put_n(out, walk.line.text, walk.line.length);
            kept_next(&walk);
            continue;
        }
        const int adds = (count == 3u) && statement_word_is(words[0], map_word_at(MAP_WORD_ADD));
        const int drops = (count == 2u) && statement_word_is(words[0], map_word_at(MAP_WORD_DROP));
        const int changes = (count == KEPT_WORDS) && statement_word_is(words[0], map_word_at(MAP_WORD_CHANGE));
        if (adds)
        {
            map_unquoted_put(out, words[2]);
        }
        fits = adds || ((walk.line.length != 0u) && (drops || (changes && kept_change_put(out, walk.line, words))));
        if (!adds)
        {
            kept_next(&walk);
        }
        count = kept_statement(statements, &next, words, &place);
    }
    return fits && (next >= statements.length);
}

// The blanks of the statement `indent` at the start of `statements`, which then begin after it
static void kept_indent_taken(StatementWord *statements, VerbaLinea *indent)
{
    StatementWord words[2] = {{"", 0u}};
    unsigned int count = 0u;
    const StatementLine line = statement_line(statements->text, statements->length, 0u);
    const int is = (statement_words_put(line.text, line.length, words, 2u, &count) == REDDO2D_READ) && (count == 2u) &&
                   statement_word_is(words[0], map_word_at(MAP_WORD_INDENT));
    map_unquoted_put(indent, is ? words[1] : (StatementWord){KEPT_INDENT, 2u});
    // the statement can be the last one, with no line after it
    const unsigned int next = (line.next < statements->length) ? line.next : statements->length;
    *statements = is ? (StatementWord){statements->text + next, statements->length - next} : *statements;
}

int map_kept_bytes(PlatformText *text, StatementWord *bytes_out)
{
    const char *const bytes = platform_text_bytes(text);
    // the text is below REDDO2D_FILE_BYTES, its bound
    *bytes_out = (StatementWord){(bytes != EMBED_NULL) ? bytes : "",
                                 (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(text) : 0u};
    return bytes != EMBED_NULL;
}

void map_kept_noted(PlatformText *notes, const char *id)
{
    if (notes != EMBED_NULL)
    {
        mmgr_line_put(&notes->line, "1: ");
        mmgr_line_put(&notes->line, command_line_message(id));
        mmgr_line_ch(&notes->line, '\n');
    }
}

// Whether the text `made` has the bytes of `text`, read a piece at a time. Most texts are those of an import, and one
// of them then needs no cell for a copy
static int kept_text_same(PlatformText *made, StatementWord text)
{
    char piece[KEPT_PIECE];
    int same = platform_text_size(made) == text.length;
    for (unsigned int at = 0u; same && (at < text.length); at += KEPT_PIECE)
    {
        const unsigned int bytes = ((text.length - at) < KEPT_PIECE) ? (text.length - at) : KEPT_PIECE;
        same = platform_text_read(made, at, piece, bytes) &&
               (EMBED_CALL(memor.cmp, MemoriaCfg, .src = piece, .other = text.text + at, .bytes = bytes) == 0);
    }
    return same;
}

static void kept_text_begun(PlatformText *text, const CellOwner *owner)
{
    platform_text_begun(text, REDDO2D_FILE_BYTES, platform_owner_place(owner), PLATFORM_TIER_MOVABLE);
}

unsigned int map_kept_found(const Reddo2dKeptWay *way, StatementWord text, StatementWord file, PlatformText *out)
{
    PlatformText made;
    PlatformText laid;
    kept_text_begun(&made, way->owner);
    kept_text_begun(&laid, way->owner);
    StatementWord again = {"", 0u};
    StatementWord whole = {"", 0u};
    unsigned int answer = way->imported(way->args, file, &made, EMBED_NULL);
    const int differs = (answer == REDDO2D_READ) && !kept_text_same(&made, text);
    answer = (differs && !map_kept_bytes(&made, &again)) ? REDDO2D_NO_CELL : answer;
    if (differs && (answer == REDDO2D_READ))
    {
        const StatementWord indent = kept_indent(text, again);
        kept_indented_put(&laid.line, again, indent);
        if (!statement_word_is(indent, KEPT_INDENT))
        {
            mmgr_line_put(&out->line, map_word_at(MAP_WORD_INDENT));
            mmgr_line_ch(&out->line, ' ');
            kept_quoted_put(&out->line, indent);
            mmgr_line_ch(&out->line, '\n');
        }
        answer = map_kept_bytes(&laid, &whole) ? REDDO2D_READ : REDDO2D_NO_CELL;
        if (answer == REDDO2D_READ)
        {
            kept_found(text, whole, &out->line);
        }
    }
    platform_text_ended(&laid);
    platform_text_ended(&made);
    return answer;
}

unsigned int map_kept_taken(const Reddo2dKeptWay *way, const Reddo2dKept *kept, PlatformText *text_out,
                            PlatformText *notes_out, int *taken)
{
    PlatformText made;
    PlatformText notes;
    PlatformText laid;
    PlatformText whole;
    PlatformText again;
    PlatformText unit;
    *taken = 0;
    kept_text_begun(&made, way->owner);
    kept_text_begun(&notes, way->owner);
    kept_text_begun(&laid, way->owner);
    kept_text_begun(&whole, way->owner);
    kept_text_begun(&again, way->owner);
    kept_text_begun(&unit, way->owner);
    unsigned int answer = way->imported(way->args, kept->bare, &made, &notes);
    if (answer == REDDO2D_READ)
    {
        StatementWord statements = kept->statements;
        kept_indent_taken(&statements, &unit.line);
        StatementWord own = {"", 0u};
        StatementWord indent = {"", 0u};
        StatementWord text = {"", 0u};
        StatementWord told = {"", 0u};
        // with no cell for one of them the lines stay a comment of the file
        int fits = map_kept_bytes(&made, &own) && map_kept_bytes(&unit, &indent);
        kept_indented_put(&laid.line, own, indent);
        fits = fits && map_kept_bytes(&laid, &own) && kept_taken(statements, own, &whole.line) &&
               map_kept_bytes(&whole, &text);
        *taken = fits && (way->exported(way->args, text, &again) == REDDO2D_READ) &&
                 kept_text_same(&again, kept->file) && map_kept_bytes(&notes, &told);
        if (*taken)
        {
            (void)mmgr_line_put_n(&text_out->line, text.text, text.length);
            if (notes_out != EMBED_NULL)
            {
                (void)mmgr_line_put_n(&notes_out->line, told.text, told.length);
            }
            answer = mmgr_line_ok(&text_out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
        }
    }
    platform_text_ended(&unit);
    platform_text_ended(&again);
    platform_text_ended(&whole);
    platform_text_ended(&laid);
    platform_text_ended(&notes);
    platform_text_ended(&made);
    return answer;
}

void map_kept_comment_put(VerbaLinea *out, StatementWord statements)
{
    if (statements.length != 0u)
    {
        mmgr_line_put(out, KEPT_OPENS);
        (void)mmgr_line_put_n(out, statements.text, statements.length);
        mmgr_line_put(out, KEPT_CLOSES);
    }
}

// the two calls of a file of XML
static unsigned int kept_xml_imported(const void *args, StatementWord file, PlatformText *text, PlatformText *notes)
{
    unsigned int line = 0u;
    Reddo2dMapTextCfg own = *(const Reddo2dMapTextCfg *)args;
    own.text = file.text;
    own.length = file.length;
    own.version = EMBED_NULL;
    own.text_out = text;
    own.notes_out = notes;
    own.root_out = EMBED_NULL;
    own.line_out = &line;
    return map_text_import(&own);
}

static unsigned int kept_xml_exported(const void *args, StatementWord text, PlatformText *file)
{
    unsigned int line = 0u;
    Reddo2dMapTextCfg own = *(const Reddo2dMapTextCfg *)args;
    own.text = text.text;
    own.length = text.length;
    own.version = EMBED_NULL;
    own.keeps = 1;
    own.text_out = file;
    own.notes_out = EMBED_NULL;
    own.root_out = EMBED_NULL;
    own.line_out = &line;
    return map_text_export(&own);
}

static Reddo2dKeptWay kept_xml(const Reddo2dMapTextCfg *args)
{
    return (Reddo2dKeptWay){args, args->owner, kept_xml_imported, kept_xml_exported};
}

unsigned int map_kept_put(const Reddo2dMapTextCfg *args, unsigned long long from)
{
    PlatformText lines;
    const Reddo2dKeptWay way = kept_xml(args);
    StatementWord file = {"", 0u};
    StatementWord kept = {"", 0u};
    kept_text_begun(&lines, args->owner);
    unsigned int answer = map_kept_bytes(args->text_out, &file) ? REDDO2D_READ : REDDO2D_NO_CELL;
    if (answer == REDDO2D_READ)
    {
        // the output has `from` bytes before the file
        const StatementWord own = {file.text + from, file.length - (unsigned int)from};
        answer = map_kept_found(&way, (StatementWord){args->text, args->length}, own, &lines);
    }
    answer = ((answer == REDDO2D_READ) && !map_kept_bytes(&lines, &kept)) ? REDDO2D_NO_CELL : answer;
    map_kept_comment_put(&args->text_out->line, kept);
    platform_text_ended(&lines);
    if (answer == REDDO2D_NO_CELL)
    {
        // the file is whole, and it lacks the comments alone
        map_kept_noted(args->notes_out, "reddo2d.note.text-large");
        answer = REDDO2D_READ;
    }
    return answer;
}

// The place of the comment at the end of the `length` bytes of the file `file`, REDDO2D_NONE for a file with none
static unsigned int kept_at(const char *file, unsigned int length)
{
    const unsigned int least = KEPT_OPENS_LENGTH + KEPT_CLOSES_LENGTH;
    const int closes =
        (length >= least) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = file + length - KEPT_CLOSES_LENGTH,
                                         .other = KEPT_CLOSES, .bytes = KEPT_CLOSES_LENGTH) == 0);
    unsigned int end = closes ? length : 0u;
    while (end >= KEPT_OPENS_LENGTH)
    {
        // the comment has no `<` of its own, or it is a later one than the comment of the text
        const char *const mark = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = file, .cap = end, .byte = '<');
        // the mark lies inside the file
        end = (mark != EMBED_NULL) ? (unsigned int)(mark - file) : 0u;
        if ((mark != EMBED_NULL) && ((length - end) >= least) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = mark, .other = KEPT_OPENS, .bytes = KEPT_OPENS_LENGTH) == 0))
        {
            return end;
        }
    }
    return REDDO2D_NONE;
}

int map_kept_split(StatementWord file, Reddo2dKept *kept)
{
    const unsigned int at = kept_at(file.text, file.length);
    if (at == REDDO2D_NONE)
    {
        return 0;
    }
    // kept_at found the two ends of the comment
    *kept = (Reddo2dKept){
        .file = file,
        .bare = {file.text, at},
        .statements = {file.text + at + KEPT_OPENS_LENGTH, file.length - at - KEPT_OPENS_LENGTH - KEPT_CLOSES_LENGTH}};
    return 1;
}

unsigned int map_kept_import(const Reddo2dMapTextCfg *args, int *taken)
{
    const Reddo2dKeptWay way = kept_xml(args);
    Reddo2dKept kept;
    *taken = 0;
    return map_kept_split((StatementWord){args->text, args->length}, &kept)
               ? map_kept_taken(&way, &kept, args->text_out, args->notes_out, taken)
               : REDDO2D_READ;
}
