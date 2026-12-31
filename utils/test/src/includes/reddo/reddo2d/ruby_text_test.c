// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// ruby_text_test.c: the check of the text of a file of the Marshal format of Ruby. A file with each kind of value goes
// into the text and comes back with each byte. Then come the numbers at the ends of each size, a table, a packed
// script, and an edit that adds an object before a link. Last are the refusals, each with its place
#include "../../../../../../includes/reddo/reddo2d/ruby_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/deflate/deflate.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 8192u
static char s_text[CHECK_TEXT];
static char s_back[CHECK_TEXT];
static unsigned int s_back_size;
static char s_notes[CHECK_TEXT];
static unsigned int s_line;

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

// The text `text` copied into `out` of CHECK_TEXT bytes, terminated, and then ended. The answer is its size, and a
// longer one gives an empty text
static unsigned int text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    const int whole = platform_text_read(text, 0ULL, out, kept);
    out[whole ? kept : 0ULL] = '\0';
    platform_text_ended(text);
    // the comparison above keeps the size below CHECK_TEXT
    return whole ? (unsigned int)kept : 0u;
}

static unsigned int imported(const char *file, unsigned int size)
{
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_ruby_text.imported, Reddo2dRubyTextCfg, .text = file, .length = size, .text_out = &text,
                   .notes_out = &notes, .owner = g_view_owner, .line_out = &s_line);
    (void)text_kept(&notes, s_notes);
    (void)text_kept(&text, s_text);
    return answer;
}

static unsigned int exported(const char *from)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_ruby_text.exported, Reddo2dRubyTextCfg, .text = from, .length = length_of(from),
                   .text_out = &text, .owner = g_view_owner, .line_out = &s_line);
    s_back_size = text_kept(&text, s_back);
    return answer;
}

static int has(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

// whether the last export gave the `size` bytes at `file`
static int back_is(const char *file, unsigned int size)
{
    return (s_back_size == size) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_back, .other = file, .bytes = size) == 0);
}

// whether the `size` bytes at `file` come back with no note
static int trips(const char *file, unsigned int size)
{
    return (imported(file, size) == REDDO2D_READ) && (s_notes[0] == '\0') && (exported(s_text) == REDDO2D_READ) &&
           back_is(file, size);
}
// a file from a literal, whose last 0 is not in it
#define TRIPS(file_) trips(file_, EMBED_SIZEOF(file_) - 1u)

static void values_checked(void)
{
    // the hash {1 => nil, "a" => [true, false, 300], :b => 1.5}
    check_that(TRIPS("\x04\x08{\x08i\x06"
                     "0\"\x06"
                     "a[\x08TFi\x02\x2c\x01:\x06"
                     "bf\x08"
                     "1.5") &&
                   has(s_text, "format ruby 4.8 strings bare\nvalue hash :\n  key 1 nil\n"
                               "  key \"a\" [ true false 300 ]\n  key symbol b float \"1.5\"\nend\n"),
               "a hash comes back, and flat values share a line");
    // an object with two members, the second one a list with the same name and the same text two times
    check_that(TRIPS("\x04\x08o:\x09"
                     "A::B\x07:\x07@x\"\x06s:\x09@end[\x08;\x06@\x06o;\x00\x00"),
               "an object with a link and with a name that comes again comes back");
    check_that(has(s_text, "value object A::B x label 1 \"s\" :\n  \"@end\" list :\n    item symbol \"@x\"\n"),
               "a member has no sign before it, and one with the name of a statement has quotes");
    check_that(has(s_text, "    item link 1\n    item object A::B\n"), "an object that comes again is a link");
    // [I"é" with E true, "a" with none, I"x" with E false, a class, a big number, a hash with a default, a regexp]
    check_that(TRIPS("\x04\x08[\x0cI\"\x07\xc3\xa9\x06:\x06"
                     "ET\"\x06"
                     "aI\"\x06x\x06;\x00"
                     "Fc\x08"
                     "Foo"
                     "l+\x07\x01\x02\x03\x04}\x00i\x0fI/\x06"
                     "a\x01\x06;\x00"
                     "F"),
               "strings with each encoding, a class, a big number, a default and a regular expression come back");
    check_that(has(s_text, "format ruby 4.8 strings utf8\n") && has(s_text, "  item bare \"a\"\n") &&
                   has(s_text, "  item with :\n    item bare \"x\"\n    \"E\" false\n  end\n") &&
                   has(s_text, "  item class Foo\n  item big + \"01020304\"\n") && has(s_text, "    default 10\n") &&
                   has(s_text, "    item regexp 1 \"a\"\n"),
               "each of them has its words");
    check_that(TRIPS("\x04\x08S:\x06P\x06:\x06xe:\x06MC:\x06L[\x00") &&
                   has(s_text, "value struct P :\n  \"x\" extended M subclass L [ ]\nend\n"),
               "a struct, a module of an object and a subclass come back");
    check_that(TRIPS("\x04\x08U:\x06V[\x06u:\x06W\x08\x01\x02\xff") &&
                   has(s_text, "value marshal V list :\n  item dump W :\n    AQL/\n  end\nend\n"),
               "an object with bytes of its own comes back");
    check_that(TRIPS("\x04\x08i\x06\x04\x08:\x06"
                     "a") &&
                   has(s_text, "value 1\nvalue symbol a\n"),
               "a file with more than one value comes back");
    check_that(TRIPS("\x04\x08"
                     "f\x0c"
                     "0.8\x00\x99\x9a\x01") &&
                   has(s_text, "value float \"0.8:999a01\"\n"),
               "a float of an old Ruby has the hex of its last bytes");
}

static void numbers_checked(void)
{
    static const struct
    {
        const char *word;
        const char *bytes;
        unsigned int size;
    } s_numbers[] = {{"0", "\x00", 1u},
                     {"122", "\x7f", 1u},
                     {"123", "\x01\x7b", 2u},
                     {"255", "\x01\xff", 2u},
                     {"256", "\x02\x00\x01", 3u},
                     {"65536", "\x03\x00\x00\x01", 4u},
                     {"16777216", "\x04\x00\x00\x00\x01", 5u},
                     {"-123", "\x80", 1u},
                     {"-124", "\xff\x84", 2u},
                     {"-256", "\xff\x00", 2u},
                     {"-257", "\xfe\xff\xfe", 3u},
                     {"-65537", "\xfd\xff\xff\xfe", 4u},
                     {"-16777217", "\xfc\xff\xff\xff\xfe", 5u}};
    int whole = 1;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_numbers) / EMBED_SIZEOF(s_numbers[0])); at += 1u)
    {
        char file[16];
        char text[64];
        VerbaLinea line = mmgr_line_over(file, EMBED_SIZEOF(file));
        VerbaLinea wanted = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_put(&line, "\x04\x08i");
        (void)mmgr_line_put_n(&line, s_numbers[at].bytes, s_numbers[at].size);
        mmgr_line_put(&wanted, "\nvalue ");
        mmgr_line_put(&wanted, s_numbers[at].word);
        mmgr_line_ch(&wanted, '\n');
        (void)mmgr_line_finish(&wanted);
        whole = whole && trips(file, 3u + s_numbers[at].size) && has(s_text, text);
    }
    check_that(whole, "a number at each end of each size comes back");
}

static void classes_checked(void)
{
    check_that(TRIPS("\x04\x08u:\x0aTable\x25\x02\x00\x00\x00\x02\x00\x00\x00\x03\x00\x00\x00\x01\x00\x00\x00"
                     "\x06\x00\x00\x00\x01\x00\x02\x00\xff\xff\x04\x00\x05\x00\x06\x00") &&
                   has(s_text, "value table Table 2 3 :\n  1 2\n  -1 4\n  5 6\nend\n"),
               "a table has a line for each row");
    check_that(TRIPS("\x04\x08u:\x09Tone%\x00\x00\x00\x00\x00\x00\xf0\xbf\x00\x00\x00\x00\x00\x00\x00\x00"
                     "\x00\x00\x00\x00\x00\x00\xe0\x3f\x00\x00\x00\x00\x00\xe0\x6f\x40"),
               "a tone comes back");
    check_that(has(s_text, "value doubles Tone -1 0 0.5 255\n"), "a tone has its four numbers");
    check_that(TRIPS("\x04\x08u:\x0aTable\x08"
                     "abc") &&
                   has(s_text, "value dump Table :\n  YWJj\nend\n"),
               "a table that is not whole stays as its bytes");
}

static void script_checked(void)
{
    static const char s_script[] = "# a \"b\" & c\r\nputs 1\r\nend";
    unsigned char packed[128];
    char file[192];
    // a char and an unsigned char have the same bytes
    const long long made = deflate_zlib_encode(&(DeflateZlibRequest){.in = (const unsigned char *)s_script,
                                                                     .in_bytes = EMBED_SIZEOF(s_script) - 1u,
                                                                     .out = packed,
                                                                     .out_capacity = EMBED_SIZEOF(packed),
                                                                     .recipe = {9u, 8u, 15u, DEFLATE_ZLIB_DEFAULT}});
    VerbaLinea line = mmgr_line_over(file, EMBED_SIZEOF(file));
    mmgr_line_put(&line, "\x04\x08\"");
    // the bytes are fewer than 118, and thus one byte has their count
    mmgr_line_ch(&line, (char)(made + 5));
    (void)mmgr_line_put_n(&line, (const char *)packed, (made > 0) ? (embed_word)made : 0u);
    check_that((made > 0) && (made < 118) && trips(file, 4u + (unsigned int)made), "a packed script comes back");
    check_that(has(s_text, "value packed 9 8 15 0 crlf :\n  line \"# a &quot;b&quot; &amp; c\"\n  line \"puts 1\"\n"
                           "  part \"end\"\nend\n"),
               "the text has the lines of a script and the settings of its zlib");
    check_that(TRIPS("\x04\x08\"\x09"
                     "a\nb\r") &&
                   has(s_text, "value string :\n  line \"a\"\n  part \"b&#13;\"\nend\n"),
               "a string with a line end has its lines");
    check_that(TRIPS("\x04\x08\"\x08\x00\xff\x01") && has(s_text, "value bytes :\n  AP8B\nend\n"),
               "a string that is no text has its bytes");
}

static void edits_checked(void)
{
    static const char s_wanted[] = "\x04\x08[\x08\"\x06n\"\x06s@\x07";
    check_that((exported("format ruby 4.8 strings bare\n; a new one comes first\nvalue list :\n  item \"n\"\n"
                         "  item label 7 \"s\"\n  item link 7\nend\n") == REDDO2D_READ) &&
                   back_is(s_wanted, EMBED_SIZEOF(s_wanted) - 1u),
               "the export works out the number of a link again after an edit");
}

static void refusals_checked(void)
{
    check_that((imported("", 0u) == REDDO2D_NO_HEAD) && (imported("\x04\x07i\x00", 4u) == REDDO2D_NO_HEAD),
               "an empty file and another version are refusals");
    check_that((imported("\x04\x08[\x07i\x06", 6u) == REDDO2D_UNREAD) && (s_line >= 5u) &&
                   (imported("\x04\x08?\x00", 4u) == REDDO2D_UNREAD) &&
                   (imported("\x04\x08\"\x04\xff\xff\xff\x7f", 8u) == REDDO2D_UNREAD),
               "a file that is cut, a value of no kind and a count past the end are refusals");
    check_that((imported("\x04\x08[\x06@\x07", 6u) == REDDO2D_UNREAD) &&
                   (imported("\x04\x08;\x00", 4u) == REDDO2D_UNREAD),
               "a link to no object and the number of no name are refusals");
    check_that((exported("format other\n") == REDDO2D_NO_HEAD) &&
                   (exported("format ruby 4.8 strings bare\n") == REDDO2D_WORD_COUNT) &&
                   (exported("format ruby 4.8 strings bare\nvalue list :\n  item 1\n") == REDDO2D_BLOCK),
               "another text, a text with no value and a body with no end are refusals");
    check_that(
        (exported("format ruby 4.8 strings bare\nvalue list :\n  item link 3\nend\n") == REDDO2D_NAME_UNKNOWN) &&
            (s_line == 3u) &&
            (exported("format ruby 4.8 strings bare\nvalue table T 2 2 :\n  1 2\nend\n") == REDDO2D_WORD_COUNT) &&
            (exported("format ruby 4.8 strings bare\nvalue table T 1 :\n  40000\nend\n") == REDDO2D_RANGE) &&
            (exported("format ruby 4.8 strings bare\nvalue thing 1 :\nend\n") == REDDO2D_UNKNOWN),
        "a link with no label, a table with other numbers and a value of no kind are refusals");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    values_checked();
    numbers_checked();
    classes_checked();
    script_checked();
    edits_checked();
    refusals_checked();
    return check_ended();
}
