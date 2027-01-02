// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_test.c: the check of the map text. A file of Tiled goes into the text and comes back with each byte. It has
// groups, properties, texts and shapes, and its tiles are in each form. A word that the ruleset does not have stays,
// with a note. A comment stays, also where a person changes the text.
//
// A game reads the text as it reads the file. Last are the refusals of the text, each with its line
#include "../../../../../../includes/reddo/reddo2d/map.h"
#include "../../../../../../includes/reddo/reddo2d/map_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 65536u
static char s_text[CHECK_TEXT];
static char s_back[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;
// the program of the files of the check
static unsigned int s_program;
// the version of the next export, EMBED_NULL for none
static const char *s_version;
// whether the next export keeps the bytes of its text that the file has no place for
static int s_keeps;
static unsigned int s_root;

#define CHECK_HEAD "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
#define CHECK_MAP                                                                                                      \
    "<map version=\"1.10\" orientation=\"orthogonal\" width=\"2\" height=\"2\" tilewidth=\"16\" tileheight=\"16\" "    \
    "infinite=\"0\">\n"
#define CHECK_TILES                                                                                                    \
    " <tileset firstgid=\"1\" name=\"walls\" tilewidth=\"16\" tileheight=\"16\" tilecount=\"9\" columns=\"3\"/>\n"
#define CHECK_LAYER " <layer id=\"1\" name=\"Ground\" width=\"2\" height=\"2\">\n"

// A map with a group, the texts of a property and of an object, an entity, an empty name, and each shape
static const char s_map[] =
    CHECK_HEAD CHECK_MAP CHECK_TILES " <group id=\"3\" name=\"far &amp; near\">\n"
                                     "  <layer id=\"1\" name=\"\" width=\"2\" height=\"2\" opacity=\"0.5\">\n"
                                     "   <properties>\n"
                                     "    <property name=\"ice\" type=\"bool\" value=\"true\"/>\n"
                                     "    <property name=\"tale\">one, two\n\n three</property>\n"
                                     "   </properties>\n"
                                     "   <data encoding=\"csv\">\n1,2,\n0,3221225473\n</data>\n"
                                     "  </layer>\n"
                                     " </group>\n"
                                     " <objectgroup id=\"2\" name=\"Things\">\n"
                                     "  <object id=\"1\" type=\"player\" x=\"1.25\" y=\"-8\">\n"
                                     "   <ellipse/>\n"
                                     "  </object>\n"
                                     "  <object id=\"2\" x=\"0\" y=\"0\">\n"
                                     "   <polygon points=\"0,0 16,0 16,16\"/>\n"
                                     "  </object>\n"
                                     "  <object id=\"3\" x=\"0\" y=\"0\" width=\"32\" height=\"16\">\n"
                                     "   <text wrap=\"1\">a &quot;door&quot;</text>\n"
                                     "  </object>\n"
                                     " </objectgroup>\n"
                                     "</map>\n";

// the four tiles 1, 2, 3 and 4 as base64 with no compression, and as the zlib of level 6
static const char s_plain[] =
    CHECK_HEAD "<!DOCTYPE map SYSTEM \"http://mapeditor.org/dtd/1.0/map.dtd\">\n" CHECK_MAP CHECK_TILES CHECK_LAYER
               "  <data encoding=\"base64\">\n   AQAAAAIAAAADAAAABAAAAA==\n  </data>\n </layer>\n</map>\n";
static const char s_packed[] =
    CHECK_HEAD CHECK_MAP CHECK_TILES CHECK_LAYER "  <data encoding=\"base64\" compression=\"zlib\">\n   "
                                                 "eJxjZGBgYAJiZiBmAWIAAGAACw==\n  </data>\n </layer>\n</map>\n";
// the same four tiles as the zlib of level 1, which the map does not name
static const char s_quick[] =
    CHECK_HEAD CHECK_MAP CHECK_TILES CHECK_LAYER "  <data encoding=\"base64\" compression=\"zlib\">\n   "
                                                 "eAFjZGBgYAJiZiBmAWIAAGAACw==\n  </data>\n </layer>\n</map>\n";
// that layer in the text, with a row of other tiles
static const char s_changed[] = "map version 1.10 orientation orthogonal width 2 height 2 tilewidth 16 tileheight 16 "
                                "infinite 0 :\n"
                                "  tileset firstgid 1 name walls tilewidth 16 tileheight 16 tilecount 9 columns 3\n"
                                "  layer id 1 name Ground width 2 height 2 :\n"
                                "    data encoding base64 compression zlib :\n"
                                "      1 2\n      3 5\n      packed \"eAFjZGBgYAJiZiBmAWIAAGAACw==\"\n"
                                "    end\n  end\nend\n";
// an infinite map, whose chunks have the tiles
static const char s_chunks[] = CHECK_HEAD "<map version=\"1.10\" infinite=\"1\">\n"
                                          " <layer id=\"1\" name=\"Ground\" width=\"2\" height=\"2\">\n"
                                          "  <data encoding=\"csv\">\n"
                                          "   <chunk x=\"-2\" y=\"0\" width=\"2\" height=\"1\">\n5,6\n</chunk>\n"
                                          "   <chunk x=\"0\" y=\"0\" width=\"2\" height=\"1\">\n7,8\n</chunk>\n"
                                          "  </data>\n </layer>\n</map>\n";

// a map with the line ends of Windows, also in a text of two lines
static const char s_returns[] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n"
                                "<map version=\"1.10\" infinite=\"0\">\r\n <properties>\r\n"
                                "  <property name=\"tale\">one\r\ntwo</property>\r\n </properties>\r\n</map>\r\n";

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

// The text `text` copied into `out` of CHECK_TEXT bytes, terminated, and then ended. A longer one gives an empty text
static void text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    const int whole = platform_text_read(text, 0ULL, out, kept);
    out[whole ? kept : 0ULL] = '\0';
    platform_text_ended(text);
}

// the file `file` as a map text into s_text, with its notes into s_notes: the answer
static unsigned int imported(const char *file)
{
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer = EMBED_CALL(reddo2d_map_text.imported, Reddo2dMapTextCfg, .text = file,
                                           .length = length_of(file), .program = s_program, .text_out = &text,
                                           .notes_out = &notes, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&text, s_text);
    return answer;
}

// the map text `from` as a file of Tiled into s_back, with its notes into s_notes: the answer
static unsigned int exported(const char *from)
{
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_text.exported, Reddo2dMapTextCfg, .text = from, .length = length_of(from),
                   .program = s_program, .version = s_version, .keeps = s_keeps, .text_out = &text, .notes_out = &notes,
                   .owner = g_view_owner, .root_out = &s_root, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&text, s_back);
    return answer;
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
}

// whether s_text has the terminated `part`
static int text_has(const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_text, .cap = CHECK_TEXT, .other = part,
                      .other_len = length_of(part)) != 0;
}

// the trip of the file `file` into the text and back, with no note
static void trip_checked(const char *file, const char *what)
{
    const unsigned int in = imported(file);
    const unsigned int back = (in == REDDO2D_READ) ? exported(s_text) : in;
    check_that((back == REDDO2D_READ) && (s_notes[0] == '\0') && same(s_back, file), what);
}

static void trips_checked(void)
{
    trip_checked(s_returns, "a file with the line ends of Windows comes back with them");
    check_that(text_has("    property name tale :\r\n      line one\r\n      line two\r\n"),
               "and its text has them too");
    trip_checked(s_map, "a map comes back with each byte: its group, its texts, its entities and its shapes");
    check_that(text_has("  group id 3 name \"far &amp; near\" :\n    layer id 1 name \"\" width 2") &&
                   text_has("      data encoding csv :\n        1 2\n        0 3221225473\n      end\n"),
               "the text has two blanks for each depth, and a line for each row of tiles");
    check_that(text_has("        property name tale :\n          line \"one, two\"\n          line \"\"\n"
                        "          line \" three\"\n        end\n") &&
                   text_has("      text wrap 1 :\n        line \"a &quot;door&quot;\"\n      end\n"),
               "each line of a text is a statement");
    trip_checked(s_plain, "tiles in base64 come back, and so does a DOCTYPE");
    check_that(text_has("doctype\nmap ") && text_has("      1 2\n      3 4\n"), "base64 gives its tiles as rows");
    trip_checked(s_packed, "tiles in zlib come back as zlib packs them");
    check_that(text_has("      1 2\n      3 4\n"), "zlib gives the same rows");
    trip_checked(s_chunks, "the chunks of an infinite map come back");
    trip_checked(CHECK_HEAD "<template>\n <object name=\"cactus\" width=\"81\"/>\n</template>\n",
                 "a template comes back");
    check_that(s_root == REDDO2D_MAP_TEXT_TEMPLATE, "the export gives the root of the text");
}

// the packed tiles of a program that packs them in another way than reddo
static void packed_checked(void)
{
    trip_checked(s_quick, "tiles that another program packed come back with its bytes");
    check_that(text_has("      1 2\n      3 4\n      packed \"eAFjZGBgYAJiZiBmAWIAAGAACw==\"\n"),
               "the text has those bytes under the rows");
    check_that((imported(s_packed) == REDDO2D_READ) && !text_has("packed"), "the bytes that reddo packs are not there");
    check_that((exported(s_changed) == REDDO2D_READ) && !same(s_back, s_quick), "a changed row exports");
    check_that((imported(s_back) == REDDO2D_READ) && text_has("      1 2\n      3 5\n") && !text_has("packed"),
               "its tiles are those of the rows, and the bytes from before the change go");
}

// the text `text` for the version `version` of Tiled is the file `file`
static void version_checked(const char *version, const char *text, const char *file, const char *what)
{
    s_version = version;
    check_that((exported(text) == REDDO2D_READ) && same(s_back, file), what);
    s_version = EMBED_NULL;
}

// A word that changed its name, and words that one version has
static void version_words_checked(void)
{
    static const char s_crate[] = "map version 1.10 class world infinite 0 :\n  objectgroup id 1 :\n"
                                  "    object id 2 type crate opacity 0.5 :\n      capsule\n    end\n  end\nend\n";
    version_checked("1.9", s_crate,
                    CHECK_HEAD "<map version=\"1.9\" class=\"world\" infinite=\"0\">\n <objectgroup id=\"1\">\n"
                               "  <object id=\"2\" class=\"crate\"/>\n </objectgroup>\n</map>\n",
                    "Tiled 1.9 has the type of an object as its class");
    check_that(same(s_notes, "3: a thing that the version does not hold: opacity\n"
                             "4: a thing that the version does not hold: capsule\n"),
               "a thing that the version does not have stays out, with a note at its line");
    version_checked("1.8",
                    "map version 1.9 class \"\" :\n  objectgroup id 1 :\n    object id 2 class crate type box\n"
                    "  end\nend\n",
                    CHECK_HEAD "<map version=\"1.8\">\n <objectgroup id=\"1\">\n  <object id=\"2\" type=\"crate\"/>\n"
                               " </objectgroup>\n</map>\n",
                    "and the class of 1.9 is the type of the others");
    version_checked("1.2", "tileset name t fog thick :\n  haze deep 1\nend\n",
                    CHECK_HEAD "<tileset version=\"1.2\" name=\"t\" fog=\"thick\">\n <haze deep=\"1\"/>\n</tileset>\n",
                    "a word of no version stays, and a root has the number of its version");
    version_checked("1.2",
                    "map version 1.4 width 2 height 1 :\n  layer id 1 width 2 height 1 :\n"
                    "    data encoding base64 compression zstd :\n      1 2\n    end\n  end\nend\n",
                    CHECK_HEAD
                    "<map version=\"1.2\" width=\"2\" height=\"1\">\n <layer id=\"1\" width=\"2\" height=\"1\">\n"
                    "  <data encoding=\"base64\" compression=\"zlib\">\n   eJxjZGBgYAJiAAAYAAQ=\n  </data>\n"
                    " </layer>\n</map>\n",
                    "a compression that the version does not have is the one that its ruleset names");
}

// A list and a class, which have templates in the rulesets of the versions before them
static void version_templates_checked(void)
{
    static const char s_loot[] =
        "map version 1.11 :\n  properties :\n    property name loot type list :\n"
        "      item type int value 3\n      item type class propertytype Drop :\n"
        "        properties :\n          property name rate type float value 0.5\n        end\n"
        "      end\n    end\n  end\nend\n";
    version_checked("1.8", s_loot,
                    CHECK_HEAD
                    "<map version=\"1.8\">\n <properties>\n  <property name=\"loot.0\" type=\"int\" value=\"3\"/>\n"
                    "  <property name=\"loot.1\" type=\"class\" propertytype=\"Drop\">\n   <properties>\n"
                    "    <property name=\"rate\" type=\"float\" value=\"0.5\"/>\n   </properties>\n  </property>\n"
                    " </properties>\n</map>\n",
                    "a list goes out as properties with numbers, and a class stays in 1.8");
    version_checked("1.7", s_loot,
                    CHECK_HEAD
                    "<map version=\"1.5\">\n <properties>\n  <property name=\"loot.0\" type=\"int\" value=\"3\"/>\n"
                    "  <property name=\"loot.1.rate\" type=\"float\" value=\"0.5\"/>\n </properties>\n</map>\n",
                    "before it a class goes out as properties with both names");
    version_checked("1.7",
                    "map version 1.11 :\n  properties :\n    property name a type class :\n      properties :\n"
                    "        property name b value \"\"\n      end\n    end\n  end\nend\n",
                    CHECK_HEAD "<map version=\"1.5\">\n <properties>\n  <property name=\"a.b\" value=\"\"/>\n"
                               " </properties>\n</map>\n",
                    "and a value with no bytes goes with them");
}

// the colors of a wang set, which have two records before version 1.5
static void version_wang_checked(void)
{
    static const char s_early[] =
        CHECK_HEAD "<tileset version=\"1.4\">\n <wangsets>\n  <wangset name=\"road\">\n   <wangedgecolor name=\"a\"/>\n"
                   "   <wangedgecolor name=\"b\"/>\n   <wangcornercolor name=\"c\"/>\n"
                   "   <wangtile tileid=\"3\" wangid=\"0x1012\"/>\n  </wangset>\n </wangsets>\n</tileset>\n";
    check_that(imported(s_early) == REDDO2D_READ, "an early wang set imports");
    version_checked("1.5", s_text,
                    CHECK_HEAD
                    "<tileset version=\"1.5\">\n <wangsets>\n  <wangset name=\"road\" type=\"mixed\">\n"
                    "   <wangcolor name=\"a\"/>\n   <wangcolor name=\"b\"/>\n   <wangcolor name=\"c\"/>\n"
                    "   <wangtile tileid=\"3\" wangid=\"2,3,0,3,0,0,0,0\"/>\n  </wangset>\n </wangsets>\n</tileset>\n",
                    "its edges and its corners are the colors of one set, and its ids name them");
    version_checked(
        "1.4",
        "tileset :\n  wangsets :\n    wangset name land type corner :\n      wangcolor name a\n"
        "      wangcolor name b\n      wangtile tileid 3 wangid \"0,1,0,2,0,16,0,1\"\n    end\n  end\nend\n",
        CHECK_HEAD "<tileset version=\"1.4\">\n <wangsets>\n  <wangset name=\"land\">\n"
                   "   <wangcornercolor name=\"a\"/>\n   <wangcornercolor name=\"b\"/>\n"
                   "   <wangtile tileid=\"3\" wangid=\"0x10002010\"/>\n  </wangset>\n </wangsets>\n</tileset>\n",
        "and a set of corners goes back to corners alone");
    check_that(
        same(s_notes, "6: version 1.4 has no value `0,1,0,2,0,16,0,1`, and the nearest one goes out in its place\n"),
        "a color past 15 has no place in an early id, and a note tells so");
}

static void version_refusals_checked(void)
{
    static const char *const s_wrong[] = {"1.99", "2", "1.", ".8", "1.8b", ""};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_wrong) / EMBED_SIZEOF(s_wrong[0])); at += 1u)
    {
        s_version = s_wrong[at];
        check_that(exported(s_plain) == REDDO2D_NAME_UNKNOWN, "a word that is no version of Tiled is a refusal");
    }
    s_version = "1.0";
    check_that((exported("map :\n  objectgroup :\n    object id 1 template a.tx\n  end\nend\n") == REDDO2D_UNKNOWN) &&
                   (s_line == 3u) &&
                   same(s_notes, "3: version 1.0 has no `template`, and this file cannot go out without it\n"),
               "an object of a template does not go to a version with no templates");
    check_that((exported("template :\n  object id 1\nend\n") == REDDO2D_UNKNOWN) && (s_line == 1u),
               "and a template file does not go there");
    s_version = EMBED_NULL;
    char words[CHECK_TEXT];
    VerbaLinea line = mmgr_line_over(words, EMBED_SIZEOF(words));
    const int known = EMBED_CALL(reddo2d_map_text.versions, Reddo2dMapTextCfg, .name = "tiled", .version = "1.10",
                                 .words_out = &line);
    (void)mmgr_line_finish(&line);
    check_that(known && same(words, "1.0, 1.1, 1.2, 1.3, 1.4, 1.5, 1.6, 1.7, 1.8, 1.9, 1.10, 1.11, 1.12"),
               "the versions are those of the rulesets, in their order");
}

static void notes_checked(void)
{
    check_that(
        (imported(CHECK_HEAD "<map version=\"1.10\" mood=\"dark\">\n <fog deep=\"1\"/>\n</map>\n") == REDDO2D_READ) &&
            text_has("map version 1.10 mood dark :\n  fog deep 1\nend\n") &&
            same(s_notes, "2: an attribute that the import does not know: mood\n"
                          "3: an element that the import does not know: fog\n"),
        "a word that the ruleset does not have stays, with a note at its line");
    trip_checked(CHECK_HEAD "<map><layer></layer></map>\n", "an empty element with an end tag comes back with it");
}

// a file with other words than those of an export, whose text has the places that are not the same alone
static void files_checked(void)
{
    trip_checked("<map>\n<layer width=\"2\" height=\"2\"><data encoding=\"csv\">1, 2,\n3, 4</data></layer></map>",
                 "tiles with other bytes between them come back");
    check_that(text_has("\nbetween \", \"\n") && text_has(" \"\" \"1, 2,\"\n") == 0,
               "and the text has those bytes once");
    char changed[CHECK_TEXT];
    VerbaLinea line = mmgr_line_over(changed, EMBED_SIZEOF(changed));
    mmgr_line_put(
        &line,
        "map :\n  layer width 3 height 2 :\n    data encoding csv :\n      1 5 9\n      2 3 4\n    end\n  end\nend\n");
    const char *const kept = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = s_text, .cap = length_of(s_text),
                                        .other = "indent ", .other_len = 7u, .other_cap = 7u);
    mmgr_line_put(&line, (kept != EMBED_NULL) ? kept : "");
    check_that(
        (mmgr_line_finish(&line) != 0u) && (kept != EMBED_NULL) && (exported(changed) == REDDO2D_READ) &&
            same(
                s_back,
                "<map>\n<layer width=\"3\" height=\"2\"><data encoding=\"csv\">1, 5, 9,\n2, 3, 4</data></layer></map>"),
        "after a change of the text, the new tiles have the bytes of the file between them");
    trip_checked(
        "<map><layer width=\"3\" height=\"2\"><data encoding=\"csv\">\n1,2 , 3,\n 4,5,6\n</data></layer></map>",
        "a row of tiles with other bytes at each place comes back");
    check_that(text_has(" \"1,2 , 3,\"\n") && !text_has("4,5,6"), "and its text has that row alone");
    trip_checked("<map><properties><property name='a'>x <![CDATA[<b> & \"c\"\ny]]> &lt;</property></properties></map>",
                 "a text with CDATA in it comes back");
    check_that(text_has("line \"x &lt;b&gt; &amp; &quot;c&quot;\"\n") && text_has("line \"y &lt;\"\n"),
               "and its marks are entities in the text");
    trip_checked("<map><properties><property name=\"a\"> <![CDATA[x]]> </property></properties></map>",
                 "the blanks next to CDATA come back");
    check_that(text_has("line \" x \"\n"), "and they are in the text");
    trip_checked("<map><properties><property name=\"a\"><![CDATA[x]]><!-- b --> </property></properties></map>",
                 "the blanks past a comment after CDATA come back");
    check_that(text_has("line \"x \"\n"), "and they are in the text too");
    trip_checked("<map><properties><property name=\"a\"> <!-- b --><![CDATA[]]>x</property></properties></map>",
                 "and so do the blanks before a comment");
    check_that(text_has("line \" x\"\n"), "with all the parts in one line");
    trip_checked("<map><properties><property name=\"a\">one<!-- b -->two</property></properties></map>",
                 "a text with a comment inside a word comes back");
    trip_checked("<map><group name=\"a\r\nb\nc\"/></map>", "a value with a line end comes back");
    check_that(text_has("group name \"a b c\"\n"), "and it has a blank for each line end");
}

// the bodies inside each other of a file of the check, and the attributes of one element of it
#define CHECK_DEEP 80u
#define CHECK_KEYS 300u

// a file with CHECK_DEEP bodies inside each other, and one element with CHECK_KEYS attributes, into `out`
static void file_deep(char *out)
{
    VerbaLinea line = mmgr_line_over(out, CHECK_TEXT);
    mmgr_line_put(&line, CHECK_HEAD "<map version=\"1.4\">\n");
    for (unsigned int at = 1u; at <= CHECK_DEEP; at += 1u)
    {
        mmgr_line_put_right(&line, "<group>\n", at + 8u);
    }
    mmgr_line_put_right(&line, "<group/>\n", CHECK_DEEP + 10u);
    for (unsigned int at = CHECK_DEEP; at != 0u; at -= 1u)
    {
        mmgr_line_put_right(&line, "</group>\n", at + 9u);
    }
    mmgr_line_put(&line, " <group");
    for (unsigned int at = 0u; at < CHECK_KEYS; at += 1u)
    {
        mmgr_line_put(&line, " a");
        mmgr_line_decimal(&line, at, 1u);
        mmgr_line_put(&line, "=\"1\"");
    }
    mmgr_line_put(&line, "/>\n</map>\n");
    (void)mmgr_line_finish(&line);
}

// The depth and the words of a file have no bound of their own
static void sizes_checked(void)
{
    static char s_deep[CHECK_TEXT];
    file_deep(s_deep);
    trip_checked(s_deep, "a file with many bodies inside each other and many attributes comes back");
    version_checked("1.4", s_text, s_deep, "and it goes out as a version too");
}

// the bytes between the words of a file, which the statements after the root have
static void blanks_checked(void)
{
    trip_checked(CHECK_HEAD "<map version=\"1.10\">\n <!-- a \"red\"\\\n map -->\n <group id=\"1\"/>\n</map>\n",
                 "a comment comes back");
    check_that(text_has("end\nblank 5 \"\\n <!-- a \\qred\\q\\\\\\n map -->\\n \"\n"),
               "the text has it in one line, with its place");
    trip_checked(
        "\xef\xbb\xbf<!-- one -->\n<!DOCTYPE map [ <!ENTITY e \"x>y\"> ]>\n<map version='1.10'\n  class = \"a'b\" >"
        "<group/></map>",
        "a file by hand comes back, with its quotes, its blanks and its DOCTYPE");
    trip_checked("<map>\r\n\t<group/>\n</map>\r\n", "a file with both kinds of line ends comes back");
    trip_checked("<map>\n<group/>\n<group/>\n</map>\n", "a file with no blanks at its lines comes back");
    check_that(text_has("indent \"\"\nblank 0 \"\"\n"), "and its text has one statement for them");
    // a layer before the comment moves the places of the words after it
    trip_checked(
        "<map>\n<properties>\n<property name='say \"hi\"'>\"a\" &quot;b\" \\ c\n\"</property>\n</properties>\n</map>\n",
        "a double quote with no entity comes back");
    check_that(text_has("property name \"say &quot;hi&quot;\" :\n") &&
                   text_has("line \"&quot;a&quot; &quot;b&quot; \\ c\"\n") && text_has(" \"'\" \"say \\qhi\\q\"\n"),
               "and the text has its entity, with the word of the file after the root");
    (void)exported("map name \"b &quot;\"\nblank 3 \"'\" \"a \\q\"\n");
    check_that(same(s_back, CHECK_HEAD "<map name='b &quot;'/>\n"),
               "a word of the file that is another one now stays out");
    (void)exported("map name &quot;\nblank 3 \"\\q\" \"\\q\"\n");
    check_that(same(s_back, CHECK_HEAD "<map name=\"&quot;\"/>\n"), "and so does a bare quote inside double quotes");

    const char *const moved = "map :\n  group id 1\n  group id 2\nend\nindent \"\\t\"\nblank 0 \"\"\nblank 4 "
                              "\"\\n<!-- here -->\\n\"\nblank 6 \"'\"\nblank 7 \"\"\nblank 90 \"<!-- last -->\"\n";
    check_that((exported(moved) == REDDO2D_READ) &&
                   same(s_back, "<map>\n\t<group id=\"1\"/>\n<!-- here -->\n<group id=\"2\"/>\n</map><!-- last -->"),
               "after a change, a comment goes between two tags, and a part that does not fit goes");
}

// the XML atlases of Starling, whose ruleset is another one
static void atlases_checked(void)
{
    s_program = REDDO2D_MAP_TEXT_STARLING;
    trip_checked(
        "<?xml version=\"1.0\" encoding=\"UTF-16\"?>\n<TextureAtlas imagePath=\"sea.png\">\n\t<!-- made -->\n"
        "\t<SubTexture name=\"a &amp; b0000\"\tx=\"6\" y=\"2\" width=\"64\" height=\"32\" frameX=\"-0\"/>\n"
        "\t<SubTexture name=\"c\" x=\"0\" y=\"0\" width=\"1\" height=\"1\" rotated=\"true\"/>\n</TextureAtlas>",
        "an XML atlas comes back, with its tabs and its comment");
    check_that((s_root == REDDO2D_MAP_TEXT_ATLAS) &&
                   text_has("atlas image sea.png :\n  sprite name \"a &amp; b0000\" x 6 "),
               "its text is that of an atlas");
    check_that(imported(CHECK_HEAD "<map/>\n") == REDDO2D_UNKNOWN, "a map is no atlas");
    s_program = REDDO2D_MAP_TEXT_TILED;
    check_that(imported(CHECK_HEAD "<TextureAtlas/>\n") == REDDO2D_UNKNOWN, "an atlas is no map");
}

// a map text read by the reader of a game, beside its file
static void game_checked(void)
{
    static Reddo2dMap s_file;
    static Reddo2dMap s_own;
    unsigned int line = 0u;
    const int in = imported(s_packed) == REDDO2D_READ;
    const unsigned int file =
        EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = s_packed, .length = length_of(s_packed), .map = &s_file,
                   .owner = g_view_owner, .line_out = &line);
    const unsigned int own = EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = s_text, .length = length_of(s_text),
                                        .map = &s_own, .owner = g_view_owner, .line_out = &line);
    const int read = in && (file == REDDO2D_READ) && (own == REDDO2D_READ);
    check_that(read && (s_own.gids_count == 4u) && (s_own.gids[0] == 1u) && (s_own.gids[3] == 4u) &&
                   (s_own.width == s_file.width) && (s_own.tilesets_count == s_file.tilesets_count),
               "a game reads a map text as it reads the file");
    if (read)
    {
        EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_own, .owner = g_view_owner);
        EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_file, .owner = g_view_owner);
    }
    check_that((EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = "map width 2 height 2 :\n1 2\n", .length = 27u,
                           .map = &s_own, .owner = g_view_owner, .line_out = &line) != REDDO2D_READ) &&
                   (line != 0u),
               "a map text that does not read is a refusal of the map with its line");
}

// the refusal `answer` of the map text `text` at the line `line`
static void refusal_checked(const char *text, unsigned int answer, unsigned int line, const char *what)
{
    const unsigned int given = exported(text);
    check_that((given == answer) && (s_line == line), what);
}

// the text `text` as a file, and that file as a text again
static void kept_checked(const char *text, const char *what)
{
    s_keeps = 1;
    check_that((exported(text) == REDDO2D_READ) && (imported(s_back) == REDDO2D_READ) && same(s_text, text), what);
    s_keeps = 0;
}

// A map text that a person wrote comes back, with each thing that Tiled has no place for
static void texts_checked(void)
{
    static const char s_layer[] = "map version 1.10 infinite 0 :\n  layer id 1 width 2 height 1 :\n"
                                  "    data encoding csv :\n      1 2\n    end\n  end\nend\n";
    kept_checked(s_layer, "a text of the import comes back");
    check_that(EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_back, .cap = CHECK_TEXT, .other = "reddo.text",
                          .other_cap = CHECK_TEXT) == EMBED_FALSE,
               "and its file has no comment for it");
    kept_checked("map version 1.10\nmap version 1.10\n", "a second root comes back");
    kept_checked("map version 1.10\nend\n", "an end with no body after the root comes back");
    kept_checked("; by hand -- with two hyphens\nmap version 1.10 : ; the map\n\n  layer id 1 ; \"ground\"\n"
                 "end the map\ngroup id 4 :\n  layer id 5\nend\n",
                 "comments, an empty line, the words after an end and the lines after the root come back");
    kept_checked("map version 1.10 :\n\tgroup id 1 :\n\t\tlayer id 2\n\tend of the group\nend",
                 "tabs and a last line with no line end come back");
    kept_checked("; of Windows\r\nmap version 1.10 :\r\n  group id 1\r\nend of it\r\n",
                 "the line ends of Windows come back with the rest");
    kept_checked("map version 1.10 :\n  layer id 1 width 2 height 2 :\n    data encoding csv :\n      1 2 3\n"
                 "      4\n    end of the rows\n  end\nend\n",
                 "rows of another length come back");
    kept_checked(
        "map version 1.10 :\n  ; a note :\n  group id 1 :\n    layer id 2\n  end of it :\n  layer id 3\nend :\n",
        "a comment and an end with the mark of a body come back");
    s_version = "1.4";
    kept_checked("; by hand\nmap version 1.4 :\n  ; a note :\n  group id 1 :\n    layer id 2\n  end of it :\n"
                 "  layer id 3\nend\ngroup id 4\n",
                 "and so does the text of a version");
    s_version = EMBED_NULL;
    (void)exported("map version 1.10 :\n  group id 1 :\n  end far away\nend\ngroup id 2\n");
    check_that(same(s_notes, "3: the words after an `end` are no part of the map: end far away\n"
                             "5: a line after the `end` of the map is no part of it: group id 2\n"),
               "and each has a note with its line");
}

// whether the import of `text` gives `file` through a line, or its export with `exports`
static int gives(const char *text, const char *file, int exports)
{
    const Reddo2dMapTextCfg own = {.text = text,
                                   .length = length_of(text),
                                   .file = file,
                                   .file_length = length_of(file),
                                   .owner = g_program_owner};
    return exports ? reddo2d_map_text.export_gives(&own) : reddo2d_map_text.import_gives(&own);
}

static void gives_checked(void)
{
    check_that((imported(s_map) == REDDO2D_READ) && gives(s_map, s_text, 0) && gives(s_text, s_map, 1),
               "an output through a line has the bytes of one in memory, both ways");
    check_that(!gives(s_map, "map\n", 0) && !gives(s_text, "<?xml", 1) && !gives(s_text, s_packed, 1),
               "and another file is not what it gives");
    check_that(!gives(s_returns, s_text, 0), "the line ends of Windows need the whole file");
}

static void refusals_checked(void)
{
    refusal_checked("", REDDO2D_NO_HEAD, 1u, "a text with no statement has no root");
    refusal_checked("; only a comment\nlayer id 1\n", REDDO2D_NO_HEAD, 2u, "a layer is no root");
    refusal_checked("map version\n", REDDO2D_WORD_COUNT, 1u, "a key has a value");
    refusal_checked("map version 1.10 :\n", REDDO2D_MARKUP, 2u, "a body has its end");
    refusal_checked("map version 1.10 :\nline one two\nend\n", REDDO2D_WORD_COUNT, 2u, "a line has one text");
    refusal_checked("map :\nlayer width 2 height 2 :\ndata encoding base64 compression zlib :\n1 2 3\nend\nend\nend\n",
                    REDDO2D_RANGE, 4u, "packed tiles have the count of their layer");
    refusal_checked("map :\nlayer width 2 height 2 :\ndata encoding tar :\n", REDDO2D_UNKNOWN, 3u,
                    "an encoding is one of Tiled");
    check_that((imported("<map>") != REDDO2D_READ) && (imported(CHECK_HEAD "<svg/>\n") == REDDO2D_UNKNOWN),
               "a file that does not close, and one with another root, do not import");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    trips_checked();
    packed_checked();
    version_words_checked();
    version_templates_checked();
    version_wang_checked();
    version_refusals_checked();
    notes_checked();
    blanks_checked();
    files_checked();
    sizes_checked();
    texts_checked();
    atlases_checked();
    game_checked();
    gives_checked();
    refusals_checked();
    return check_ended();
}
