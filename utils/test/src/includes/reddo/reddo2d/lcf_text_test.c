// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// lcf_text_test.c: the check of the text of a file of RPG Maker 2000. A map with an event, a database and a tree of
// maps go into the text and come back with each byte. So do parts that the ruleset does not have, and counts that are
// not those of the writer. Then comes a text that a person changed. Last are the refusals, each with its place
#include "../../../../../../includes/reddo/reddo2d/lcf_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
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
        EMBED_CALL(reddo2d_lcf_text.imported, Reddo2dLcfTextCfg, .text = file, .length = size, .text_out = &text,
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
        EMBED_CALL(reddo2d_lcf_text.exported, Reddo2dLcfTextCfg, .text = from, .length = length_of(from),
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

// whether the `size` bytes at `file` come back
static int trips(const char *file, unsigned int size)
{
    return (imported(file, size) == REDDO2D_READ) && !has(s_notes, "does not give each byte") &&
           (exported(s_text) == REDDO2D_READ) && back_is(file, size);
}
// a file from a literal, whose last 0 is not in it
#define TRIPS(file_) trips(file_, EMBED_SIZEOF(file_) - 1u)

// A map of 2 by 2 with one event. Its page has a condition, a route with two moves, and two commands
static const char s_map[] =
    "\x0a\x4c\x63\x66\x4d\x61\x70\x55\x6e\x69\x74\x02\x01\x02\x03\x01\x02\x47\x08\x01\x00\x02\x00\xff"
    "\xff\x04\x00\x48\x00\x51\x3f\x01\x01\x01\x03\x45\x56\x31\x02\x01\x07\x05\x32\x01\x01\x02\x05\x01"
    "\x02\x00\x00\x00\x29\x0c\x0b\x01\x06\x0c\x06\x20\x05\x22\x01\x61\x03\x00\x33\x01\x15\x34\x15\xce"
    "\x7e\x00\x02\x68\x69\x02\x05\x8f\xff\xff\xff\x7f\x0a\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00";
// a database with two switches, the second one with a name of an unknown encoding
static const char s_database[] =
    "\x0b\x4c\x63\x66\x44\x61\x74\x61\x42\x61\x73\x65\x17\x0d\x02\x01\x01\x02\x61\x26\x00\x02\x01\x02"
    "\x82\xa0\x00\x1a\x00";
// a tree with the maps 0 and -1
static const char s_tree[] =
    "\x0a\x4c\x63\x66\x4d\x61\x70\x54\x72\x65\x65\x02\x00\x01\x01\x72\x00\x8f\xff\xff\xff\x7f\x02\x00"
    "\x00\x02\x00\x8f\xff\xff\xff\x7f\x01\x01\x01\x01\x00";
// a map with the part 121, and with a width that has more bytes than it needs
static const char s_raw[] =
    "\x0a\x4c\x63\x66\x4d\x61\x70\x55\x6e\x69\x74\x01\x01\x05\x79\x03\x01\x02\xff\x02\x02\x80\x05\x00";
// a skill with the count 7 of two states, and with no count of its attributes
static const char s_counts[] =
    "\x0b\x4c\x63\x66\x44\x61\x74\x61\x42\x61\x73\x65\x0c\x0d\x01\x01\x29\x01\x07\x2a\x02\x01\x00\x2c"
    "\x01\x01\x00";
// a map with one event of the name `new`
static const char s_new[] = "\x0a\x4c\x63\x66\x4d\x61\x70\x55\x6e\x69\x74\x51\x08\x01\x01\x01\x03\x6e\x65\x77\x00\x00";

static void map_checked(void)
{
    check_that(TRIPS(s_map) && (s_notes[0] == '\0'), "a map with an event comes back");
    check_that(has(s_text, "format lcf\nMap width 2 height 2 :\n  lower_layer :\n    1 2\n    -1 4\n  end\n"
                           "  upper_layer none\n  events :\n    Event 1 name \"EV1\" x 7 :\n      pages :\n"
                           "        EventPage 1 :\n"),
               "a row of tiles has a line, and the short members share one");
    check_that(has(s_text, "          condition :\n            flags 0 0\n          end\n"
                           "          move_route :\n            move_commands :\n              move 32 5\n"
                           "              move 34 \"a\" 3\n            end\n          end\n"),
               "a route has a line for each move");
    check_that(has(s_text, "          event_commands :\n            command 10110 0 \"hi\" 5 -1\n"
                           "            command 10 0 \"\"\n          end\n"),
               "an event has a line for each command, and the text has no count of bytes");
}

static void others_checked(void)
{
    check_that(TRIPS(s_database) && (s_notes[0] == '\0') &&
                   has(s_text, "Database :\n  switches :\n    Switch 1 name \"a&amp;\"\n"
                               "    Switch 2 name \"&x82;&xa0;\"\n  end\n  version none\nend\n"),
               "a database comes back, with a byte of an unknown encoding as its hex");
    check_that(TRIPS(s_tree) &&
                   has(s_text, "TreeMap :\n  maps :\n    MapInfo 0 name \"r\"\n    MapInfo -1 parent_map none\n  end\n"
                               "  tree_order :\n    0 -1\n  end\n  active_node 1\n  start party_map_id 1\nend\n"),
               "a tree of maps comes back, and a number can be below 0");
    check_that(
        TRIPS(s_raw) &&
            has(s_text, "Map chipset_id 5 :\n  raw 121 :\n    0102ff\n  end\n  raw 2 :\n    8005\n  end\nend\n") &&
            has(s_notes, "a part with the number 121 stays as its bytes\n"),
        "a part with no name and a number in another form stay as their bytes, with a note");
    check_that(TRIPS(s_counts) &&
                   has(s_text, "    Skill 1 :\n      state_effects_size 7\n      state_effects 1 0\n"
                               "      attribute_effects_size none\n      attribute_effects 1\n    end\n"),
               "a count that is not that of the writer has a statement, and so has one that is not there");
}

static void edits_checked(void)
{
    check_that((exported("format lcf\n; one event\nMap :\n  events :\n    Event 1 name \"new\"\n  end\nend\n") ==
                REDDO2D_READ) &&
                   back_is(s_new, EMBED_SIZEOF(s_new) - 1u),
               "the export works out the count of the bytes of each part");
    check_that((exported("format lcf\nDatabase :\n  commonevents :\n    CommonEvent 1 :\n      event_commands :\n"
                         "        command 1 0 \"\" 2\n        more 3\n        command 2 0 \"\"\n      end\n    end\n"
                         "  end\nend\n") == REDDO2D_READ) &&
                   (imported(s_back, s_back_size) == REDDO2D_READ) &&
                   has(s_text, "        command 1 0 \"\" 2 3\n        command 2 0 \"\"\n"),
               "a command can have its numbers on more lines");
}

static void refusals_checked(void)
{
    check_that((imported("", 0u) == REDDO2D_NO_HEAD) && (imported("\x03"
                                                                  "abc",
                                                                  4u) == REDDO2D_NO_HEAD),
               "an empty file and another file are refusals");
    check_that((imported(s_map, EMBED_SIZEOF(s_map) - 2u) == REDDO2D_UNREAD) && (s_line != 0u) &&
                   (imported(s_map, EMBED_SIZEOF(s_map)) == REDDO2D_UNREAD),
               "a file that is cut and one with more bytes are refusals");
    check_that((exported("format other\n") == REDDO2D_NO_HEAD) &&
                   (exported("format lcf\nEvent 1\n") == REDDO2D_UNKNOWN) &&
                   (exported("format lcf\nMap :\n  width 2\n") == REDDO2D_BLOCK) &&
                   (exported("format lcf\nMap :\n  wide 2\nend\n") == REDDO2D_UNKNOWN) && (s_line == 3u),
               "another text, a body with no end and a member with no such name are refusals");
    check_that((exported("format lcf\nMap width\n") == REDDO2D_WORD_COUNT) &&
                   (exported("format lcf\nMap width 1.5\n") == REDDO2D_RANGE) &&
                   (exported("format lcf\nMap :\n  lower_layer 40000\nend\n") == REDDO2D_RANGE) &&
                   (exported("format lcf\nMap width x\n") == REDDO2D_NUMBER),
               "a member with no value, and numbers that do not fit, are refusals");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    map_checked();
    others_checked();
    edits_checked();
    refusals_checked();
    return check_ended();
}
