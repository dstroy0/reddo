// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// line_text_test.c: the check of the text of a compact atlas of Phaser 4. A file with each kind of line goes into the
// text and comes back with each byte, also with the line ends of Windows. The text gives the atlas of a game, with the
// images of a block, of a run, of an alias and of a second page. Last are the refusals, each with its line
#include "../../../../../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../../../../../includes/reddo/reddo2d/line_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 8192u
static char s_text[CHECK_TEXT];
static char s_back[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;

static const char s_file[] = "PCT:1.0\nP:one.png,RGBA8888,256,128,1\nP:two.png,RGBA8888,64,32,0\nF:hero\n"
                             "B:0,0,2,16,20|18,24,1,2\n0/run#08-10,0/idle~1,cat fish~2\n"
                             "coin|0|100,0,10,12\n0/jump|3|120,0,20,30|24,34,2,1\n\nA:coin=0/gold\n"
                             "#1\nbig|0|0,0,40,30\nX:a later line\nodd|007|1,2,3,4";
static const char s_returns[] = "PCT:1.0\r\nP:a.png,RGBA8888,8,8,0\r\nB:0,0,1,8,8\r\nall\r\n";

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
        EMBED_CALL(reddo2d_line_text.imported, Reddo2dLineTextCfg, .text = file, .length = length_of(file),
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
        EMBED_CALL(reddo2d_line_text.exported, Reddo2dLineTextCfg, .text = from, .length = length_of(from),
                   .text_out = &text, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&text, s_back);
    return answer;
}

// the text `from` as the atlas of a game into s_back: the answer
static unsigned int converted(const char *from)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const Reddo2dAtlasConvertCfg cfg = {.text = from,
                                        .length = length_of(from),
                                        .image = "s.png",
                                        .text_out = &text,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = reddo2d_atlas_pct_converted(&cfg);
    text_kept(&text, s_back);
    return answer;
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
}

static int has(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

static void trips_checked(void)
{
    check_that((imported(s_file) == REDDO2D_READ) && (exported(s_text) == REDDO2D_READ) && same(s_back, s_file),
               "a file with each kind of line comes back");
    check_that(has(s_text, "format pct 1.0\npage image one.png format RGBA8888 width 256 height 128 padding 1\n") &&
                   has(s_text, "trimX 1 trimY 2 names \"0/run#08-10,0/idle~1,cat fish~2\"\n") &&
                   has(s_text, "\nsprite name coin rotated false trimmed false x 100 y 0 width 10 height 12\n"),
               "a statement has the words of its record");
    check_that(has(s_text, "\nline \"X:a later line\"\nline odd|007|1,2,3,4") &&
                   same(s_notes, "13: a line that no record of the format fits\n"
                                 "14: a line that no record of the format fits\n"),
               "a line that no record fits stays with its bytes, with a note at its line");
    check_that((imported(s_returns) == REDDO2D_READ) && (s_notes[0] == '\0') && (exported(s_text) == REDDO2D_READ) &&
                   same(s_back, s_returns),
               "a file with the line ends of Windows comes back with them, also inside a block");
    check_that((exported("; by hand\nformat pct 1.0\npage image a.png format RGBA8888 width 8 height 8 padding 0\n"
                         "sprite name a trimmed true x 0 y 0 width 4 height 4 sourceWidth 8 sourceHeight 8 trimX 1 "
                         "trimY 2\n") == REDDO2D_READ) &&
                   same(s_back, "PCT:1.0\nP:a.png,RGBA8888,8,8,0\na|2|0,0,4,4|8,8,1,2\n"),
               "a text that a person wrote gives a file");
}

static void atlas_checked(void)
{
    (void)imported(s_file);
    check_that(converted(s_text) == REDDO2D_READ, "the text gives the atlas of a game");
    check_that(has(s_back, "one.png\nsize: 256, 128\nhero/run08\n  bounds: 1, 1, 16, 20\n") &&
                   has(s_back, "hero/run10\n  bounds: 1, 23, 16, 20\n") &&
                   has(s_back, "hero/idle\n  bounds: 19, 23, 16, 20\n") && has(s_back, "\ncat fish\n"),
               "the images of a block stand in rows with the padding of the page, each with its whole name");
    check_that(has(s_back, "hero/jump\n  bounds: 120, 0, 20, 30\n  offsets: 2, 3, 24, 34\n  rotate: 270\n"),
               "a turned image with cut edges has its place in the whole one");
    check_that(has(s_back, "hero/gold\n  bounds: 100, 0, 10, 12\n") &&
                   has(s_back, "two.png\nsize: 64, 32\nbig\n  bounds: 0, 0, 40, 30\n"),
               "an alias is its image once more, and a second page has its own images");
}

static void refusals_checked(void)
{
    check_that(imported("P:a.png\n") == REDDO2D_NO_HEAD, "a file with no first line of the format is a refusal");
    check_that(imported("PCT:2.0\n") == REDDO2D_RANGE, "a later version is a refusal, as in Phaser");
    check_that((exported("atlas :\n") == REDDO2D_NO_HEAD) && (s_line == 1u), "another text is a refusal");
    check_that((exported("format pct 1.0\nuse page two\n") == REDDO2D_NUMBER) && (s_line == 2u),
               "a number that does not read is a refusal at its line");
    check_that(exported("format pct 1.0\nfolder title a\n") == REDDO2D_UNKNOWN, "a key of no field is a refusal");
    check_that(exported("format pct 1.0\nfolder\n") == REDDO2D_WORD_COUNT, "a field with no value is a refusal");
    check_that((converted("format pct 1.0\nsprite name a x 0 y 0 width 1 height 1\n") == REDDO2D_NAME_UNKNOWN) &&
                   (converted("format pct 1.0\npage image a.png width 8 height 8\n"
                              "sprite name 3/a x 0 y 0 width 1 height 1\n") == REDDO2D_NAME_UNKNOWN) &&
                   (s_line == 3u),
               "an image on no page, or in no folder, is no image of a game");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    trips_checked();
    atlas_checked();
    refusals_checked();
    return check_ended();
}
