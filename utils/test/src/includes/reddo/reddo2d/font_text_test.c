// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// font_text_test.c: the check of the font text. A bitmap font of each form goes into the text and comes back with each
// byte: a text file, an XML file and a binary. The text file has values with no quotes, a quote as a letter, blanks in
// columns, and a line that is no tag. Then come a change of a text and the refusals, each with its line
#include "../../../../../../includes/reddo/reddo2d/font_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 8192u
static char s_text[CHECK_TEXT];
static char s_back[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;
static unsigned int s_text_length;
static unsigned int s_back_length;

static const char s_lines[] = "info face=\"Trebuchet MS\" size=-32 charset= padding=0,  0, 0,  0 spacing=1,1\n"
                              "common lineHeight=32 base=25 scaleW=256 scaleH=128 pages=1 packed=0\n"
                              "page id=0 file=\"a & b.png\"\n"
                              "chars count=2\n"
                              "char id=34   x=155   y=75    xoffset=-1    letter=\"\"\"\n"
                              "char id=32   x=0     y=9     xoffset=0     letter=\"space\"  \n"
                              "\n"
                              "= no tag \"at all\"\n"
                              "kernings count=1\n"
                              "kerning first=34 second=32 amount=-2";
// the same with the line ends of Windows
static const char s_returns[] =
    "info face=\"A\" size=8\r\ncommon lineHeight=9 base=7\r\nchar id=65 x=0 y=0 letter=\"=\"\r\n";
// an element with nothing in it that has an end tag
static const char s_xml[] = "<?xml version=\"1.0\"?>\n<font>\n  <info face=\"A\" size=\"8\" chasrset=\"\"/>\n"
                            "  <common lineHeight=\"9\" base=\"7\"/>\n  <chars count=\"1\">\n"
                            "    <char id=\"34\" x=\"0\" y=\"0\" letter=\"&quot;\" />\n  </chars>\n"
                            "  <kernings count=\"0\">\n</kernings>\n</font>\n";

// A binary with each block. The bits of its `info` are smooth, unicode, bold and one that has no name
static const char s_binary[] = {'B', 'M', 'F', 3, //
                                1,   16,  0,   0,   0, (char)0xe0, (char)0xff, (char)0xd1, 0,   100, 0, 1,
                                1,   2,   3,   4,   5, 6,          2,          'A',        0, //
                                2,   15,  0,   0,   0, 32,         0,          25,         0,   0,   1, (char)0x80,
                                0,   2,   0,   1,   0, 3,          4,          4, //
                                3,   12,  0,   0,   0, 'p',        '0',        '.',        'p', 'n', 0, 'p',
                                '1', '.', 'p', 'n', 0, //
                                4,   20,  0,   0,   0, (char)0xa9, (char)0xd1, 1,          0,   1,   0, 2,
                                0,   3,   0,   4,   0, (char)0xff, (char)0xff, 5,          0,   6,   0, 1,
                                15, //
                                5,   0,   0,   0,   0};

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

// The text `text` copied into `out` of CHECK_TEXT bytes, terminated, and then ended. The answer is its length, 0 for a
// longer one
static unsigned int text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    const int whole = platform_text_read(text, 0ULL, out, kept);
    out[whole ? kept : 0ULL] = '\0';
    platform_text_ended(text);
    // the length is below CHECK_TEXT
    return whole ? (unsigned int)kept : 0u;
}

static unsigned int imported(const char *file, unsigned int length)
{
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_font_text.imported, Reddo2dFontTextCfg, .text = file, .length = length, .text_out = &text,
                   .notes_out = &notes, .owner = g_view_owner, .line_out = &s_line);
    (void)text_kept(&notes, s_notes);
    s_text_length = text_kept(&text, s_text);
    return answer;
}

static unsigned int exported(const char *from)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_font_text.exported, Reddo2dFontTextCfg, .text = from, .length = length_of(from),
                   .text_out = &text, .owner = g_view_owner, .line_out = &s_line);
    s_back_length = text_kept(&text, s_back);
    return answer;
}

// whether `text` has the terminated `part`
static int has(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

// the trip of the `length` bytes of `file` into the text and back
static void trip_checked(const char *file, unsigned int length, const char *what)
{
    const unsigned int in = imported(file, length);
    const unsigned int back = (in == REDDO2D_READ) ? exported(s_text) : in;
    check_that((back == REDDO2D_READ) && (s_back_length == length) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_back, .other = file, .bytes = length) == 0),
               what);
}

static void trips_checked(void)
{
    trip_checked(s_lines, length_of(s_lines), "a text file comes back with its blanks, its quotes and its odd line");
    check_that(has(s_text, "font text\nbare info charset\nbare info padding\ninfo face \"Trebuchet MS\" size -32 "),
               "a value that the file has with no quotes gives a statement `bare`");
    check_that(has(s_text, "char id 34   x 155   y 75    xoffset -1    letter \"&quot;\"\n") &&
                   has(s_text, "\nline \"= no tag &quot;at all&quot;\"\n"),
               "a line keeps its columns, and a quote is an entity");
    check_that(has(s_notes, "8: a line that is no tag with attributes\n") && !has(s_notes, "0: an export"),
               "the line that is no tag gives a note");
    trip_checked(s_returns, length_of(s_returns), "a text file with the line ends of Windows comes back with them");
    trip_checked(s_xml, length_of(s_xml), "an XML file comes back, also with an empty element that has an end tag");
    check_that(has(s_text, "font :\n  info face A size 8 chasrset \"\"\n") && (s_notes[0] == '\0'),
               "an XML file gives a text with the same words");
    trip_checked(s_binary, (unsigned int)EMBED_SIZEOF(s_binary), "a binary comes back with each block");
    check_that(has(s_text,
                   "font binary\ninfo size -32 smooth 1 unicode 1 italic 0 bold 1 fixedHeight 0 bits 1 charset 0 "
                   "stretchH 100 aa 1 padding 1,2,3,4 spacing 5,6 outline 2 face \"A\"\n"),
               "the bits of a binary have their names, and a bit with no name stays a number");
    check_that(has(s_text, "pages\npage id 0 file \"p0.pn\"\npage id 1 file \"p1.pn\"\nchars\nchar id 119209 x 1 ") &&
                   has(s_text, " xoffset -1 yoffset 5 ") && has(s_text, "chnl 15\nkernings\n"),
               "a binary gives a statement for each record, and for a block with no record");
}

static void changes_checked(void)
{
    check_that(
        (exported("font text\n; a comment\ncommon lineHeight 9 base 7\nchar id 65 letter \"A\"\n") == REDDO2D_READ) &&
            has(s_back, "common lineHeight=9 base=7\nchar id=65 letter=\"A\"\n") && !has(s_back, "comment"),
        "a text that a person wrote gives a file, with no comment in it");
    check_that((exported("font binary\nchars\nchar id 65 x 2 width 7 xadvance 8\n") == REDDO2D_READ) &&
                   (s_back_length == 29u) && (s_back[4] == 4) && (s_back[5] == 20) && (s_back[13] == 2),
               "a key that a binary needs and the text leaves out is 0");
}

static void refusals_checked(void)
{
    static const char s_early[] = {'B', 'M', 'F', 2};
    check_that(imported("one two\n", 8u) == REDDO2D_UNKNOWN, "a text with no tag of a font is a refusal");
    check_that(imported(s_early, 4u) == REDDO2D_RANGE, "a binary of another version is a refusal");
    check_that((imported(s_binary, 30u) == REDDO2D_UNREAD) && (s_line == 25u),
               "a block past the end of the file is a refusal at its byte");
    check_that((exported("; a comment\natlas :\nend\n") == REDDO2D_NO_HEAD) && (s_line == 2u),
               "a text of another kind is a refusal");
    check_that((exported("font text\nchar id\n") == REDDO2D_WORD_COUNT) && (s_line == 2u),
               "a key with no value is a refusal at its line");
    check_that((exported("font binary\nchar id 65\n") == REDDO2D_UNKNOWN) && (s_line == 2u),
               "a character before the statement `chars` is a refusal");
    check_that((exported("font binary\nchars\nchar id 65 letter A\n") == REDDO2D_UNKNOWN) && (s_line == 3u),
               "a key that a binary does not have is a refusal");
    check_that((exported("font binary\nchars\nchar id 65 x 65536\n") == REDDO2D_RANGE) && (s_line == 3u),
               "a number past its field is a refusal");
    check_that(exported("font binary\npages\npage id 1 file a.png\n") == REDDO2D_RANGE,
               "a page whose number is not its place is a refusal");
    check_that(exported("font binary\ninfo padding 1,2,3,4,5\n") == REDDO2D_RANGE,
               "a list with too many numbers is a refusal");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    trips_checked();
    changes_checked();
    refusals_checked();
    return check_ended();
}
