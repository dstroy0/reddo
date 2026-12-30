// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_merge_test.c: the check of the maps of Tiled back into a project of LDtk. Each check changes one part of the map
// of the level, as Tiled does, and looks for the change in the file of the project. The rest of the file must be that
// of the project with no change.
//
// The project has one level with an entity, a layer of tiles, a layer whose rules draw its tiles, and a grid of values
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/map_convert.h"
#include "../../../../../../includes/reddo/reddo2d/map_merge.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 16384u
static char s_plain[CHECK_TEXT];
static char s_file[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_changes;

#define CHECK_GRID " width 2 height 2 tilewidth 8 "
static const char s_project[] =
    "format ldtk_early\n"
    "map :\n"
    "  defs :\n"
    "    layerdef identifier Values uid 3 gridSize 8 :\n"
    "      gridvalue value 1 color #ff0000\n"
    "      gridvalue value 2 color #00ff00\n"
    "    end\n"
    "    tilesetdef columns 4 rows 2 name walls uid 7 image art/walls.png imagewidth 32 imageheight 16 tilewidth 8 "
    "spacing 0 margin 0\n"
    "  end\n"
    "  level name One width 16 height 16 backgroundcolor #102030 :\n"
    "    layer name Things type Entities" CHECK_GRID ":\n"
    "      object name Door pivot [0,0] width 8 height 8 at [8,0] iid door-1 :\n"
    "        field name note type String value old\n"
    "      end\n"
    "    end\n"
    "    layer name Ground type Tiles" CHECK_GRID "tileset 7 :\n"
    "      tile at [0,0] src [0,0] flip 0 tile 0 d [0]\n"
    "      tile at [8,8] src [16,0] flip 0 tile 2 d [3]\n"
    "    end\n"
    "    layer name Ruled type AutoLayer" CHECK_GRID "tileset 7 autotiles []\n"
    "    layer name Values type IntGrid layerDefUid 3" CHECK_GRID ":\n"
    "      data :\n"
    "        1 0\n"
    "        0 2\n"
    "      end\n"
    "    end\n"
    "  end\n"
    "end\n";

// a part of a map text, and the text that takes its place
typedef struct
{
    const char *from;
    const char *to;
    int found;
    int unread;
} CheckChange;

// the bytes of `text` into `out` of CHECK_TEXT bytes with a 0 after them, and then the end of `text`
static void text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    const int whole = platform_text_read(text, 0ULL, out, kept);
    out[whole ? kept : 0ULL] = '\0';
    platform_text_ended(text);
}

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

static int holds(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
}

// The map of the level with the change of the check, which is `map` of map_merge.h
static int changed_map(void *context, const char *name, char **bytes, embed_word *size)
{
    // Explicit cast reads the context as the change that the check gave
    CheckChange *const change = (CheckChange *)context;
    static char s_map[CHECK_TEXT];
    char level[REDDO2D_CHAIN_BYTES];
    unsigned int count = 0u;
    unsigned int line = 0u;
    PlatformText text;
    PlatformText notes;
    (void)name;
    if (change->unread)
    {
        return -1;
    }
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_convert.level, Reddo2dMapConvertCfg, .values = "", .text = s_project,
                   .length = length_of(s_project), .text_out = &text, .notes_out = &notes, .name_out = level,
                   .count_out = &count, .owner = g_view_owner, .line_out = &line);
    platform_text_ended(&notes);
    text_kept(&text, s_map);
    const unsigned int length = length_of(s_map);
    const unsigned int from = length_of(change->from);
    const char *const at = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = s_map, .cap = length, .other = change->from,
                                      .other_len = from, .other_cap = from);
    change->found = (answer == REDDO2D_READ) && (at != EMBED_NULL);
    char *const cell = (char *)g_platform_guard->temporary_buf_alloc(CHECK_TEXT, g_view_owner);
    if (!change->found || (cell == EMBED_NULL))
    {
        check_that(0, s_map);
        return -1;
    }
    VerbaLinea out = mmgr_line_over(cell, CHECK_TEXT);
    // the part lies inside the map
    (void)mmgr_line_put_n(&out, s_map, (embed_word)(at - s_map));
    mmgr_line_put(&out, change->to);
    mmgr_line_put(&out, at + from);
    *size = mmgr_line_finish(&out);
    *bytes = cell;
    return (*size != 0u) ? 1 : -1;
}

// the project with the map that has `to` in place of `from`, as its file in s_file: the answer
static unsigned int merged(CheckChange *change)
{
    PlatformText file;
    PlatformText notes;
    unsigned int line = 0u;
    s_changes = 0u;
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer = EMBED_CALL(
        reddo2d_map_merge.merged, Reddo2dMapMergeCfg, .map = (change != EMBED_NULL) ? changed_map : EMBED_NULL,
        .context = change, .text = s_project, .length = length_of(s_project), .text_out = &file, .notes_out = &notes,
        .changes_out = &s_changes, .owner = g_view_owner, .line_out = &line);
    text_kept(&notes, s_notes);
    text_kept(&file, s_file);
    return answer;
}

// the change of `from` to `to` in the map gives a file with `part`, by `count` changes and with no note
static void change_checked(const char *from, const char *to, const char *part, unsigned int count, const char *what)
{
    CheckChange change = {.from = from, .to = to};
    const int read = merged(&change) == REDDO2D_READ;
    const int whole = read && change.found && holds(s_file, part) && (s_changes == count) && (s_notes[0] == '\0');
    check_that(whole, whole ? what : ((s_notes[0] != '\0') ? s_notes : s_file));
}

// the change of `from` to `to` in the map changes nothing of the project, and its note has `note`
static void note_checked(const char *from, const char *to, const char *note, const char *what)
{
    CheckChange change = {.from = from, .to = to};
    const int whole =
        (merged(&change) == REDDO2D_READ) && change.found && same(s_file, s_plain) && holds(s_notes, note);
    check_that(whole, whole ? what : ((s_notes[0] != '\0') ? s_notes : s_file));
}

static void same_checked(void)
{
    PlatformText file;
    unsigned int root = 0u;
    unsigned int line = 0u;
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer = EMBED_CALL(
        reddo2d_json_text.exported, Reddo2dJsonTextCfg, .text = s_project, .length = length_of(s_project),
        .program = REDDO2D_JSON_LDTK, .text_out = &file, .owner = g_view_owner, .root_out = &root, .line_out = &line);
    text_kept(&file, s_plain);
    check_that((answer == REDDO2D_READ) && (merged(EMBED_NULL) == REDDO2D_READ) && same(s_file, s_plain),
               "a project with no map is the file of its text");
    CheckChange change = {.from = "map version", .to = "map version"};
    check_that((merged(&change) == REDDO2D_READ) && same(s_file, s_plain) && (s_changes == 0u) && (s_notes[0] == '\0'),
               "a map with no change changes no byte");
}

static void tiles_checked(void)
{
    // the values have the gids 1 and 2 in one order, and the tileset has the rest
    change_checked("      1 0\n      0 3\n    end\n  end\n  objectgroup",
                   "      6 0\n      0 3\n    end\n  end\n  objectgroup", "\"src\": [8,8]", 1u,
                   "another tile has its place in the image");
    change_checked("      1 0\n      0 3\n    end\n  end\n  objectgroup",
                   "      1 2\n      0 3\n    end\n  end\n  objectgroup", "\"px\": [8,0]", 1u, "a new tile goes in");
    check_that(holds(s_file, "\"d\": [1]"), "and it has the number of its cell, by which LDtk places it");
    change_checked("      1 0\n      0 3\n    end\n  end\n  objectgroup",
                   "      2147483649 0\n      0 3\n    end\n  end\n  objectgroup", "\"f\": 1", 1u,
                   "a flip in Tiled is one in LDtk");
}

static void values_checked(void)
{
    change_checked("      9 0\n      0 10\n", "      9 10\n      0 10\n", "\"intGridCsv\": [1,2,0,2]", 1u,
                   "a place in the layer of the values takes a new value");
}

static void entities_checked(void)
{
    change_checked("type \"Door\" x 8 y 0", "type \"Door\" x 0 y 8", "\"px\": [0,8]", 1u,
                   "an entity goes to its new place");
    change_checked("value \"old\"", "value \"a \\ b\"", "\"__value\": \"a \\\\ b\"", 1u,
                   "a backslash of Tiled is one of LDtk");
    change_checked("type string value \"old\"", "type string :\n line one\n line \"and two\"\n end",
                   "\"__value\": \"one\\nand two\"", 1u, "a text of two lines has both of them");
    change_checked("value \"old\"", "value \"a &lt; b\"", "\"__value\": \"a < b\"", 1u, "a field takes its new text");
}

static void notes_checked(void)
{
    note_checked("tilewidth 8 tileheight 8 infinite 0", "tilewidth 8 tileheight 8 infinite 1", "infinite",
                 "an infinite map stays out with a note");
    CheckChange unread = {.unread = 1};
    check_that(merged(&unread) == REDDO2D_UNREAD, "a map that does not read is a refusal, and no level with no change");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    same_checked();
    tiles_checked();
    values_checked();
    entities_checked();
    notes_checked();
    return check_ended();
}
