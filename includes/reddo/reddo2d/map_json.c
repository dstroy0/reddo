// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_json.c: the XML file of a map text as a tree of JSON (map_json.h). Each thing has a table of its
// members in the order of their names, as Tiled has them. Each row tells where its value comes from.
//
// The build runs two times over the file. The first run counts the nodes and makes the strings, and the second one
// fills the nodes with them. The strings lie in one text, which can move while it grows. Thus the first run keeps the
// place of the end of each one
#include "map_json.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_internal.h"
#include "map_text.h"
#include "memoria_operor/memoria_operor.h"

// Where a value comes from. It can be an attribute of the element, one of its image, or a word of this file. Each other
// source is a member with a build of its own
#define FROM_ATTRIBUTE 0u
#define FROM_IMAGE 1u
#define FROM_WORD 2u
#define FROM_PROPERTIES 3u
#define FROM_SETTINGS 4u
#define FROM_LAYERS 5u
#define FROM_TILESETS 6u
#define FROM_CHILD 7u
#define FROM_ITEMS 8u
#define FROM_SHAPE 9u
#define FROM_POINTS 10u
#define FROM_TEXT 11u
#define FROM_DATA 12u
#define FROM_CHUNKS 13u
#define FROM_BOUNDS 14u
#define FROM_NUMBERS 15u
#define FROM_CORNERS 16u

// What a value is: a string, a number, a truth, or a color that TMX has with no `#`
#define AS_STRING 0u
#define AS_NUMBER 1u
#define AS_TRUTH 2u
#define AS_COLOR 3u

typedef struct JsonShape JsonShape;

// A member: its name, its source with the name there, and what it is. `other` is the value where the source has none,
// and with EMBED_NULL the member then stays out. `shape` has the members of a child or of the items of a list
typedef struct
{
    const char *member;
    unsigned int from;
    const char *name;
    unsigned int as;
    const char *other;
    const JsonShape *shape;
} JsonRow;
struct JsonShape
{
    const JsonRow *rows;
    unsigned int count;
};
#define JSON_SHAPE(rows_) {(rows_), (unsigned int)(EMBED_SIZEOF(rows_) / EMBED_SIZEOF((rows_)[0]))}
#define ROW_STRING(member_, name_, other_) {member_, FROM_ATTRIBUTE, name_, AS_STRING, other_, EMBED_NULL}
#define ROW_NUMBER(member_, name_, other_) {member_, FROM_ATTRIBUTE, name_, AS_NUMBER, other_, EMBED_NULL}
#define ROW_TRUTH(member_, name_, other_) {member_, FROM_ATTRIBUTE, name_, AS_TRUTH, other_, EMBED_NULL}
#define ROW_PROPERTIES {"properties", FROM_PROPERTIES, "properties", AS_STRING, EMBED_NULL, EMBED_NULL}

static const JsonRow s_size_rows[] = {ROW_NUMBER("height", "height", EMBED_NULL),
                                      ROW_NUMBER("width", "width", EMBED_NULL)};
static const JsonShape s_size = JSON_SHAPE(s_size_rows);
static const JsonRow s_export_rows[] = {ROW_STRING("format", "format", EMBED_NULL),
                                        ROW_STRING("target", "target", EMBED_NULL)};
static const JsonShape s_export = JSON_SHAPE(s_export_rows);
static const JsonRow s_settings_rows[] = {{"chunksize", FROM_CHILD, "chunksize", AS_STRING, EMBED_NULL, &s_size},
                                          {"export", FROM_CHILD, "export", AS_STRING, EMBED_NULL, &s_export}};
static const JsonShape s_settings = JSON_SHAPE(s_settings_rows);
static const JsonRow s_grid_rows[] = {ROW_NUMBER("height", "height", EMBED_NULL),
                                      ROW_STRING("orientation", "orientation", EMBED_NULL),
                                      ROW_NUMBER("width", "width", EMBED_NULL)};
static const JsonShape s_grid = JSON_SHAPE(s_grid_rows);
static const JsonRow s_offset_rows[] = {ROW_NUMBER("x", "x", "0"), ROW_NUMBER("y", "y", "0")};
static const JsonShape s_offset = JSON_SHAPE(s_offset_rows);
static const JsonRow s_turn_rows[] = {ROW_TRUTH("hflip", "hflip", "false"),
                                      ROW_TRUTH("preferuntransformed", "preferuntransformed", "false"),
                                      ROW_TRUTH("rotate", "rotate", "false"), ROW_TRUTH("vflip", "vflip", "false")};
static const JsonShape s_turn = JSON_SHAPE(s_turn_rows);
static const JsonRow s_frame_rows[] = {ROW_NUMBER("duration", "duration", "0"), ROW_NUMBER("tileid", "tileid", "0")};
static const JsonShape s_frame = JSON_SHAPE(s_frame_rows);
static const JsonRow s_terrain_rows[] = {ROW_STRING("name", "name", ""), ROW_PROPERTIES,
                                         ROW_NUMBER("tile", "tile", "-1")};
static const JsonShape s_terrain = JSON_SHAPE(s_terrain_rows);
static const JsonRow s_color_rows[] = {ROW_STRING("class", "class", EMBED_NULL),
                                       ROW_STRING("color", "color", ""),
                                       ROW_STRING("name", "name", ""),
                                       ROW_NUMBER("probability", "probability", "1"),
                                       ROW_PROPERTIES,
                                       ROW_NUMBER("tile", "tile", "-1")};
static const JsonShape s_color = JSON_SHAPE(s_color_rows);
static const JsonRow s_wangtile_rows[] = {ROW_TRUTH("dflip", "dflip", EMBED_NULL),
                                          ROW_TRUTH("hflip", "hflip", EMBED_NULL),
                                          ROW_NUMBER("tileid", "tileid", "0"),
                                          ROW_TRUTH("vflip", "vflip", EMBED_NULL),
                                          {"wangid", FROM_NUMBERS, "wangid", AS_NUMBER, EMBED_NULL, EMBED_NULL}};
static const JsonShape s_wangtile = JSON_SHAPE(s_wangtile_rows);
static const JsonRow s_wangset_rows[] = {
    ROW_STRING("class", "class", EMBED_NULL),
    {"colors", FROM_ITEMS, "wangcolor", AS_STRING, "", &s_color},
    {"cornercolors", FROM_ITEMS, "wangcornercolor", AS_STRING, EMBED_NULL, &s_color},
    {"edgecolors", FROM_ITEMS, "wangedgecolor", AS_STRING, EMBED_NULL, &s_color},
    ROW_STRING("name", "name", ""),
    ROW_PROPERTIES,
    ROW_NUMBER("tile", "tile", "-1"),
    ROW_STRING("type", "type", EMBED_NULL),
    {"wangtiles", FROM_ITEMS, "wangtile", AS_STRING, "", &s_wangtile}};
static const JsonShape s_wangset = JSON_SHAPE(s_wangset_rows);

static const JsonRow s_text_rows[] = {ROW_TRUTH("bold", "bold", EMBED_NULL),
                                      ROW_STRING("color", "color", EMBED_NULL),
                                      ROW_STRING("fontfamily", "fontfamily", EMBED_NULL),
                                      ROW_STRING("halign", "halign", EMBED_NULL),
                                      ROW_TRUTH("italic", "italic", EMBED_NULL),
                                      ROW_TRUTH("kerning", "kerning", EMBED_NULL),
                                      ROW_NUMBER("pixelsize", "pixelsize", EMBED_NULL),
                                      ROW_TRUTH("strikeout", "strikeout", EMBED_NULL),
                                      {"text", FROM_TEXT, "", AS_STRING, "", EMBED_NULL},
                                      ROW_TRUTH("underline", "underline", EMBED_NULL),
                                      ROW_STRING("valign", "valign", EMBED_NULL),
                                      ROW_TRUTH("wrap", "wrap", EMBED_NULL)};
static const JsonShape s_text = JSON_SHAPE(s_text_rows);

// The members of an object. One of a template has its own values alone, and the first table has the defaults of another
#define OBJECT_ROWS(none_, zero_, shown_)                                                                              \
    {{"capsule", FROM_SHAPE, "capsule", AS_TRUTH, EMBED_NULL, EMBED_NULL},                                             \
     ROW_STRING("class", "class", EMBED_NULL),                                                                         \
     {"ellipse", FROM_SHAPE, "ellipse", AS_TRUTH, EMBED_NULL, EMBED_NULL},                                             \
     ROW_NUMBER("gid", "gid", EMBED_NULL),                                                                             \
     ROW_NUMBER("height", "height", zero_),                                                                            \
     ROW_NUMBER("id", "id", EMBED_NULL),                                                                               \
     ROW_STRING("name", "name", none_),                                                                                \
     ROW_NUMBER("opacity", "opacity", EMBED_NULL),                                                                     \
     {"point", FROM_SHAPE, "point", AS_TRUTH, EMBED_NULL, EMBED_NULL},                                                 \
     {"polygon", FROM_POINTS, "polygon", AS_NUMBER, EMBED_NULL, EMBED_NULL},                                           \
     {"polyline", FROM_POINTS, "polyline", AS_NUMBER, EMBED_NULL, EMBED_NULL},                                         \
     ROW_PROPERTIES,                                                                                                   \
     ROW_NUMBER("rotation", "rotation", zero_),                                                                        \
     ROW_STRING("template", "template", EMBED_NULL),                                                                   \
     {"text", FROM_CHILD, "text", AS_STRING, EMBED_NULL, &s_text},                                                     \
     ROW_STRING("type", "type", none_),                                                                                \
     ROW_TRUTH("visible", "visible", shown_),                                                                          \
     ROW_NUMBER("width", "width", zero_),                                                                              \
     ROW_NUMBER("x", "x", EMBED_NULL),                                                                                 \
     ROW_NUMBER("y", "y", EMBED_NULL)}
static const JsonRow s_object_rows[] = OBJECT_ROWS("", "0", "true");
static const JsonShape s_object = JSON_SHAPE(s_object_rows);
static const JsonRow s_instance_rows[] = OBJECT_ROWS(EMBED_NULL, EMBED_NULL, EMBED_NULL);
static const JsonShape s_instance = JSON_SHAPE(s_instance_rows);

static const JsonRow s_layer_rows[] = {{"chunks", FROM_CHUNKS, "chunk", AS_STRING, EMBED_NULL, EMBED_NULL},
                                       ROW_STRING("class", "class", EMBED_NULL),
                                       {"compression", FROM_DATA, "compression", AS_STRING, EMBED_NULL, EMBED_NULL},
                                       {"data", FROM_DATA, "data", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                       {"encoding", FROM_DATA, "encoding", AS_STRING, EMBED_NULL, EMBED_NULL},
                                       {"height", FROM_BOUNDS, "height", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                       ROW_NUMBER("id", "id", EMBED_NULL),
                                       ROW_TRUTH("locked", "locked", EMBED_NULL),
                                       ROW_STRING("mode", "mode", EMBED_NULL),
                                       ROW_STRING("name", "name", ""),
                                       ROW_NUMBER("offsetx", "offsetx", EMBED_NULL),
                                       ROW_NUMBER("offsety", "offsety", EMBED_NULL),
                                       ROW_NUMBER("opacity", "opacity", "1"),
                                       ROW_NUMBER("parallaxx", "parallaxx", EMBED_NULL),
                                       ROW_NUMBER("parallaxy", "parallaxy", EMBED_NULL),
                                       ROW_PROPERTIES,
                                       {"startx", FROM_BOUNDS, "startx", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                       {"starty", FROM_BOUNDS, "starty", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                       ROW_STRING("tintcolor", "tintcolor", EMBED_NULL),
                                       {"type", FROM_WORD, "", AS_STRING, "tilelayer", EMBED_NULL},
                                       ROW_TRUTH("visible", "visible", "true"),
                                       {"width", FROM_BOUNDS, "width", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                       ROW_NUMBER("x", "x", "0"),
                                       ROW_NUMBER("y", "y", "0")};
static const JsonShape s_layer = JSON_SHAPE(s_layer_rows);
static const JsonRow s_objects_rows[] = {ROW_STRING("class", "class", EMBED_NULL),
                                         ROW_STRING("color", "color", EMBED_NULL),
                                         ROW_STRING("draworder", "draworder", "topdown"),
                                         ROW_NUMBER("height", "height", EMBED_NULL),
                                         ROW_NUMBER("id", "id", EMBED_NULL),
                                         ROW_TRUTH("locked", "locked", EMBED_NULL),
                                         ROW_STRING("mode", "mode", EMBED_NULL),
                                         ROW_STRING("name", "name", ""),
                                         {"objects", FROM_ITEMS, "object", AS_STRING, "", &s_object},
                                         ROW_NUMBER("offsetx", "offsetx", EMBED_NULL),
                                         ROW_NUMBER("offsety", "offsety", EMBED_NULL),
                                         ROW_NUMBER("opacity", "opacity", "1"),
                                         ROW_NUMBER("parallaxx", "parallaxx", EMBED_NULL),
                                         ROW_NUMBER("parallaxy", "parallaxy", EMBED_NULL),
                                         ROW_PROPERTIES,
                                         ROW_STRING("tintcolor", "tintcolor", EMBED_NULL),
                                         {"type", FROM_WORD, "", AS_STRING, "objectgroup", EMBED_NULL},
                                         ROW_TRUTH("visible", "visible", "true"),
                                         ROW_NUMBER("width", "width", EMBED_NULL),
                                         ROW_NUMBER("x", "x", "0"),
                                         ROW_NUMBER("y", "y", "0")};
static const JsonShape s_objects = JSON_SHAPE(s_objects_rows);
static const JsonRow s_picture_rows[] = {ROW_STRING("class", "class", EMBED_NULL),
                                         ROW_NUMBER("height", "height", EMBED_NULL),
                                         ROW_NUMBER("id", "id", EMBED_NULL),
                                         {"image", FROM_IMAGE, "source", AS_STRING, "", EMBED_NULL},
                                         {"imageheight", FROM_IMAGE, "height", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                         {"imagewidth", FROM_IMAGE, "width", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                         ROW_TRUTH("locked", "locked", EMBED_NULL),
                                         ROW_STRING("mode", "mode", EMBED_NULL),
                                         ROW_STRING("name", "name", ""),
                                         ROW_NUMBER("offsetx", "offsetx", EMBED_NULL),
                                         ROW_NUMBER("offsety", "offsety", EMBED_NULL),
                                         ROW_NUMBER("opacity", "opacity", "1"),
                                         ROW_NUMBER("parallaxx", "parallaxx", EMBED_NULL),
                                         ROW_NUMBER("parallaxy", "parallaxy", EMBED_NULL),
                                         ROW_PROPERTIES,
                                         ROW_TRUTH("repeatx", "repeatx", EMBED_NULL),
                                         ROW_TRUTH("repeaty", "repeaty", EMBED_NULL),
                                         ROW_STRING("tintcolor", "tintcolor", EMBED_NULL),
                                         {"transparentcolor", FROM_IMAGE, "trans", AS_COLOR, EMBED_NULL, EMBED_NULL},
                                         {"type", FROM_WORD, "", AS_STRING, "imagelayer", EMBED_NULL},
                                         ROW_TRUTH("visible", "visible", "true"),
                                         ROW_NUMBER("width", "width", EMBED_NULL),
                                         ROW_NUMBER("x", "x", "0"),
                                         ROW_NUMBER("y", "y", "0")};
static const JsonShape s_picture = JSON_SHAPE(s_picture_rows);
static const JsonRow s_group_rows[] = {ROW_STRING("class", "class", EMBED_NULL),
                                       ROW_NUMBER("id", "id", EMBED_NULL),
                                       {"layers", FROM_LAYERS, "", AS_STRING, "", EMBED_NULL},
                                       ROW_TRUTH("locked", "locked", EMBED_NULL),
                                       ROW_STRING("mode", "mode", EMBED_NULL),
                                       ROW_STRING("name", "name", ""),
                                       ROW_NUMBER("offsetx", "offsetx", EMBED_NULL),
                                       ROW_NUMBER("offsety", "offsety", EMBED_NULL),
                                       ROW_NUMBER("opacity", "opacity", "1"),
                                       ROW_NUMBER("parallaxx", "parallaxx", EMBED_NULL),
                                       ROW_NUMBER("parallaxy", "parallaxy", EMBED_NULL),
                                       ROW_PROPERTIES,
                                       ROW_STRING("tintcolor", "tintcolor", EMBED_NULL),
                                       {"type", FROM_WORD, "", AS_STRING, "group", EMBED_NULL},
                                       ROW_TRUTH("visible", "visible", "true"),
                                       ROW_NUMBER("x", "x", "0"),
                                       ROW_NUMBER("y", "y", "0")};
static const JsonShape s_group = JSON_SHAPE(s_group_rows);

static const JsonRow s_tile_rows[] = {{"animation", FROM_ITEMS, "animation/frame", AS_STRING, EMBED_NULL, &s_frame},
                                      ROW_STRING("class", "class", EMBED_NULL),
                                      ROW_NUMBER("height", "height", EMBED_NULL),
                                      ROW_NUMBER("id", "id", "0"),
                                      {"image", FROM_IMAGE, "source", AS_STRING, EMBED_NULL, EMBED_NULL},
                                      {"imageheight", FROM_IMAGE, "height", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                      {"imagewidth", FROM_IMAGE, "width", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                      {"objectgroup", FROM_CHILD, "objectgroup", AS_STRING, EMBED_NULL, &s_objects},
                                      ROW_NUMBER("probability", "probability", EMBED_NULL),
                                      ROW_PROPERTIES,
                                      {"terrain", FROM_CORNERS, "terrain", AS_NUMBER, EMBED_NULL, EMBED_NULL},
                                      ROW_STRING("type", "type", EMBED_NULL),
                                      ROW_NUMBER("width", "width", EMBED_NULL),
                                      ROW_NUMBER("x", "x", EMBED_NULL),
                                      ROW_NUMBER("y", "y", EMBED_NULL)};
static const JsonShape s_tile = JSON_SHAPE(s_tile_rows);
#define TILESET_ROWS(root_)                                                                                            \
    ROW_STRING("backgroundcolor", "backgroundcolor", EMBED_NULL), ROW_STRING("class", "class", EMBED_NULL),            \
        ROW_NUMBER("columns", "columns", EMBED_NULL),                                                                  \
        {"editorsettings", FROM_CHILD, "editorsettings", AS_STRING, EMBED_NULL, &s_settings},                          \
        ROW_STRING("fillmode", "fillmode", EMBED_NULL), ROW_NUMBER("firstgid", "firstgid", EMBED_NULL),                \
        {"grid", FROM_CHILD, "grid", AS_STRING, EMBED_NULL, &s_grid},                                                  \
        {"image", FROM_IMAGE, "source", AS_STRING, EMBED_NULL, EMBED_NULL},                                            \
        {"imageheight", FROM_IMAGE, "height", AS_NUMBER, EMBED_NULL, EMBED_NULL},                                      \
        {"imagewidth", FROM_IMAGE, "width", AS_NUMBER, EMBED_NULL, EMBED_NULL}, ROW_NUMBER("margin", "margin", "0"),   \
        ROW_STRING("name", "name", ""), ROW_STRING("objectalignment", "objectalignment", EMBED_NULL), ROW_PROPERTIES,  \
        ROW_NUMBER("spacing", "spacing", "0"),                                                                         \
        {"terrains", FROM_ITEMS, "terraintypes/terrain", AS_STRING, EMBED_NULL, &s_terrain},                           \
        ROW_NUMBER("tilecount", "tilecount", EMBED_NULL), ROW_STRING("tiledversion", "tiledversion", EMBED_NULL),      \
        ROW_NUMBER("tileheight", "tileheight", EMBED_NULL),                                                            \
        {"tileoffset", FROM_CHILD, "tileoffset", AS_STRING, EMBED_NULL, &s_offset},                                    \
        ROW_STRING("tilerendersize", "tilerendersize", EMBED_NULL),                                                    \
        {"tiles", FROM_ITEMS, "tile", AS_STRING, EMBED_NULL, &s_tile},                                                 \
        ROW_NUMBER("tilewidth", "tilewidth", EMBED_NULL),                                                              \
        {"transformations", FROM_CHILD, "transformations", AS_STRING, EMBED_NULL, &s_turn},                            \
        {"transparentcolor", FROM_IMAGE, "trans", AS_COLOR, EMBED_NULL, EMBED_NULL},                                   \
        {"type", FROM_WORD, "", AS_STRING, root_, EMBED_NULL}, ROW_STRING("version", "version", EMBED_NULL),           \
    {                                                                                                                  \
        "wangsets", FROM_ITEMS, "wangsets/wangset", AS_STRING, EMBED_NULL, &s_wangset                                  \
    }
static const JsonRow s_tileset_rows[] = {TILESET_ROWS(EMBED_NULL)};
static const JsonShape s_tileset = JSON_SHAPE(s_tileset_rows);
static const JsonRow s_tileset_root_rows[] = {TILESET_ROWS("tileset")};
static const JsonShape s_tileset_root = JSON_SHAPE(s_tileset_root_rows);
static const JsonRow s_source_rows[] = {ROW_NUMBER("firstgid", "firstgid", EMBED_NULL),
                                        ROW_STRING("source", "source", EMBED_NULL)};
static const JsonShape s_source = JSON_SHAPE(s_source_rows);
static const JsonRow s_map_rows[] = {
    ROW_STRING("backgroundcolor", "backgroundcolor", EMBED_NULL),
    ROW_STRING("class", "class", EMBED_NULL),
    ROW_NUMBER("compressionlevel", "compressionlevel", "-1"),
    {"editorsettings", FROM_CHILD, "editorsettings", AS_STRING, EMBED_NULL, &s_settings},
    ROW_NUMBER("height", "height", EMBED_NULL),
    ROW_NUMBER("hexsidelength", "hexsidelength", EMBED_NULL),
    ROW_TRUTH("infinite", "infinite", "false"),
    {"layers", FROM_LAYERS, "", AS_STRING, "", EMBED_NULL},
    ROW_NUMBER("nextlayerid", "nextlayerid", EMBED_NULL),
    ROW_NUMBER("nextobjectid", "nextobjectid", EMBED_NULL),
    ROW_STRING("orientation", "orientation", "orthogonal"),
    ROW_NUMBER("parallaxoriginx", "parallaxoriginx", EMBED_NULL),
    ROW_NUMBER("parallaxoriginy", "parallaxoriginy", EMBED_NULL),
    ROW_PROPERTIES,
    ROW_STRING("renderorder", "renderorder", "right-down"),
    ROW_NUMBER("skewx", "skewx", EMBED_NULL),
    ROW_NUMBER("skewy", "skewy", EMBED_NULL),
    ROW_STRING("staggeraxis", "staggeraxis", EMBED_NULL),
    ROW_STRING("staggerindex", "staggerindex", EMBED_NULL),
    ROW_STRING("tiledversion", "tiledversion", EMBED_NULL),
    ROW_NUMBER("tileheight", "tileheight", EMBED_NULL),
    {"tilesets", FROM_TILESETS, "tileset", AS_STRING, "", EMBED_NULL},
    ROW_NUMBER("tilewidth", "tilewidth", EMBED_NULL),
    {"type", FROM_WORD, "", AS_STRING, "map", EMBED_NULL},
    ROW_STRING("version", "version", EMBED_NULL),
    ROW_NUMBER("width", "width", EMBED_NULL)};
static const JsonShape s_map = JSON_SHAPE(s_map_rows);
static const JsonRow s_template_rows[] = {{"object", FROM_CHILD, "object", AS_STRING, EMBED_NULL, &s_object},
                                          {"tileset", FROM_CHILD, "tileset", AS_STRING, EMBED_NULL, &s_source},
                                          {"type", FROM_WORD, "", AS_STRING, "template", EMBED_NULL}};
static const JsonShape s_template = JSON_SHAPE(s_template_rows);

// A build: the file, the tree, the text of the strings, and the place of the end of each. `bytes` and `ends` have those
// two in the second run, and `at` is the place of the next string. `infinite` is 1 for a map with chunks
typedef struct
{
    const Reddo2dXml *xml;
    JsonTree *tree;
    PlatformText words;
    PlatformText spans;
    const char *bytes;
    const unsigned int *ends;
    unsigned int at;
    int infinite;
    const CellOwner *owner;
    unsigned int answer;
} MapJson;

static StatementWord json_none(void)
{
    return (StatementWord){"", 0u};
}

static StatementWord json_constant(const char *text)
{
    // a word of this file is short
    return (StatementWord){
        text, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_RULE_BYTES)};
}

// The string that ends here: its bytes in the second run, and none in the first one. The first run keeps the place of
// its end
static StatementWord json_made(MapJson *json)
{
    json->at += 1u;
    if (json->bytes != EMBED_NULL)
    {
        const unsigned int from = (json->at > 1u) ? json->ends[json->at - 2u] : 0u;
        return (StatementWord){json->bytes + from, json->ends[json->at - 1u] - from};
    }
    // the strings are below REDDO2D_FILE_BYTES, the bound of their text
    const unsigned int end = (unsigned int)statement_put_bytes(&json->words.line);
    // Explicit cast reads the place as its bytes, which the second run copies back
    (void)mmgr_line_put_n(&json->spans.line, (const char *)&end, EMBED_SIZEOF(end));
    return json_none();
}

// the code point `code` as the escape of JSON, two of them past 16 bits
static void json_escape_put(VerbaLinea *out, unsigned int code)
{
    const unsigned int high = code - 0x10000u;
    if (code >= 0x10000u)
    {
        mmgr_line_put(out, "\\u");
        mmgr_line_hex(out, 0xd800u + (high >> 10u), 4u);
    }
    mmgr_line_put(out, "\\u");
    mmgr_line_hex(out, (code >= 0x10000u) ? (0xdc00u + (high & 0x3ffu)) : code, 4u);
}

// The `length` bytes at `text` as a string of a text of JSON onto `out`. A quote and a sign `&` are entities there.
// Each character that is not ASCII is its escape, as Tiled has it
static void json_string_made(VerbaLinea *out, const char *text, unsigned int length)
{
    static const char s_plain[] =
        " !#$%'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[]^_`abcdefghijklmnopqrstuvwxyz"
        "{|}~";
    static const struct
    {
        char byte;
        const char *word;
    } s_words[] = {{'"', "&quot;"}, {'&', "&amp;"}, {'\\', "\\\\"}, {'\n', "\\n"},
                   {'\r', "\\r"},   {'\t', "\\t"},  {'\b', "\\b"},  {'\f', "\\f"}};
    unsigned int at = 0u;
    while (at < length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = text + at,
                                                            .cap = length - at, .other = s_plain);
        (void)mmgr_line_put_n(out, text + at, plain);
        at += plain;
        if (at == length)
        {
            break;
        }
        const unsigned char byte = (unsigned char)text[at];
        const char *word = EMBED_NULL;
        for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_words) / EMBED_SIZEOF(s_words[0])); each += 1u)
        {
            word = (text[at] == s_words[each].byte) ? s_words[each].word : word;
        }
        // the first byte of a character tells the count of its bytes, and each other one has 6 bits
        const unsigned int more = (byte >= 0xf0u) ? 3u : ((byte >= 0xe0u) ? 2u : ((byte >= 0xc0u) ? 1u : 0u));
        unsigned int code =
            (more == 3u) ? (byte & 7u) : ((more == 2u) ? (byte & 15u) : ((more == 1u) ? (byte & 31u) : byte));
        for (unsigned int each = 1u; (each <= more) && ((at + each) < length); each += 1u)
        {
            code = (code << 6u) | ((unsigned int)(unsigned char)text[at + each] & 0x3fu);
        }
        if (word != EMBED_NULL)
        {
            mmgr_line_put(out, word);
        }
        else
        {
            json_escape_put(out, code);
        }
        at += 1u + more;
    }
}

// The piece `piece` of the file as a string, after the word `before`
static StatementWord json_piece(MapJson *json, Reddo2dXmlPiece piece, const char *before, unsigned int cdata)
{
    if (json->bytes == EMBED_NULL)
    {
        char *const cell = (char *)g_platform_guard->temporary_buf_alloc((embed_word)piece.length + 1u, json->owner);
        const unsigned int length =
            (cell != EMBED_NULL) ? EMBED_CALL(reddo2d_xml.unescaped, Reddo2dXmlCfg, .xml_read = json->xml,
                                              .piece = piece, .cdata = cdata, .out = cell, .room = piece.length + 1u)
                                 : REDDO2D_NONE;
        if (length == REDDO2D_NONE)
        {
            json->answer = (cell == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_MARKUP;
        }
        mmgr_line_put(&json->words.line, before);
        json_string_made(&json->words.line, (length != REDDO2D_NONE) ? cell : "",
                         (length != REDDO2D_NONE) ? length : 0u);
        if (cell != EMBED_NULL)
        {
            g_platform_guard->buf_release(cell, json->owner);
        }
    }
    return json_made(json);
}

// the attribute `name` of the element at `node` into `piece`: 1, or 0 for none
static int json_attribute(const MapJson *json, unsigned int node, const char *name, Reddo2dXmlPiece *piece)
{
    const unsigned int at = (node != REDDO2D_NONE) ? EMBED_CALL(reddo2d_xml.attribute, Reddo2dXmlCfg,
                                                                .xml_read = json->xml, .node = node, .name = name)
                                                   : REDDO2D_NONE;
    if (at != REDDO2D_NONE)
    {
        *piece = json->xml->attributes[at].value;
    }
    return at != REDDO2D_NONE;
}

static StatementWord json_raw(const MapJson *json, Reddo2dXmlPiece piece)
{
    return (StatementWord){json->xml->text + piece.at, piece.length};
}

// The next element `name` inside the element `holder` after the node `after`, which is `holder` for the first one.
// REDDO2D_NONE is none
static unsigned int json_element(const MapJson *json, unsigned int holder, unsigned int after, const char *name)
{
    const Reddo2dXmlNode *const nodes = json->xml->nodes;
    unsigned int at = (after == holder) ? (holder + 1u) : nodes[after].end;
    while (at < nodes[holder].end)
    {
        if ((nodes[at].kind != REDDO2D_XML_TEXT) &&
            EMBED_CALL(reddo2d_xml.is, Reddo2dXmlCfg, .xml_read = json->xml, .piece = nodes[at].name, .name = name))
        {
            return at;
        }
        at = nodes[at].end;
    }
    return REDDO2D_NONE;
}

// the text of the element at `node`, REDDO2D_NONE for one with no text
static unsigned int json_text_node(const MapJson *json, unsigned int node)
{
    const Reddo2dXmlNode *const nodes = json->xml->nodes;
    unsigned int at = node + 1u;
    while ((at < nodes[node].end) && (nodes[at].kind != REDDO2D_XML_TEXT))
    {
        at = nodes[at].end;
    }
    return (at < nodes[node].end) ? at : REDDO2D_NONE;
}

// The value `piece` as a member with the name `key`: what it is comes from `as`
static void json_value_put(MapJson *json, StatementWord key, Reddo2dXmlPiece piece, unsigned int as)
{
    const StatementWord raw = json_raw(json, piece);
    if (as == AS_NUMBER)
    {
        (void)json_node_put(json->tree, JSON_VALUE, key, (raw.length != 0u) ? raw : json_constant("0"));
    }
    else if (as == AS_TRUTH)
    {
        const int truth = statement_word_is(raw, "1") || statement_word_is(raw, "true");
        (void)json_node_put(json->tree, JSON_VALUE, key, json_constant(truth ? "true" : "false"));
    }
    else
    {
        const int bare = (as == AS_COLOR) && ((raw.length == 0u) || (raw.text[0] != '#'));
        (void)json_node_put(json->tree, JSON_STRING, key, json_piece(json, piece, bare ? "#" : "", 0u));
    }
}

static void json_property_put(MapJson *json, unsigned int node, StatementWord key);

// the members of the class at `node` as one object with the name `key`
static void json_class_put(MapJson *json, unsigned int node, StatementWord key)
{
    const unsigned int list = json_element(json, node, node, "properties");
    const unsigned int own = json_node_put(json->tree, JSON_OBJECT, key, json_none());
    unsigned int count = 0u;
    for (unsigned int at = (list != REDDO2D_NONE) ? json_element(json, list, list, "property") : REDDO2D_NONE;
         at != REDDO2D_NONE; at = json_element(json, list, at, "property"))
    {
        Reddo2dXmlPiece name = {0u, 0u, 0u};
        (void)json_attribute(json, at, "name", &name);
        json_property_put(json, at, json_piece(json, name, "", 0u));
        count += 1u;
    }
    json_node_ended(json->tree, own, count);
}

// the type of the property at `node`
static StatementWord json_property_type(const MapJson *json, unsigned int node)
{
    Reddo2dXmlPiece type;
    return json_attribute(json, node, "type", &type) ? json_raw(json, type) : json_constant("string");
}

static void json_typed_put(MapJson *json, unsigned int node, int named);

// The value of the property at `node` with the name `key`
static void json_property_put(MapJson *json, unsigned int node, StatementWord key)
{
    const StatementWord type = json_property_type(json, node);
    if (statement_word_is(type, "class"))
    {
        json_class_put(json, node, key);
        return;
    }
    if (statement_word_is(type, "list"))
    {
        const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
        unsigned int count = 0u;
        for (unsigned int item = json_element(json, node, node, "item"); item != REDDO2D_NONE;
             item = json_element(json, node, item, "item"))
        {
            json_typed_put(json, item, 0);
            count += 1u;
        }
        json_node_ended(json->tree, own, count);
        return;
    }
    const int number =
        statement_word_is(type, "int") || statement_word_is(type, "float") || statement_word_is(type, "object");
    const unsigned int as = number ? AS_NUMBER : (statement_word_is(type, "bool") ? AS_TRUTH : AS_STRING);
    const unsigned int text = json_text_node(json, node);
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    unsigned int cdata = 0u;
    if (!json_attribute(json, node, "value", &piece) && (text != REDDO2D_NONE))
    {
        piece = json->xml->nodes[text].text;
        cdata = json->xml->nodes[text].cdata;
    }
    if (as == AS_STRING)
    {
        (void)json_node_put(json->tree, JSON_STRING, key, json_piece(json, piece, "", cdata));
    }
    else
    {
        json_value_put(json, key, piece, as);
    }
}

// The property or the item at `node` as an object with its type and its value. `named` is 1 for one with a name
static void json_typed_put(MapJson *json, unsigned int node, int named)
{
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const unsigned int own = json_node_put(json->tree, JSON_OBJECT, json_none(), json_none());
    unsigned int count = 2u;
    if (named)
    {
        (void)json_attribute(json, node, "name", &piece);
        (void)json_node_put(json->tree, JSON_STRING, json_constant("name"), json_piece(json, piece, "", 0u));
        count += 1u;
    }
    if (json_attribute(json, node, "propertytype", &piece))
    {
        (void)json_node_put(json->tree, JSON_STRING, json_constant("propertytype"), json_piece(json, piece, "", 0u));
        count += 1u;
    }
    (void)json_node_put(json->tree, JSON_STRING, json_constant("type"), json_property_type(json, node));
    json_property_put(json, node, json_constant("value"));
    json_node_ended(json->tree, own, count);
}

static void json_shape_put(MapJson *json, unsigned int node, StatementWord key, const JsonShape *shape);

// The items `name` of the element at `node` as the list `key`, and `a/b` names those inside the element `a`. The answer
// is 1, or 0 for no list. With `each` a list with no item goes in too
static unsigned int json_items_put(MapJson *json, unsigned int node, StatementWord key, const char *name,
                                   const JsonShape *shape, int each)
{
    char word[REDDO2D_RULE_BYTES];
    const char *const slash =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = name,
                   .cap = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_RULE_BYTES), .byte = '/');
    unsigned int holder = node;
    const char *item = name;
    if (slash != EMBED_NULL)
    {
        VerbaLinea line = mmgr_line_over(word, EMBED_SIZEOF(word));
        // the mark lies inside the name
        (void)mmgr_line_put_n(&line, name, (embed_word)(slash - name));
        (void)mmgr_line_finish(&line);
        holder = json_element(json, node, node, word);
        item = slash + 1;
    }
    unsigned int at = (holder != REDDO2D_NONE) ? json_element(json, holder, holder, item) : REDDO2D_NONE;
    if ((at == REDDO2D_NONE) && !each)
    {
        return 0u;
    }
    const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
    unsigned int count = 0u;
    while (at != REDDO2D_NONE)
    {
        Reddo2dXmlPiece piece;
        const int instance = (shape == &s_object) && json_attribute(json, at, "template", &piece);
        json_shape_put(json, at, json_none(), instance ? &s_instance : shape);
        at = json_element(json, holder, at, item);
        count += 1u;
    }
    json_node_ended(json->tree, own, count);
    return 1u;
}

// the layers inside the element at `node` as the list `key`
static void json_layers_put(MapJson *json, unsigned int node, StatementWord key)
{
    static const struct
    {
        const char *name;
        const JsonShape *shape;
    } s_kinds[] = {{"layer", &s_layer}, {"objectgroup", &s_objects}, {"imagelayer", &s_picture}, {"group", &s_group}};
    const Reddo2dXmlNode *const nodes = json->xml->nodes;
    const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
    unsigned int count = 0u;
    for (unsigned int at = node + 1u; at < nodes[node].end; at = nodes[at].end)
    {
        for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_kinds) / EMBED_SIZEOF(s_kinds[0])); each += 1u)
        {
            if ((nodes[at].kind != REDDO2D_XML_TEXT) && EMBED_CALL(reddo2d_xml.is, Reddo2dXmlCfg, .xml_read = json->xml,
                                                                   .piece = nodes[at].name, .name = s_kinds[each].name))
            {
                json_shape_put(json, at, json_none(), s_kinds[each].shape);
                count += 1u;
            }
        }
    }
    json_node_ended(json->tree, own, count);
}

// the points of the element `name` of the object at `node` as the list `key`: 1, or 0 for an object with no such
// element
static unsigned int json_points_put(MapJson *json, unsigned int node, StatementWord key, const char *name)
{
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const unsigned int shape = json_element(json, node, node, name);
    if ((shape == REDDO2D_NONE) || !json_attribute(json, shape, "points", &piece))
    {
        return 0u;
    }
    const StatementWord text = json_raw(json, piece);
    const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
    unsigned int count = 0u;
    unsigned int at = 0u;
    for (StatementWord x = json_number_next(text, &at); x.length != 0u; x = json_number_next(text, &at))
    {
        const StatementWord y = json_number_next(text, &at);
        const unsigned int point = json_node_put(json->tree, JSON_OBJECT, json_none(), json_none());
        (void)json_node_put(json->tree, JSON_VALUE, json_constant("x"), x);
        (void)json_node_put(json->tree, JSON_VALUE, json_constant("y"), (y.length != 0u) ? y : json_constant("0"));
        json_node_ended(json->tree, point, 2u);
        count += 1u;
    }
    json_node_ended(json->tree, own, count);
    return 1u;
}

// The tiles of the element at `node`, `data` or a chunk, as the member `data`. `coded` is the element with the encoding
static void json_tiles_put(MapJson *json, unsigned int node, unsigned int coded)
{
    Reddo2dXmlPiece piece;
    const unsigned int text = json_text_node(json, node);
    const int coding = json_attribute(json, coded, "encoding", &piece);
    const int packed = coding && statement_word_is(json_raw(json, piece), "base64");
    if (coding)
    {
        StatementWord data = (text != REDDO2D_NONE) ? json_raw(json, json->xml->nodes[text].text) : json_none();
        if (packed)
        {
            // each span lies inside the text
            const unsigned int front = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = data.text,
                                                                .cap = data.length, .other = " \t\r\n");
            data = (StatementWord){data.text + front, data.length - front};
            data.length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = data.text,
                                                   .cap = data.length, .other = " \t\r\n");
        }
        (void)json_node_put(json->tree, packed ? JSON_STRING : JSON_NUMBERS, json_constant("data"), data);
        return;
    }
    // the oldest form has an element for each tile
    for (unsigned int tile = json_element(json, node, node, "tile");
         (json->bytes == EMBED_NULL) && (tile != REDDO2D_NONE); tile = json_element(json, node, tile, "tile"))
    {
        const StatementWord gid =
            json_attribute(json, tile, "gid", &piece) ? json_raw(json, piece) : json_constant("0");
        (void)mmgr_line_put_n(&json->words.line, gid.text, gid.length);
        mmgr_line_ch(&json->words.line, ' ');
    }
    (void)json_node_put(json->tree, JSON_NUMBERS, json_constant("data"), json_made(json));
}

// The member `row` of the tile layer at `node` that its data gives: the count of it
static unsigned int json_data_put(MapJson *json, unsigned int node, const JsonRow *row)
{
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const unsigned int data = json_element(json, node, node, "data");
    if (data == REDDO2D_NONE)
    {
        return 0u;
    }
    const int packed =
        json_attribute(json, data, "encoding", &piece) && statement_word_is(json_raw(json, piece), "base64");
    if (statement_word_is(json_constant(row->name), "data"))
    {
        if (!json->infinite)
        {
            json_tiles_put(json, data, data);
        }
        return json->infinite ? 0u : 1u;
    }
    if (!packed)
    {
        return 0u;
    }
    // Tiled has an empty compression for packed tiles with none
    const int has = json_attribute(json, data, row->name, &piece);
    (void)json_node_put(json->tree, JSON_STRING, json_constant(row->member),
                        has ? json_piece(json, piece, "", 0u) : json_none());
    return 1u;
}

// the chunks of the tile layer at `node`: 1, or 0 for a map with none
static unsigned int json_chunks_put(MapJson *json, unsigned int node, StatementWord key)
{
    static const char *const s_numbers[] = {"height", "width", "x", "y"};
    const unsigned int data = json_element(json, node, node, "data");
    if (!json->infinite)
    {
        return 0u;
    }
    const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
    unsigned int count = 0u;
    for (unsigned int chunk = (data != REDDO2D_NONE) ? json_element(json, data, data, "chunk") : REDDO2D_NONE;
         chunk != REDDO2D_NONE; chunk = json_element(json, data, chunk, "chunk"))
    {
        const unsigned int one = json_node_put(json->tree, JSON_OBJECT, json_none(), json_none());
        json_tiles_put(json, chunk, data);
        for (unsigned int each = 0u; each < 4u; each += 1u)
        {
            Reddo2dXmlPiece piece = {0u, 0u, 0u};
            (void)json_attribute(json, chunk, s_numbers[each], &piece);
            json_value_put(json, json_constant(s_numbers[each]), piece, AS_NUMBER);
        }
        json_node_ended(json->tree, one, 5u);
        count += 1u;
    }
    json_node_ended(json->tree, own, count);
    return 1u;
}

// The number `row` of the size and the start of the tile layer at `node`. An infinite map has them from its chunks. The
// answer is the count of the members
static unsigned int json_bounds_put(MapJson *json, unsigned int node, const JsonRow *row)
{
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const StatementWord name = json_constant(row->name);
    if (!json->infinite)
    {
        const int has = json_attribute(json, node, row->name, &piece);
        if (has)
        {
            json_value_put(json, json_constant(row->member), piece, AS_NUMBER);
        }
        return has ? 1u : 0u;
    }
    static const char *const s_axes[2][2] = {{"x", "width"}, {"y", "height"}};
    const unsigned int down = (statement_word_is(name, "height") || statement_word_is(name, "starty")) ? 1u : 0u;
    const unsigned int data = json_element(json, node, node, "data");
    double low = 0.0;
    double high = 0.0;
    int some = 0;
    for (unsigned int chunk = (data != REDDO2D_NONE) ? json_element(json, data, data, "chunk") : REDDO2D_NONE;
         chunk != REDDO2D_NONE; chunk = json_element(json, data, chunk, "chunk"))
    {
        double numbers[2] = {0.0, 0.0};
        for (unsigned int each = 0u; each < 2u; each += 1u)
        {
            if (json_attribute(json, chunk, s_axes[down][each], &piece))
            {
                (void)statement_number(json_raw(json, piece), &numbers[each]);
            }
        }
        low = (!some || (numbers[0] < low)) ? numbers[0] : low;
        high = (!some || ((numbers[0] + numbers[1]) > high)) ? (numbers[0] + numbers[1]) : high;
        some = 1;
    }
    if (json->bytes == EMBED_NULL)
    {
        const int start = statement_word_is(name, "startx") || statement_word_is(name, "starty");
        mmgr_line_general(&json->words.line, start ? low : (high - low), 15u, 0u, EMBED_FALSE);
    }
    (void)json_node_put(json->tree, JSON_VALUE, json_constant(row->member), json_made(json));
    return 1u;
}

// the corners `piece` of a tile, a number or nothing for each, as a list whose empty places are -1
static StatementWord json_corners(MapJson *json, Reddo2dXmlPiece piece)
{
    const StatementWord text = json_raw(json, piece);
    unsigned int at = 0u;
    int more = json->bytes == EMBED_NULL;
    while (more)
    {
        // the span lies inside the text
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                             .cap = text.length - at, .other = ",");
        (void)mmgr_line_put_n(&json->words.line, text.text + at, length);
        mmgr_line_put(&json->words.line, (length != 0u) ? " " : "-1 ");
        at += length + 1u;
        more = at <= text.length;
    }
    return json_made(json);
}

// The member `row` of the element at `node`: the count of it, 0 for one that stays out
static unsigned int json_row_put(MapJson *json, unsigned int node, const JsonRow *row)
{
    const StatementWord key = json_constant(row->member);
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const unsigned int child = ((row->from == FROM_CHILD) || (row->from == FROM_SHAPE) || (row->from == FROM_IMAGE) ||
                                (row->from == FROM_PROPERTIES))
                                   ? json_element(json, node, node, (row->from == FROM_IMAGE) ? "image" : row->name)
                                   : REDDO2D_NONE;
    const unsigned int text = (row->from == FROM_TEXT) ? json_text_node(json, node) : REDDO2D_NONE;
    switch (row->from)
    {
    case FROM_PROPERTIES:
        if ((child == REDDO2D_NONE) || (json_element(json, child, child, "property") == REDDO2D_NONE))
        {
            return 0u;
        }
        {
            const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
            unsigned int count = 0u;
            for (unsigned int at = json_element(json, child, child, "property"); at != REDDO2D_NONE;
                 at = json_element(json, child, at, "property"))
            {
                json_typed_put(json, at, 1);
                count += 1u;
            }
            json_node_ended(json->tree, own, count);
        }
        return 1u;
    case FROM_LAYERS:
        json_layers_put(json, node, key);
        return 1u;
    case FROM_TILESETS:
        return json_items_put(json, node, key, row->name, &s_tileset, 1);
    case FROM_ITEMS:
        return json_items_put(json, node, key, row->name, row->shape, row->other != EMBED_NULL);
    case FROM_CHILD:
        if (child != REDDO2D_NONE)
        {
            json_shape_put(json, child, key, row->shape);
        }
        return (child != REDDO2D_NONE) ? 1u : 0u;
    case FROM_SHAPE:
        if (child != REDDO2D_NONE)
        {
            (void)json_node_put(json->tree, JSON_VALUE, key, json_constant("true"));
        }
        return (child != REDDO2D_NONE) ? 1u : 0u;
    case FROM_POINTS:
        return json_points_put(json, node, key, row->name);
    case FROM_TEXT:
        (void)json_node_put(json->tree, JSON_STRING, key,
                            (text != REDDO2D_NONE)
                                ? json_piece(json, json->xml->nodes[text].text, "", json->xml->nodes[text].cdata)
                                : json_none());
        return 1u;
    case FROM_DATA:
        return json_data_put(json, node, row);
    case FROM_CHUNKS:
        return json_chunks_put(json, node, key);
    case FROM_BOUNDS:
        return json_bounds_put(json, node, row);
    case FROM_NUMBERS:
    case FROM_CORNERS:
        if (!json_attribute(json, node, row->name, &piece))
        {
            return 0u;
        }
        (void)json_node_put(json->tree, JSON_NUMBERS, key,
                            (row->from == FROM_NUMBERS) ? json_raw(json, piece) : json_corners(json, piece));
        return 1u;
    default:
        break;
    }
    if ((row->from != FROM_WORD) && json_attribute(json, (row->from == FROM_IMAGE) ? child : node, row->name, &piece))
    {
        json_value_put(json, key, piece, row->as);
        return 1u;
    }
    if (row->other == EMBED_NULL)
    {
        return 0u;
    }
    (void)json_node_put(json->tree, (row->as == AS_STRING) ? JSON_STRING : JSON_VALUE, key, json_constant(row->other));
    return 1u;
}

// the element at `node` as an object with the name `key` and the members of `shape`
static void json_shape_put(MapJson *json, unsigned int node, StatementWord key, const JsonShape *shape)
{
    Reddo2dXmlPiece piece;
    // a tileset with a file of its own has the name of that file alone
    const int apart = (shape == &s_tileset) && json_attribute(json, node, "source", &piece);
    const JsonShape *const own = apart ? &s_source : shape;
    // an object of Tiled 1.9 has `class` in the place of `type`
    const int classed = ((shape == &s_object) || (shape == &s_instance)) && json_attribute(json, node, "class", &piece);
    const unsigned int at = json_node_put(json->tree, JSON_OBJECT, key, json_none());
    unsigned int count = 0u;
    for (unsigned int row = 0u; row < own->count; row += 1u)
    {
        const int typed = classed && statement_word_is(json_constant(own->rows[row].member), "type");
        count += typed ? 0u : json_row_put(json, node, &own->rows[row]);
    }
    json_node_ended(json->tree, at, count);
}

// the root of the file as the tree of `json`
static void json_root_put(MapJson *json, unsigned int root)
{
    static const struct
    {
        const char *name;
        const JsonShape *shape;
    } s_roots[] = {{"map", &s_map}, {"tileset", &s_tileset_root}, {"template", &s_template}};
    json->at = 0u;
    json->tree->count = 0u;
    for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_roots) / EMBED_SIZEOF(s_roots[0])); each += 1u)
    {
        if (EMBED_CALL(reddo2d_xml.is, Reddo2dXmlCfg, .xml_read = json->xml, .piece = json->xml->nodes[root].name,
                       .name = s_roots[each].name))
        {
            json_shape_put(json, root, json_none(), s_roots[each].shape);
        }
    }
}

// The file of `xml`, whose root is the node `root`, as JSON onto `out`. The answer is REDDO2D_READ, or a refusal
static unsigned int json_built(const Reddo2dXml *xml, unsigned int root, PlatformText *out, const CellOwner *owner)
{
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    JsonTree tree;
    Reddo2dXmlPiece piece;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &tree, .val = 0, .bytes = EMBED_SIZEOF(tree));
    MapJson json = {.xml = xml, .tree = &tree, .owner = owner, .answer = REDDO2D_READ};
    tree.entities = 1;
    json.infinite = json_attribute(&json, root, "infinite", &piece) && statement_word_is(json_raw(&json, piece), "1");
    platform_text_begun(&json.words, REDDO2D_FILE_BYTES, platform_owner_place(owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&json.spans, REDDO2D_FILE_BYTES, platform_owner_place(owner), PLATFORM_TIER_MOVABLE);
    json_root_put(&json, root);
    unsigned int answer = json.answer;
    const unsigned int strings = json.at;
    const embed_word spans_size = (embed_word)strings * EMBED_SIZEOF(unsigned int);
    const int fits = mmgr_line_ok(&json.words.line) && mmgr_line_ok(&json.spans.line);
    unsigned int *const ends =
        (unsigned int *)g_platform_guard->temporary_buf_alloc(spans_size + EMBED_SIZEOF(unsigned int), owner);
    JsonNode *const nodes = (JsonNode *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)tree.count + 1u) * EMBED_SIZEOF(JsonNode), owner);
    const char *const bytes = fits ? platform_text_bytes(&json.words) : EMBED_NULL;
    answer = (answer != REDDO2D_READ) ? answer : (fits ? REDDO2D_READ : REDDO2D_TOO_LARGE);
    if ((answer == REDDO2D_READ) &&
        ((ends == EMBED_NULL) || (nodes == EMBED_NULL) || (bytes == EMBED_NULL) ||
         ((spans_size != 0u) && !platform_text_read(&json.spans, 0ULL, (char *)ends, spans_size))))
    {
        answer = REDDO2D_NO_CELL;
    }
    if (answer == REDDO2D_READ)
    {
        json.bytes = bytes;
        json.ends = ends;
        tree.nodes = nodes;
        tree.room = tree.count;
        json_root_put(&json, root);
        answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = json_text_ruleset(REDDO2D_JSON_TILED, 0u),
                            .rules = &rules, .owner = owner, .cell_out = &cell, .line_out = &line);
    }
    if (answer == REDDO2D_READ)
    {
        const JsonForm form = {.rules = &rules, .owner = owner};
        json_brace_put(&form, &tree, out, 0ULL);
        answer = mmgr_line_ok(&out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    void *const cells[] = {cell, nodes, ends};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(cells) / EMBED_SIZEOF(cells[0])); at += 1u)
    {
        if (cells[at] != EMBED_NULL)
        {
            g_platform_guard->buf_release(cells[at], owner);
        }
    }
    platform_text_ended(&json.spans);
    platform_text_ended(&json.words);
    return answer;
}

unsigned int reddo2d_map_json_put(const Reddo2dMapJsonCfg *args)
{
    static const unsigned int s_roots[] = {REDDO2D_JSON_MAP, REDDO2D_JSON_TILESET, REDDO2D_JSON_ASSET};
    PlatformText file;
    unsigned int root = REDDO2D_MAP_TEXT_MAP;
    platform_text_begun(&file, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer =
        EMBED_CALL(reddo2d_map_text.exported, Reddo2dMapTextCfg, .text = args->text, .length = args->length,
                   .text_out = &file, .owner = args->owner, .root_out = &root, .line_out = args->line_out);
    const char *const bytes = (answer == REDDO2D_READ) ? platform_text_bytes(&file) : EMBED_NULL;
    answer = ((answer == REDDO2D_READ) && (bytes == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    if (answer == REDDO2D_READ)
    {
        MapParse parse;
        *args->root_out = s_roots[(root <= REDDO2D_MAP_TEXT_TEMPLATE) ? root : REDDO2D_MAP_TEXT_MAP];
        // the file is below REDDO2D_FILE_BYTES, its bound
        answer = map_parsed(bytes, (unsigned int)platform_text_size(&file), &parse, args->owner, args->line_out);
        unsigned int first = 0u;
        while ((answer == REDDO2D_READ) && (first < parse.xml.nodes_count) &&
               (parse.xml.nodes[first].kind == REDDO2D_XML_TEXT))
        {
            first += 1u;
        }
        answer = (answer == REDDO2D_READ) ? json_built(&parse.xml, first, args->text_out, args->owner) : answer;
        map_parse_ended(&parse, args->owner);
    }
    platform_text_ended(&file);
    return answer;
}
