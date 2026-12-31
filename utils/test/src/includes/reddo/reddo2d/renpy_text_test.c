// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// renpy_text_test.c: the check of the text of a script of Ren'Py. Scripts with each kind of line go into the text and
// come back with each byte. Then come the atlas of a game from the images of a script, and the refusals with their
// lines
#include "../../../../../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../../../../../includes/reddo/reddo2d/renpy_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 8192u
static char s_text[CHECK_TEXT];
static char s_back[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

// the text `text` copied into `out` of CHECK_TEXT bytes, terminated, and then ended. A longer one gives an empty text
static void text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    const int whole = platform_text_read(text, 0ULL, out, kept);
    out[whole ? kept : 0ULL] = '\0';
    platform_text_ended(text);
}

static unsigned int imported(const char *file)
{
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_renpy_text.imported, Reddo2dRenpyTextCfg, .text = file, .length = length_of(file),
                   .text_out = &text, .notes_out = &notes, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&text, s_text);
    return answer;
}

static unsigned int exported(const char *from)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_renpy_text.exported, Reddo2dRenpyTextCfg, .text = from, .length = length_of(from),
                   .text_out = &text, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&text, s_back);
    return answer;
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
}

// whether the file `file` comes back with each byte and with no note, and its text is `text`. EMBED_NULL is any text
static int trips(const char *file, const char *text)
{
    return (imported(file) == REDDO2D_READ) && (s_notes[0] == '\0') && ((text == EMBED_NULL) || same(s_text, text)) &&
           (exported(s_text) == REDDO2D_READ) && same(s_back, file);
}

static void lines_checked(void)
{
    check_that(trips("# The start.\nlabel start:\n\n    scene bg room\n    e \"Say \\\"hi\\\" & go.\"\n\n"
                     "    menu:\n        \"Yes\":\n            jump yes\n\nlabel yes:\n    return\n",
                     "format renpy\n; The start.\nlabel start :\n\n  scene bg room\n"
                     "  e \"Say &quot;hi&quot; &amp; go.\"\n\n  menu :\n    \"Yes\" :\n      jump yes\n    end\n  end\n"
                     "end\n\nlabel yes :\n  return\nend\n"),
               "a label, a line of a person and a menu come back, with the comments and the empty lines");
    check_that(trips("define e = Character(_(\"Eve\"), color=\"#fff\")\n$ x = [1, 2]  # two\nif 'a' in x:\n    pass\n",
                     "format renpy\ndefine e = code \"Character(_(&quot;Eve&quot;), color=&quot;#fff&quot;)\"\n"
                     "$ x = code \"[1, 2]\" comment \"  # two\"\nif code \"'a'\" in x :\n  pass\nend\n"),
               "a part with brackets or another quote is code, and a comment after a line stays");
    check_that(trips("init python:\n    def f(a):\n        # deep\n        return a\n\n    x = \"\"\"\none\n    "
                     "\"\"\"\n    # last\n"
                     "label a:\n    pass\n",
                     "format renpy\ninit python :\n  code \"def f(a):\"\n  code \"    # deep\"\n"
                     "  code \"    return a\"\n\n  code \"x = &quot;&quot;&quot;\"\n  line \"one\"\n"
                     "  code \"&quot;&quot;&quot;\"\n  ; last\nend\nlabel a :\n  pass\nend\n"),
               "a block of Python has its lines, with the blanks after those of the block");
    check_that(trips("label a:\n    \"\"\"\n    One.\n\n    Two.\n    \"\"\"\n    $ y = (1,\n        2)\n", EMBED_NULL),
               "a string and a bracket over more lines come back");
}

static void layouts_checked(void)
{
    check_that(
        trips("\xef\xbb\xbflabel a:\r\n  pass\r\n  return", "format renpy bom crlf open indent 2\nlabel a :\n"
                                                            "  pass\n  return\nend\n"),
        "the mark of UTF-8, the line ends of Windows, a last line with no end and another indent have their words");
    check_that(trips("label a:\n    show  b\n     hide b\n  \n  # odd\n    end\n    code = 1 \n", EMBED_NULL),
               "lines with other blanks, and words of the text of reddo, come back");
    check_that(trips("", "format renpy\n") && trips("\n", "format renpy\n\n") && trips("# a", EMBED_NULL),
               "a script with no line, with an empty one and with a comment alone come back");
    check_that(trips("a\r\nb\n", EMBED_NULL) && trips("python:\n    # a \n    b\n", EMBED_NULL) &&
                   trips("menu:\nlabel b:\n# c\n", EMBED_NULL),
               "a script with both line ends, one with blanks after a comment, and one with an empty block come back");
}

// the size of an image of the check, whose folder is one folder up. It is `sized` of atlas_convert.h
static int image_sized(void *context, const char *path, unsigned int *up, unsigned int *width, unsigned int *height)
{
    (void)context;
    *up = 1u;
    *width = 64u;
    *height = 32u;
    return same(path, "upward://a.png") || same(path, "upward://images/b.webp");
}

// the script `file` as the atlas of a game into s_back: the answer
static unsigned int converted(const char *file)
{
    PlatformText text;
    PlatformText notes;
    if (imported(file) != REDDO2D_READ)
    {
        return REDDO2D_UNREAD;
    }
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const Reddo2dAtlasConvertCfg cfg = {.text = s_text,
                                        .length = length_of(s_text),
                                        .image = "s.png",
                                        .sized = image_sized,
                                        .text_out = &text,
                                        .notes_out = &notes,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = reddo2d_atlas_renpy_converted(&cfg);
    text_kept(&notes, s_notes);
    text_kept(&text, s_back);
    return answer;
}

static void atlas_checked(void)
{
    check_that(
        (converted("image bg room = \"a.png\"  # the room\nimage black = \"#000\"\nimage eve walk:\n    \"a.png\"\n"
                   "    pause .25\n    \"b.webp\"\n    0.1\n    pause 0.0004\n    repeat\n") == REDDO2D_READ) &&
            (s_notes[0] == '\0') &&
            same(s_back, "../a.png\nsize: 64, 32\nbg room\n  bounds: 0, 0, 64, 32\n"
                         "eve walk\n  bounds: 0, 0, 64, 32\n  index: 0\n  duration: 250\n\n"
                         "../images/b.webp\nsize: 64, 32\neve walk\n  bounds: 0, 0, 64, 32\n  index: 1\n"
                         "  duration: 100\n"),
        "an image and an animation of a script are regions, with the times of its pauses");
    check_that(
        (converted("image a:\n    \"a.png\"\n    linear 1.0 xpos 5\nimage b = \"no.png\"\nimage c:\n    \"a.png\"\n") ==
         REDDO2D_READ) &&
            same(s_back, "../a.png\nsize: 64, 32\nc\n  bounds: 0, 0, 64, 32\n") &&
            same(s_notes, "0: the image `a` moves or changes in its block, and it is not in the atlas\n"
                          "0: the image `b` names a file that is not there, and it is not in the atlas\n"),
        "an image that moves and one whose file is not there have a note");
    check_that((converted("image a = \"a.png\"\nimage a = \"b.webp\"\n") == REDDO2D_READ) && (s_back[0] == '\0') &&
                   (s_notes[0] != '\0') && (converted("label a:\n    pass\n") == REDDO2D_READ) && (s_back[0] == '\0') &&
                   (s_notes[0] == '\0'),
               "two images of one name give a note and no atlas, and a script with no image gives none");
}

static void refusals_checked(void)
{
    check_that((imported("label a:\n    \"open\n") == REDDO2D_UNREAD) && (s_line == 2u) &&
                   (imported("$ x = (1\n") == REDDO2D_UNREAD) && (imported("a\n$ x = 1)\n") == REDDO2D_UNREAD) &&
                   (s_line == 2u),
               "a string or a bracket with no pair is a refusal at its line");
    check_that((exported("format other\n") == REDDO2D_NO_HEAD) &&
                   (exported("format renpy wide\n") == REDDO2D_NO_HEAD) &&
                   (exported("format renpy\nlabel a :\n  pass\n") == REDDO2D_BLOCK) &&
                   (exported("format renpy\nend\n") == REDDO2D_BLOCK) && (s_line == 2u) &&
                   (exported("format renpy\nline a b\n") == REDDO2D_WORD_COUNT),
               "another text, a body with no end, an end with no body and a line with other words are refusals");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    lines_checked();
    layouts_checked();
    atlas_checked();
    refusals_checked();
    return check_ended();
}
