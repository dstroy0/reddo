// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_test.c: the check of the read of a map of Tiled. A TMX map reads with its tilesets, its layers, its groups and
// its objects, and its tileset of a TSX file reads after it. The finish gives the flags their bits, each place the
// bits of its tiles, and the grid of solid tiles. The same map in TMJ, with a tileset of a TSJ file, gives the same
// tables.
//
// The data of a layer reads the same in base64 with no compression, zlib, gzip and zstd. An isometric, a staggered and
// a hexagonal map each read with their grid. Each order of the draw reads. An animated tile has its frames, from each
// form of a tileset. Each refusal comes with its line.
//
// A number reads in each form that the files have, and groups read at any depth. A map reads after a byte order mark.
// Each cut of a map gives back its cells
#include "../../../../../../includes/reddo/reddo2d/map.h"
#include "../../../check/check.h"
#include "platform/platform.h"

static Reddo2dMap s_map;
static Reddo2dMap s_twin;

// the gids of the front layer, the second of the map
static const embed_u32 s_front[12] = {0u, 0u, 3u | REDDO2D_MAP_FLIP_ACROSS, 0u, 5u, 0u, 0u, 0u, 0u, 0u, 0u, 4u};

static const char s_tmx[] =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<map version=\"1.10\" orientation=\"orthogonal\" renderorder=\"right-down\" width=\"4\" height=\"3\" "
    "tilewidth=\"16\" tileheight=\"16\" infinite=\"0\">\n"
    " <tileset firstgid=\"1\" name=\"ground\" tilewidth=\"16\" tileheight=\"16\" tilecount=\"4\" columns=\"2\">\n"
    "  <image source=\"ground.png\" width=\"32\" height=\"32\"/>\n"
    "  <tile id=\"0\">\n"
    "   <animation><frame tileid=\"0\" duration=\"100\"/><frame tileid=\"1\" duration=\"50\"/></animation>\n"
    "  </tile>\n"
    "  <tile id=\"1\">\n"
    "   <properties>\n"
    "    <property name=\"solid\" type=\"bool\" value=\"true\"/>\n"
    "   </properties>\n"
    "  </tile>\n"
    "  <tile id=\"2\">\n"
    "   <properties>\n"
    "    <property name=\"water\" type=\"bool\" value=\"false\"/>\n"
    "    <property name=\"note\" value=\"deep\"/>\n"
    "   </properties>\n"
    "  </tile>\n"
    " </tileset>\n"
    " <tileset firstgid=\"5\" source=\"props.tsx\"/>\n"
    " <layer id=\"1\" name=\"back\" width=\"4\" height=\"3\">\n"
    "  <data encoding=\"csv\">\n"
    "2,1,2,1,\n"
    "2,2,2,2,\n"
    "1,1,1,1\n"
    "</data>\n"
    " </layer>\n"
    " <group id=\"2\" name=\"fore\" offsetx=\"8\" parallaxx=\"0.5\">\n"
    "  <layer id=\"3\" name=\"front\" width=\"4\" height=\"3\" opacity=\"0.5\">\n"
    "   <data encoding=\"base64\">\n"
    "   AAAAAAAAAAADAACAAAAAAAUAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAEAAAA\n"
    "   </data>\n"
    "  </layer>\n"
    " </group>\n"
    " <objectgroup id=\"4\" name=\"things\">\n"
    "  <object id=\"1\" name=\"hero\" type=\"actor.hero\" x=\"10\" y=\"20\" width=\"16\" height=\"8\"/>\n"
    "  <object id=\"2\" gid=\"1\" x=\"32\" y=\"48\" width=\"16\" height=\"16\"/>\n"
    " </objectgroup>\n"
    " <imagelayer id=\"5\" name=\"sky\" parallaxx=\"0.25\">\n"
    "  <image source=\"sky.png\" width=\"320\" height=\"180\"/>\n"
    " </imagelayer>\n"
    "</map>\n";

static const char s_tsx[] =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<tileset version=\"1.10\" name=\"props\" tilewidth=\"16\" tileheight=\"16\" tilecount=\"2\" columns=\"2\">\n"
    " <image source=\"props.png\" width=\"32\" height=\"16\"/>\n"
    " <tile id=\"0\">\n"
    "  <properties>\n"
    "   <property name=\"spike\" type=\"bool\" value=\"true\"/>\n"
    "  </properties>\n"
    "  <animation><frame tileid=\"0\" duration=\"100\"/><frame tileid=\"1\" duration=\"50\"/></animation>\n"
    " </tile>\n"
    "</tileset>\n";

static const char s_tmj[] =
    "{\"orientation\": \"orthogonal\", \"infinite\": false, \"width\": 4, \"height\": 3, \"tilewidth\": 16,\n"
    " \"tileheight\": 16,\n"
    " \"tilesets\": [{\"firstgid\": 1, \"name\": \"ground\", \"tilewidth\": 16, \"tileheight\": 16, \"tilecount\": 4,\n"
    "   \"columns\": 2, \"image\": \"ground.png\", \"imagewidth\": 32, \"imageheight\": 32,\n"
    "   \"tiles\": [{\"id\": 0, \"animation\": [{\"tileid\": 0, \"duration\": 100}, {\"tileid\": 1, \"duration\": "
    "50}]},\n"
    "    {\"id\": 1, \"properties\": [{\"name\": \"solid\", \"type\": \"bool\", \"value\": true}]},\n"
    "    {\"id\": 2, \"properties\": [{\"name\": \"water\", \"type\": \"bool\", \"value\": false},\n"
    "     {\"name\": \"note\", \"type\": \"string\", \"value\": \"deep\"}]}]},\n"
    "  {\"firstgid\": 5, \"source\": \"props.tsj\"}],\n"
    " \"layers\": [{\"type\": \"tilelayer\", \"name\": \"back\", \"width\": 4, \"height\": 3,\n"
    "   \"data\": [2, 1, 2, 1, 2, 2, 2, 2, 1, 1, 1, 1]},\n"
    "  {\"type\": \"group\", \"name\": \"fore\", \"offsetx\": 8, \"parallaxx\": 0.5, \"layers\": [\n"
    "   {\"type\": \"tilelayer\", \"name\": \"front\", \"width\": 4, \"height\": 3, \"opacity\": 0.5,\n"
    "    \"encoding\": \"base64\", \"compression\": \"zlib\", \"data\": \"eJxjYIAAZgaGBhDNCuVjAywMDAwAE9gAjQ==\"}]},\n"
    "  {\"type\": \"objectgroup\", \"name\": \"things\", \"objects\": [\n"
    "   {\"id\": 1, \"name\": \"hero\", \"type\": \"actor.hero\", \"x\": 10, \"y\": 20, \"width\": 16, \"height\": "
    "8},\n"
    "   {\"id\": 2, \"gid\": 1, \"x\": 32, \"y\": 48, \"width\": 16, \"height\": 16}]},\n"
    "  {\"type\": \"imagelayer\", \"name\": \"sky\", \"image\": \"sky.png\", \"parallaxx\": 0.25}]}\n";

static const char s_tsj[] =
    "{\"name\": \"props\", \"tilewidth\": 16, \"tileheight\": 16, \"tilecount\": 2, \"columns\": 2,\n"
    " \"image\": \"props.png\", \"imagewidth\": 32, \"imageheight\": 16,\n"
    " \"tiles\": [{\"id\": 0, \"properties\": [{\"name\": \"spike\", \"type\": \"bool\", "
    "\"value\": true}],\n"
    "  \"animation\": [{\"tileid\": 0, \"duration\": 100}, {\"tileid\": 1, \"duration\": 50}]}]}\n";

// the length of a terminated text of the check, far below 2^17 bytes
static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 131072u);
}

// the text read into `map`, its line into `line`: the answer
static unsigned int read_of(Reddo2dMap *map, const char *text, unsigned int *line)
{
    return EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = text, .length = length_of(text), .map = map,
                      .owner = g_view_owner, .line_out = line);
}

// whether `count` bytes at `left` and `right` are the same
static int same(const void *left, const void *right, embed_word count)
{
    return EMBED_CALL(memor.cmp, MemoriaCfg, .src = left, .other = right, .bytes = count) == 0;
}

// Whether each tileset of `map` has the one animation of its tile 0, with the tile 0 for 100 milliseconds and the tile
// 1 for 50. Then whether the first gid of each tileset alone has an animation
static int animations_read(const Reddo2dMap *map)
{
    static const Reddo2dMapAnimation animation = {0u, 0u, 2u, 150u};
    static const Reddo2dMapFrame frames[2] = {{0u, 100u}, {1u, 50u}};
    static const embed_u32 gids[7] = {0u, 1u, 0u, 0u, 0u, 1u, 0u};
    int read =
        (map->tilesets_count == 2u) && (map->gid_end == 7u) && same(map->gid_animation, gids, EMBED_SIZEOF(gids));
    for (unsigned int at = 0u; read && (at < map->tilesets_count); at += 1u)
    {
        const Reddo2dMapTileset *const tileset = &map->tilesets[at];
        read = (tileset->animations_count == 1u) && (tileset->frames_count == 2u) &&
               same(tileset->animations, &animation, EMBED_SIZEOF(animation)) &&
               same(tileset->frames, frames, EMBED_SIZEOF(frames));
    }
    return read;
}

static void tmx_checked(void)
{
    unsigned int line = 0u;
    check_that(read_of(&s_map, s_tmx, &line) == REDDO2D_READ, "a TMX map reads");
    const Reddo2dMap *const map = &s_map;
    check_that((map->width == 4u) && (map->height == 3u) && (map->tile_width == 16u) && (map->tile_height == 16u) &&
                   (map->layers_count == 4u) && (map->tilesets_count == 2u) && (map->objects_count == 2u) &&
                   (map->gids_count == 24u),
               "the map holds its size, its tile, and the counts of its tables");
    check_that((map->tilesets[0].read == 1u) && (map->tilesets[0].tiles == 4u) &&
                   (map->tilesets[0].image_width == 32u) && (map->tilesets[0].flags_count == 1u) &&
                   same(map->tilesets[0].image, "ground.png", 11u) && (map->tilesets[1].read == 0u) &&
                   (map->tilesets[1].first_gid == 5u) && same(map->tilesets[1].source, "props.tsx", 10u),
               "a tileset keeps its image and the bool properties that are true, and a tileset of its own file waits");
    check_that((map->gids[0] == 2u) && (map->gids[11] == 1u) && same(map->gids + 12u, s_front, EMBED_SIZEOF(s_front)),
               "the CSV data and the base64 data give the gids, with their flips");
    const Reddo2dMapLayer *const front = &map->layers[1];
    check_that(same(front->name, "front", 6u) && (front->offset_x == REDDO2D_FIXED(8)) &&
                   (front->parallax_x == (REDDO2D_FIXED(1) / 2)) && (front->parallax_y == REDDO2D_FIXED(1)) &&
                   (front->opacity == (REDDO2D_FIXED(1) / 2)) && (front->visible == 1u),
               "a layer inside a group takes the offset and the parallax of the group");
    check_that((map->layers[2].kind == REDDO2D_MAP_OBJECT_LAYER) && (map->layers[2].count == 2u) &&
                   (map->layers[3].kind == REDDO2D_MAP_IMAGE_LAYER) && same(map->layers[3].image, "sky.png", 8u) &&
                   (map->layers[3].parallax_x == (REDDO2D_FIXED(1) / 4)),
               "an object layer holds its objects, and an image layer its image");
    check_that(same(map->objects[0].type, "actor.hero", 11u) && (map->objects[0].x == REDDO2D_FIXED(10)) &&
                   (map->objects[0].y == REDDO2D_FIXED(20)) && (map->objects[1].gid == 1u) &&
                   (map->objects[1].y == REDDO2D_FIXED(32)),
               "an object keeps its type and its box, and a tile object moves up to its top left");
    check_that(EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner,
                          .line_out = &line) == REDDO2D_NAME_UNKNOWN,
               "a map does not finish before its tileset of its own file reads");
    check_that((EMBED_CALL(reddo2d_map.tileset_read, Reddo2dMapCfg, .map = &s_map, .tileset = 0u, .text = s_tsx,
                           .length = length_of(s_tsx), .owner = g_view_owner, .line_out = &line) == REDDO2D_RANGE) &&
                   (EMBED_CALL(reddo2d_map.tileset_read, Reddo2dMapCfg, .map = &s_map, .tileset = 1u, .text = s_tsx,
                               .length = length_of(s_tsx), .owner = g_view_owner, .line_out = &line) == REDDO2D_READ),
               "a TSX file reads into the tileset that names it, and into no other");
    check_that(EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner,
                          .line_out = &line) == REDDO2D_READ,
               "the map finishes");
    check_that((map->names_count == 2u) &&
                   (EMBED_CALL(reddo2d_map.flag, Reddo2dMapCfg, .map_read = map, .name = "solid") == 0u) &&
                   (EMBED_CALL(reddo2d_map.flag, Reddo2dMapCfg, .map_read = map, .name = "spike") == 1u) &&
                   (EMBED_CALL(reddo2d_map.flag, Reddo2dMapCfg, .map_read = map, .name = "water") == REDDO2D_NONE),
               "each flag is a bit in the order of the names, and a bool that is false is no flag");
    check_that((map->bits[0] == 1u) && (map->bits[1] == 0u) && (map->bits[4] == 3u) && (map->bits[8] == 0u),
               "each place takes the bits of the tiles of each layer at it");
    static const unsigned char rows[12] = {1u, 0u, 1u, 0u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u};
    static const unsigned char columns[12] = {1u, 1u, 0u, 0u, 1u, 0u, 1u, 1u, 0u, 0u, 1u, 0u};
    check_that(same(map->solid, rows, 12u) && same(map->solid_down, columns, 12u) && (map->tiles.columns == 4u) &&
                   (map->tiles.rows == 3u) && (map->tiles.width == REDDO2D_FIXED(16)) &&
                   (map->tiles.height == REDDO2D_FIXED(16)),
               "the flag solid fills the grid of solid tiles by rows and by columns");
    check_that(animations_read(map),
               "an animated tile of TMX and of TSX has its frames, and its gid has the animation");
    check_that((EMBED_CALL(reddo2d_map.tileset, Reddo2dMapCfg, .map_read = map, .gid = 6u) == 1u) &&
                   (EMBED_CALL(reddo2d_map.tileset, Reddo2dMapCfg, .map_read = map,
                               .gid = 3u | REDDO2D_MAP_FLIP_ACROSS) == 0u) &&
                   (EMBED_CALL(reddo2d_map.tileset, Reddo2dMapCfg, .map_read = map, .gid = 0u) == REDDO2D_NONE) &&
                   (EMBED_CALL(reddo2d_map.tileset, Reddo2dMapCfg, .map_read = map, .gid = 7u) == REDDO2D_NONE),
               "a gid finds its tileset without its flips, and the gid 0 or a gid past each tileset finds none");
}

// the text of a map of CHECK_FLAGS tiles
#define CHECK_FLAGS 513u
static char s_flags_text[128u * (CHECK_FLAGS + 8u)];

// A map with a cell for each of `count` tiles, whose tile n has the flag n + 1000. The last cell has the first tile
// too. The answer is that of the finish
static unsigned int flags_of(unsigned int count)
{
    VerbaLinea line = mmgr_line_over(s_flags_text, EMBED_SIZEOF(s_flags_text));
    mmgr_line_put(&line, "<map width=\"");
    mmgr_line_decimal(&line, count, 1u);
    mmgr_line_put(&line, "\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"><tileset firstgid=\"1\" name=\"t\" "
                         "tilewidth=\"8\" tileheight=\"8\" tilecount=\"");
    mmgr_line_decimal(&line, count, 1u);
    mmgr_line_put(&line, "\" columns=\"1\"><image source=\"t.png\" width=\"8\" height=\"8\"/>");
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_put(&line, "<tile id=\"");
        mmgr_line_decimal(&line, at, 1u);
        mmgr_line_put(&line, "\"><properties><property name=\"f");
        mmgr_line_decimal(&line, at + 1000u, 1u);
        mmgr_line_put(&line, "\" type=\"bool\" value=\"true\"/></properties></tile>");
    }
    mmgr_line_put(&line, "</tileset><layer name=\"a\" width=\"");
    mmgr_line_decimal(&line, count, 1u);
    mmgr_line_put(&line, "\" height=\"1\"><data encoding=\"csv\">");
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_decimal(&line, at + 1u, 1u);
        mmgr_line_put(&line, ((at + 1u) < count) ? "," : "</data></layer></map>");
    }
    unsigned int at_line = 0u;
    const unsigned int read = (mmgr_line_finish(&line) != 0u) ? read_of(&s_map, s_flags_text, &at_line) : REDDO2D_RANGE;
    return (read == REDDO2D_READ) ? EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map,
                                               .owner = g_view_owner, .line_out = &at_line)
                                  : read;
}

static void flags_checked(void)
{
    int alone = (flags_of(REDDO2D_MAP_FLAGS) == REDDO2D_READ) && (s_map.names_count == REDDO2D_MAP_FLAGS) &&
                (s_map.flag_words == REDDO2D_MAP_FLAG_WORDS);
    for (unsigned int place = 0u; alone && (place < REDDO2D_MAP_FLAGS); place += 1u)
    {
        for (unsigned int flag = 0u; alone && (flag < REDDO2D_MAP_FLAGS); flag += 1u)
        {
            const int is = flag == place;
            alone = (reddo2d_map_flagged(&s_map.bits[place * s_map.flag_words], flag) == is) &&
                    (reddo2d_map_flagged(&s_map.gid_bits[(place + 1u) * s_map.flag_words], flag) == is);
        }
    }
    check_that(alone && !reddo2d_map_flagged(s_map.bits, REDDO2D_NONE),
               "each place and each gid of a map with 512 flags has its own flag alone");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    check_that((flags_of(32u) == REDDO2D_READ) && (s_map.flag_words == 1u), "32 flags take one word");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    check_that((flags_of(33u) == REDDO2D_READ) && (s_map.flag_words == 2u), "and one more takes a second word");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    check_that(flags_of(CHECK_FLAGS) == REDDO2D_TABLE_FULL, "a map with 513 flags is a refusal");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
}

// whether the map `text` reads with a layer whose mode is `individual` and whose sort offset is `offset` pixels
static int mode_is(const char *text, unsigned int individual, int offset)
{
    unsigned int line = 0u;
    const int is = (read_of(&s_map, text, &line) == REDDO2D_READ) && (s_map.layers_count == 1u) &&
                   (s_map.layers[0].individual == individual) &&
                   (s_map.layers[0].sort_offset_y == REDDO2D_FIXED(offset)) && (s_map.gids[0] == 0u);
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    return is;
}

// a TMX map of one cell whose layer has the properties `listed`
#define CHECK_MODE(listed)                                                                                             \
    "<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"><layer name=\"a\" width=\"1\" height=\"1\">"       \
    "<properties>" listed "</properties><data encoding=\"csv\">0</data></layer></map>"

static void modes_checked(void)
{
    check_that(mode_is(CHECK_MODE("<property name=\"note\" value=\"individual\"/>"
                                  "<property name=\"tilemap_mode\" value=\"individual\"/>"
                                  "<property name=\"sort_offset_y\" type=\"int\" value=\"12\"/>"),
                       1u, 12),
               "the properties of a layer of TMX give its mode and its sort offset");
    check_that(mode_is(CHECK_MODE("<property name=\"tilemap_mode\" value=\"chunk\"/>"
                                  "<property name=\"sort_offset_y\" value=\"low\"/>"),
                       0u, 0),
               "a layer with the mode chunk and an offset that is no number has the defaults");
    check_that(mode_is("{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8, \"layers\": [{\"type\": "
                       "\"tilelayer\", \"name\": \"a\", \"width\": 1, \"height\": 1, \"properties\": [{\"name\": "
                       "\"sort_offset_y\", \"type\": \"int\", \"value\": -4}, {\"name\": \"tilemap_mode\", \"type\": "
                       "\"string\", \"value\": \"individual\"}], \"data\": [0]}]}",
                       1u, -4),
               "the properties of a layer of TMJ give the same");
    check_that(mode_is("map version 1.10 orientation orthogonal width 1 height 1 tilewidth 8 tileheight 8 infinite 0 "
                       ":\n  layer id 1 name a width 1 height 1 :\n    properties :\n"
                       "      property name tilemap_mode value individual\n"
                       "      property name sort_offset_y type int value 32\n    end\n"
                       "    data encoding csv :\n      0\n    end\n  end\nend\n",
                       1u, 32),
               "the properties of a layer of a map text give the same");
}

static void tmj_checked(void)
{
    unsigned int line = 0u;
    check_that((read_of(&s_twin, s_tmj, &line) == REDDO2D_READ) &&
                   (EMBED_CALL(reddo2d_map.tileset_read, Reddo2dMapCfg, .map = &s_twin, .tileset = 1u, .text = s_tsj,
                               .length = length_of(s_tsj), .owner = g_view_owner, .line_out = &line) == REDDO2D_READ) &&
                   (EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_twin, .owner = g_view_owner,
                               .line_out = &line) == REDDO2D_READ),
               "a TMJ map, its TSJ tileset and its finish read");
    const Reddo2dMap *const twin = &s_twin;
    int layers = (twin->layers_count == s_map.layers_count);
    for (unsigned int at = 0u; layers && (at < twin->layers_count); at += 1u)
    {
        const Reddo2dMapLayer *const one = &s_map.layers[at];
        const Reddo2dMapLayer *const two = &twin->layers[at];
        layers = same(one->name, two->name, REDDO2D_CHAIN_BYTES) && (one->kind == two->kind) &&
                 (one->offset_x == two->offset_x) && (one->parallax_x == two->parallax_x) &&
                 (one->opacity == two->opacity) && (one->first == two->first) && (one->count == two->count) &&
                 same(one->image, two->image, REDDO2D_MAP_PATH_BYTES);
    }
    int objects = (twin->objects_count == s_map.objects_count);
    for (unsigned int at = 0u; objects && (at < twin->objects_count); at += 1u)
    {
        const Reddo2dMapObject *const one = &s_map.objects[at];
        const Reddo2dMapObject *const two = &twin->objects[at];
        objects = same(one->type, two->type, REDDO2D_CHAIN_BYTES) && (one->x == two->x) && (one->y == two->y) &&
                  (one->width == two->width) && (one->gid == two->gid);
    }
    check_that(layers && objects, "the layers and the objects of TMJ are those of TMX");
    check_that(same(twin->gids, s_map.gids, EMBED_SIZEOF(embed_u32) * 24u) &&
                   same(twin->bits, s_map.bits, EMBED_SIZEOF(embed_u32) * 12u) && same(twin->solid, s_map.solid, 12u) &&
                   (twin->names_count == s_map.names_count) &&
                   same(twin->names, s_map.names, (embed_word)twin->names_count * REDDO2D_CHAIN_BYTES),
               "the gids, the bits and the solid tiles of TMJ are those of TMX");
    check_that(animations_read(twin), "an animated tile of TMJ and of TSJ has its frames, and its gid the animation");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_twin, .owner = g_view_owner);
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
}

// The read of a map of 4 by 3 with one layer of the base64 `data` in the compression `compression`. The answer is
// whether it reads, with the gids of the front layer
static int base64_read(const char *compression, const char *data)
{
    static char text[1024];
    static const char head[] =
        "<map orientation=\"orthogonal\" width=\"4\" height=\"3\" tilewidth=\"16\" tileheight=\"16\">"
        "<layer name=\"l\" width=\"4\" height=\"3\"><data encoding=\"base64\" compression=\"";
    const char *const parts[5] = {head, compression, "\">", data, "</data></layer></map>"};
    unsigned int at = 0u;
    for (unsigned int part = 0u; part < 5u; part += 1u)
    {
        const char *const piece = parts[part];
        const unsigned int length = length_of(piece);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = text + at, .src = piece, .bytes = length);
        at += length;
    }
    text[at] = '\0';
    unsigned int line = 0u;
    const int read = (read_of(&s_map, text, &line) == REDDO2D_READ) && same(s_map.gids, s_front, EMBED_SIZEOF(s_front));
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    return read;
}

static void base64_checked(void)
{
    check_that(base64_read("", "AAAAAAAAAAADAACAAAAAAAUAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAEAAAA"),
               "base64 data with no compression reads");
    check_that(base64_read("zlib", "eJxjYIAAZgaGBhDNCuVjAywMDAwAE9gAjQ=="), "base64 data in zlib reads");
    check_that(base64_read("gzip", "H4sIAAAAAAAC/2NggABmBoYGEM3KgBuwMDAwAACgYgZwMAAAAA=="),
               "base64 data in gzip reads");
    check_that(base64_read("zstd", "KLUv/SAwtQAAYAAAAwAAgAUABAAAAAMAOMMsjGAACw=="), "base64 data in zstd reads");
}

// Whether the map `text` reads and finishes with the orientation `orientation`, the side `side`, and the stagger on x
// and the index `even` as `across` and `even`. The call gives back the map
static int grid_reads(const char *text, unsigned int orientation, unsigned int side, unsigned int across,
                      unsigned int even)
{
    unsigned int line = 0u;
    const int read = (read_of(&s_map, text, &line) == REDDO2D_READ) &&
                     (EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner,
                                 .line_out = &line) == REDDO2D_READ) &&
                     (s_map.orientation == orientation) && (s_map.hex_side == side) && (s_map.stagger_x == across) &&
                     (s_map.stagger_even == even);
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    return read;
}

static void orientations_checked(void)
{
    static const char hexagonal[] = "<map orientation=\"hexagonal\" width=\"4\" height=\"3\" tilewidth=\"16\" "
                                    "tileheight=\"16\" hexsidelength=\"8\" staggeraxis=\"x\" staggerindex=\"even\"/>";
    static const char hexagonal_json[] =
        "{\"orientation\": \"hexagonal\", \"width\": 4, \"height\": 3, \"tilewidth\": 16, \"tileheight\": 16,\n"
        " \"hexsidelength\": 8, \"staggeraxis\": \"x\", \"staggerindex\": \"even\", \"layers\": []}";
    check_that(grid_reads(hexagonal, REDDO2D_MAP_HEXAGONAL, 8u, 1u, 1u),
               "a hexagonal map reads with its side, its axis and its index");
    check_that(grid_reads(hexagonal_json, REDDO2D_MAP_HEXAGONAL, 8u, 1u, 1u),
               "a hexagonal map in TMJ reads as the same map in TMX");
    check_that(
        grid_reads("<map orientation=\"isometric\" width=\"4\" height=\"3\" tilewidth=\"32\" tileheight=\"16\"/>",
                   REDDO2D_MAP_ISOMETRIC, 0u, 0u, 0u),
        "an isometric map reads");
    check_that(
        grid_reads("<map orientation=\"staggered\" width=\"4\" height=\"3\" tilewidth=\"32\" tileheight=\"16\"/>",
                   REDDO2D_MAP_STAGGERED, 0u, 0u, 0u),
        "a staggered map that gives no axis and no index staggers on y, and its odd rows move");
    check_that(grid_reads("<map orientation=\"staggered\" width=\"4\" height=\"3\" tilewidth=\"32\" tileheight=\"16\" "
                          "staggeraxis=\"y\" staggerindex=\"odd\"/>",
                          REDDO2D_MAP_STAGGERED, 0u, 0u, 0u),
               "the axis y and the index odd are those of a map that gives none");
    check_that(grid_reads("<map orientation=\"orthogonal\" width=\"4\" height=\"3\" tilewidth=\"1\" tileheight=\"1\"/>",
                          REDDO2D_MAP_ORTHOGONAL, 0u, 0u, 0u) &&
                   grid_reads("<map width=\"4\" height=\"3\" tilewidth=\"1\" tileheight=\"1\"/>",
                              REDDO2D_MAP_ORTHOGONAL, 0u, 0u, 0u),
               "a map with no orientation is orthogonal, and its tile can be 1 pixel wide and high");
}

// whether the map `text` reads with the order `order` of the draw of its tiles
static int order_reads(const char *text, unsigned int order)
{
    unsigned int line = 0u;
    const int read = (read_of(&s_map, text, &line) == REDDO2D_READ) && (s_map.render_order == order);
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    return read;
}

// a map of one cell with the attribute `order`
#define CHECK_ORDER(order) "<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\" " order "/>"

static void orders_checked(void)
{
    check_that(order_reads(CHECK_ORDER("renderorder=\"right-down\""), REDDO2D_MAP_RIGHT_DOWN) &&
                   order_reads(CHECK_ORDER("renderorder=\"right-up\""), REDDO2D_MAP_RIGHT_UP) &&
                   order_reads(CHECK_ORDER("renderorder=\"left-down\""), REDDO2D_MAP_LEFT_DOWN) &&
                   order_reads(CHECK_ORDER("renderorder=\"left-up\""), REDDO2D_MAP_LEFT_UP),
               "each order of the draw of Tiled reads");
    check_that(order_reads("{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8, \"renderorder\": "
                           "\"left-up\", \"layers\": []}",
                           REDDO2D_MAP_LEFT_UP),
               "the order of the draw reads from a map in TMJ");
    check_that(order_reads(CHECK_ORDER(""), REDDO2D_MAP_RIGHT_DOWN) &&
                   order_reads(CHECK_ORDER("renderorder=\"spiral\""), REDDO2D_MAP_RIGHT_DOWN),
               "a map with no order, or with a word that Tiled does not have, draws to the right and then down");
}

// A layer with a tint in a group with a tint, then a layer with none, in TMX and in TMJ. The tint of the first is
// 128, 255, 128, 64 times 255, 128, 128, 128, each product over 255
static void tints_checked(void)
{
    static const char *const texts[2] = {
        "<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"><group tintcolor=\"#808080\">"
        "<layer tintcolor=\"#80ff8040\"/></group><imagelayer/></map>",
        "{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8, \"layers\": [\n"
        " {\"type\": \"group\", \"tintcolor\": \"#808080\", \"layers\": [\n"
        "  {\"type\": \"tilelayer\", \"tintcolor\": \"#80ff8040\", \"data\": [0]}]},\n"
        " {\"type\": \"imagelayer\"}]}"};
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        unsigned int line = 0u;
        check_that((read_of(&s_map, texts[at], &line) == REDDO2D_READ) && (s_map.layers[0].tint == 0x80804020u) &&
                       (s_map.layers[1].tint == 0xffffffffu),
                   "a layer multiplies its tint by the tint of its group, and a layer with no tint is white");
        EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    }
}

// The offset of the tiles of a tileset in the map file, in TMX and in TMJ. Then the tileset of a file of its own, in
// TSX and in TSJ. A tileset that gives no offset has 0 and 0
static void offsets_checked(void)
{
    static const char *const maps[2] = {
        "<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">"
        "<tileset firstgid=\"1\" tilecount=\"1\"><tileoffset x=\"3\" y=\"-4\"/></tileset>"
        "<tileset firstgid=\"2\" tilecount=\"1\"/><tileset firstgid=\"3\" source=\"own\"/></map>",
        "{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8, \"layers\": [], \"tilesets\": [\n"
        " {\"firstgid\": 1, \"tilecount\": 1, \"tileoffset\": {\"x\": 3, \"y\": -4}},\n"
        " {\"firstgid\": 2, \"tilecount\": 1}, {\"firstgid\": 3, \"source\": \"own\"}]}"};
    static const char *const own[2] = {"<tileset tilecount=\"1\"><tileoffset x=\"-1.5\"/></tileset>",
                                       "{\"tilecount\": 1, \"tileoffset\": {\"x\": -1.5}}"};
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        unsigned int line = 0u;
        check_that((read_of(&s_map, maps[at], &line) == REDDO2D_READ) &&
                       (s_map.tilesets[0].offset_x == REDDO2D_FIXED(3)) &&
                       (s_map.tilesets[0].offset_y == REDDO2D_FIXED(-4)) && (s_map.tilesets[1].offset_x == 0) &&
                       (s_map.tilesets[1].offset_y == 0),
                   "a tileset has the offset of its tiles, 0 where it gives none");
        check_that(
            (EMBED_CALL(reddo2d_map.tileset_read, Reddo2dMapCfg, .map = &s_map, .tileset = 2u, .text = own[at],
                        .length = length_of(own[at]), .owner = g_view_owner, .line_out = &line) == REDDO2D_READ) &&
                (s_map.tilesets[2].offset_x == (REDDO2D_FIXED(-3) / 2)) && (s_map.tilesets[2].offset_y == 0),
            "a tileset of its own file has the offset of its tiles");
        EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    }
}

// Three animations of one tileset, each with its first frame after the frames of the one before it. The time of an
// animation is 0 where a frame has a duration of 0. An animation with no frame is no animation
static void animations_checked(void)
{
    static const char *const maps[2] = {
        "<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"><tileset firstgid=\"1\" tilecount=\"5\">"
        "<tile id=\"0\"><animation/></tile>"
        "<tile id=\"1\"><animation><frame tileid=\"1\" duration=\"10\"/></animation></tile>"
        "<tile id=\"4\"><animation><frame tileid=\"0\" duration=\"10\"/><frame tileid=\"2\" duration=\"0\"/>"
        "<frame tileid=\"3\" duration=\"10\"/></animation></tile>"
        "<tile id=\"3\"><animation><frame tileid=\"4\" duration=\"7\"/><frame tileid=\"0\" duration=\"8\"/>"
        "</animation></tile></tileset></map>",
        "{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8, \"layers\": [], \"tilesets\": [\n"
        " {\"firstgid\": 1, \"tilecount\": 5, \"tiles\": [{\"id\": 0, \"animation\": []},\n"
        "  {\"id\": 1, \"animation\": [{\"tileid\": 1, \"duration\": 10}]},\n"
        "  {\"id\": 4, \"animation\": [{\"tileid\": 0, \"duration\": 10}, {\"tileid\": 2, \"duration\": 0},\n"
        "   {\"tileid\": 3, \"duration\": 10}]},\n"
        "  {\"id\": 3, \"animation\": [{\"tileid\": 4, \"duration\": 7}, {\"tileid\": 0, \"duration\": 8}]}]}]}"};
    static const Reddo2dMapAnimation animations[3] = {{1u, 0u, 1u, 10u}, {4u, 1u, 3u, 0u}, {3u, 4u, 2u, 15u}};
    static const embed_u32 gids[6] = {0u, 0u, 1u, 0u, 3u, 2u};
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        unsigned int line = 0u;
        check_that((read_of(&s_map, maps[at], &line) == REDDO2D_READ) &&
                       (EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner,
                                   .line_out = &line) == REDDO2D_READ) &&
                       (s_map.tilesets[0].animations_count == 3u) && (s_map.tilesets[0].frames_count == 6u) &&
                       same(s_map.tilesets[0].animations, animations, EMBED_SIZEOF(animations)) &&
                       same(s_map.gid_animation, gids, EMBED_SIZEOF(gids)),
                   "each animation has its place, its frames and its time, and one with no frame is none");
        EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    }
}

// An isometric map of 1 by 1 with 2 layers. Its tile 1 is solid, and its second layer, at the line 4, holds `gid`
#define CHECK_SOLID(gid)                                                                                               \
    "<map orientation=\"isometric\" width=\"1\" height=\"1\" tilewidth=\"16\" tileheight=\"8\">\n"                     \
    "<tileset firstgid=\"1\" tilecount=\"2\"><tile id=\"1\"><properties>"                                              \
    "<property name=\"solid\" type=\"bool\" value=\"true\"/></properties></tile></tileset>\n"                          \
    "<layer><data encoding=\"csv\">1</data></layer>\n"                                                                 \
    "<layer><data encoding=\"csv\">" gid "</data></layer></map>"

static void solids_checked(void)
{
    unsigned int line = 0u;
    check_that((read_of(&s_map, CHECK_SOLID("2"), &line) == REDDO2D_READ) &&
                   (EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner,
                               .line_out = &line) == REDDO2D_UNKNOWN) &&
                   (line == 4u),
               "an isometric map with a solid tile does not finish, at the line of the layer that holds the tile");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    check_that(grid_reads(CHECK_SOLID("1"), REDDO2D_MAP_ISOMETRIC, 0u, 0u, 0u),
               "an isometric map finishes where no layer holds the solid tile of its tileset");
}

// A map of 3 by 1 in TMX and in TMJ. Its tile 0 is solid with the static friction 0.25, the dynamic friction 0 and the
// restitution 1, and its tile 1 is solid with no surface. Its tile 2 has a friction and is not solid. The property
// `restitution` of the tile 1 is a string, and thus it is no share
static const char s_surface_tmx[] =
    "<map orientation=\"orthogonal\" width=\"3\" height=\"1\" tilewidth=\"16\" tileheight=\"16\">"
    "<tileset firstgid=\"1\" tilecount=\"3\"><tile id=\"0\"><properties>"
    "<property name=\"dynamic_friction\" type=\"int\" value=\"0\"/>"
    "<property name=\"restitution\" type=\"int\" value=\"1\"/>"
    "<property name=\"solid\" type=\"bool\" value=\"true\"/>"
    "<property name=\"static_friction\" type=\"float\" value=\"0.25\"/></properties></tile>"
    "<tile id=\"1\"><properties><property name=\"restitution\" value=\"1\"/>"
    "<property name=\"solid\" type=\"bool\" value=\"true\"/></properties></tile>"
    "<tile id=\"2\"><properties><property name=\"static_friction\" type=\"float\" value=\"0.5\"/></properties></tile>"
    "</tileset><layer><data encoding=\"csv\">1,2,3</data></layer></map>";
static const char s_surface_tmj[] =
    "{\"orientation\": \"orthogonal\", \"width\": 3, \"height\": 1, \"tilewidth\": 16, \"tileheight\": 16, "
    "\"tilesets\": [{\"firstgid\": 1, \"tilecount\": 3, \"tiles\": [{\"id\": 0, \"properties\": ["
    "{\"name\": \"dynamic_friction\", \"type\": \"int\", \"value\": 0}, "
    "{\"name\": \"restitution\", \"type\": \"int\", \"value\": 1}, "
    "{\"name\": \"solid\", \"type\": \"bool\", \"value\": true}, "
    "{\"name\": \"static_friction\", \"type\": \"float\", \"value\": 0.25}]}, "
    "{\"id\": 1, \"properties\": [{\"name\": \"restitution\", \"type\": \"string\", \"value\": \"1\"}, "
    "{\"name\": \"solid\", \"type\": \"bool\", \"value\": true}]}, "
    "{\"id\": 2, \"properties\": [{\"name\": \"static_friction\", \"type\": \"float\", \"value\": 0.5}]}]}], "
    "\"layers\": [{\"type\": \"tilelayer\", \"width\": 3, \"height\": 1, \"data\": [1, 2, 3]}]}";

// The same map in the form of an early file, with the types of the properties beside them. In the second text the
// properties have no types, and thus the values give them. The tile 2 of each has an animation of two frames
#define CHECK_EARLY(types_)                                                                                            \
    "{\"orientation\": \"orthogonal\", \"width\": 3, \"height\": 1, \"tilewidth\": 16, \"tileheight\": 16, "           \
    "\"tilesets\": [{\"firstgid\": 1, \"tilecount\": 3, \"tileproperties\": {"                                         \
    "\"0\": {\"dynamic_friction\": 0, \"restitution\": 1, \"solid\": true, \"static_friction\": 0.25}, "               \
    "\"1\": {\"restitution\": \"1\", \"solid\": true}, \"2\": {\"static_friction\": 0.5}}, " types_                    \
    "\"tiles\": {\"2\": {\"animation\": [{\"duration\": 100, \"tileid\": 1}, {\"duration\": 50, \"tileid\": 2}]}}}], " \
    "\"layers\": [{\"type\": \"tilelayer\", \"width\": 3, \"height\": 1, \"data\": [1, 2, 3]}]}"
static const char s_early_typed[] = CHECK_EARLY(
    "\"tilepropertytypes\": {\"0\": {\"dynamic_friction\": \"int\", \"restitution\": \"int\", \"solid\": \"bool\", "
    "\"static_friction\": \"float\"}, \"1\": {\"restitution\": \"string\", \"solid\": \"bool\"}, "
    "\"2\": {\"static_friction\": \"float\"}}, ");
static const char s_early[] = CHECK_EARLY("");

static void surfaces_checked(void)
{
    const char *const texts[4] = {s_surface_tmx, s_surface_tmj, s_early_typed, s_early};
    static const unsigned char solid[3] = {2u, 1u, 0u};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        unsigned int line = 0u;
        const int reads = (read_of(&s_map, texts[at], &line) == REDDO2D_READ) &&
                          (EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner,
                                      .line_out = &line) == REDDO2D_READ);
        const PhysicsTiles *const tiles = &s_map.tiles;
        check_that(reads && same(tiles->solid, solid, 3u) && same(tiles->solid_down, solid, 3u) &&
                       (tiles->surfaces_count == 2u) &&
                       (tiles->surfaces[0].static_friction == (REDDO2D_FIXED(1) / 4)) &&
                       (tiles->surfaces[0].dynamic_friction == 0) &&
                       (tiles->surfaces[0].restitution == REDDO2D_FIXED(1)) && (s_map.names_count == 1u),
                   "the numbers of a solid tile give its surface in TMX, in TMJ and in an early file");
        const Reddo2dMapTileset *const tileset = &s_map.tilesets[0];
        check_that((at < 2u) || ((tileset->animations_count == 1u) && (tileset->animations[0].tile == 2u) &&
                                 (tileset->animations[0].count == 2u) && (tileset->frames[1].tile == 2u)),
                   "an animated tile of an early file has its frames");
        EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    }
}

static int refused(const char *text, unsigned int answer, unsigned int line);

// The refusals of the properties of an early file, each at its line
static void early_refused(void)
{
#define CHECK_EARLY_TILE(tile_)                                                                                        \
    "{\"orientation\": \"orthogonal\", \"width\": 1, \"height\": 1, \"tilewidth\": 16, \"tileheight\": 16,\n"          \
    "\"tilesets\": [{\"firstgid\": 1, \"tilecount\": 3, \"tileproperties\": {\n" tile_ "}}], \"layers\": []}"
    check_that(refused(CHECK_EARLY_TILE("\"3\": {\"solid\": true}"), REDDO2D_RANGE, 3u) &&
                   refused(CHECK_EARLY_TILE("\"one\": {\"solid\": true}"), REDDO2D_NUMBER, 3u) &&
                   refused(CHECK_EARLY_TILE("\"0\": {\n\"restitution\": 1.5}"), REDDO2D_RANGE, 4u),
               "a tile of an early file past its tileset, one with no number and a share past 1 are refused");
}

// the answer of the read of `text`, and whether its line is `line`
static int refused(const char *text, unsigned int answer, unsigned int line)
{
    unsigned int at = 0u;
    const unsigned int read = read_of(&s_map, text, &at);
    return (read == answer) && (at == line) && (s_map.cells[0] == EMBED_NULL);
}

static void surface_refused(void)
{
    check_that(refused("<map orientation=\"orthogonal\" width=\"1\" height=\"1\" tilewidth=\"16\" tileheight=\"16\">\n"
                       "<tileset firstgid=\"1\" tilecount=\"1\"><tile id=\"0\"><properties>\n"
                       "<property name=\"restitution\" type=\"float\" value=\"1.5\"/></properties></tile></tileset>\n"
                       "<layer><data encoding=\"csv\">1</data></layer></map>",
                       REDDO2D_RANGE, 3u),
               "a restitution of a tile past 1 does not read, at its line");
}

// a map whose tileset of 2 tiles has an animation of the tile `id`, with the frames `frames` at the line 3
#define CHECK_FRAMES(id, frames)                                                                                       \
    "<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"><tileset firstgid=\"1\" tilecount=\"2\">\n"        \
    "<tile id=\"" id "\"><animation>\n" frames "</animation></tile></tileset></map>"

static void frames_refused(void)
{
    check_that(refused(CHECK_FRAMES("0", "<frame tileid=\"2\" duration=\"9\"/>"), REDDO2D_RANGE, 3u) &&
                   refused(CHECK_FRAMES("2", "<frame tileid=\"0\" duration=\"9\"/>"), REDDO2D_RANGE, 2u) &&
                   refused("{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8, \"tilesets\": [\n"
                           " {\"firstgid\": 1, \"tilecount\": 2, \"tiles\": [{\"id\": 0, \"animation\": [\n"
                           "  {\"tileid\": 2, \"duration\": 9}]}]}]}",
                           REDDO2D_RANGE, 3u),
               "a frame or an animated tile past the tiles of its tileset is past its bounds");
    check_that(refused(CHECK_FRAMES("0", "<frame tileid=\"0\" duration=\"-1\"/>"), REDDO2D_RANGE, 3u) &&
                   refused(CHECK_FRAMES("0", "<frame tileid=\"0\" duration=\"4000000000\"/>\n"
                                             "<frame tileid=\"1\" duration=\"4000000000\"/>"),
                           REDDO2D_RANGE, 4u) &&
                   refused(CHECK_FRAMES("0", "<frame tileid=\"0\" duration=\"long\"/>"), REDDO2D_NUMBER, 3u),
               "a duration below 0, no number, or whose sum passes 32 bits is refused at the line of its frame");
}

static void refusals_checked(void)
{
    check_that(refused("hello", REDDO2D_MARKUP, 0u), "a file that is not XML or JSON is no map");
    check_that(refused("{\"width\": }", REDDO2D_MARKUP, 1u), "a JSON name with no value is no map");
    check_that(refused("{\"layers\": [1, ]}", REDDO2D_MARKUP, 1u),
               "a JSON array with a comma before its close is no map");
    check_that(refused("<tileset/>", REDDO2D_MARKUP, 0u), "a file with no map element is no map");
    check_that(refused("<map orientation=\"oblique\" width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"/>",
                       REDDO2D_UNKNOWN, 1u),
               "an oblique map is refused");
    check_that(refused("<map orientation=\"staggered\" width=\"1\" height=\"1\" tilewidth=\"1\" tileheight=\"8\"/>",
                       REDDO2D_RANGE, 1u),
               "a staggered map whose tile is 1 pixel wide has a cell with no width, and it is refused");
    check_that(refused("<map orientation=\"hexagonal\" width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"\n"
                       " hexsidelength=\"4097\"/>",
                       REDDO2D_RANGE, 1u),
               "a side of a hexagon past 4096 pixels is past its bounds");
    check_that(refused("<map orientation=\"hexagonal\" width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"\n"
                       " hexsidelength=\"long\"/>",
                       REDDO2D_NUMBER, 1u),
               "a side of a hexagon that is no number is refused");
    check_that(
        refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\" infinite=\"1\"/>", REDDO2D_UNKNOWN, 1u),
        "an infinite map is refused");
    check_that(refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"0\"/>", REDDO2D_RANGE, 1u),
               "a tile with no height is past its bounds");
    check_that(refused("<map width=\"1\" height=\"1\" tilewidth=\"0\" tileheight=\"8\"/>", REDDO2D_RANGE, 1u),
               "a tile with no width is past its bounds");
    check_that(
        refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">\n<layer tintcolor=\"red\"/></map>",
                REDDO2D_NUMBER, 2u) &&
            refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">\n"
                    "<layer tintcolor=\"#ff80\"/></map>",
                    REDDO2D_NUMBER, 2u) &&
            refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">\n"
                    "<layer tintcolor=\"ffff8040\"/></map>",
                    REDDO2D_NUMBER, 2u),
        "a tint that is no color of 6 or 8 digits after a # is refused at its line");
    check_that(refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">\n<tileset firstgid=\"1\">\n"
                       "<tileoffset x=\"wide\"/></tileset></map>",
                       REDDO2D_NUMBER, 3u) &&
                   refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">\n<tileset firstgid=\"1\">\n"
                           "<tileoffset y=\"40000\"/></tileset></map>",
                           REDDO2D_RANGE, 3u),
               "an offset of the tiles that is no number, or past 32767 pixels, is refused at its line");
    check_that(refused("<map width=\"2\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">\n<layer>\n"
                       "<data encoding=\"csv\">1</data></layer></map>",
                       REDDO2D_RANGE, 3u),
               "data of another count of tiles is refused at its line");
    check_that(refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"><layer>"
                       "<data encoding=\"base64\">@@@@</data></layer></map>",
                       REDDO2D_NUMBER, 1u),
               "base64 that does not decode is refused");
    check_that(refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"><layer>"
                       "<data encoding=\"base64\" compression=\"lz4\">AAAAAA==</data></layer></map>",
                       REDDO2D_UNKNOWN, 1u),
               "a compression that Tiled does not write is refused");
    check_that(refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">\n<layer name=\""
                       "a.name.that.runs.past.the.bytes.of.a.chain.of.reddo2d.and.so.is.refused.here."
                       "a.name.that.runs.past.the.bytes.of.a.chain.of.reddo2d.and.so.is.refused.here."
                       "a.name.that.runs.past.the.bytes.of.a.chain.of.reddo2d.and.so.is.refused.here."
                       "a.name.that.runs.past.the.bytes.of.a.chain.of.reddo2d.and.so.is.refused.here."
                       "a.name.that.runs.past.the.bytes.of.a.chain.of.reddo2d.and.so.is.refused.here."
                       "a.name.that.runs.past.the.bytes.of.a.chain.of.reddo2d.and.so.is.refused.here."
                       "a.name.that.runs.past.the.bytes.of.a.chain.of.reddo2d.and.so.is.refused.here."
                       "a.name.that.runs.past.the.bytes.of.a.chain.of.reddo2d.and.so.is.refused.here\"/></map>",
                       REDDO2D_TEXT_LONG, 2u),
               "a name past the bytes of a chain is refused");
    check_that(refused("{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8,\n \"layers\": "
                       "[{\"type\": \"tilelayer\", \"data\": [1, 2]}]}",
                       REDDO2D_RANGE, 2u),
               "a TMJ layer of another count of tiles is refused at its line");
    unsigned int line = 0u;
    check_that(
        (read_of(&s_map, "<map width=\"2\" height=\"3\" tilewidth=\"16\" tileheight=\"8\"/>", &line) == REDDO2D_READ) &&
            (EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner, .line_out = &line) ==
             REDDO2D_READ) &&
            (s_map.tile_width == 16u) && (s_map.tile_height == 8u) && (s_map.tiles.width == REDDO2D_FIXED(16)) &&
            (s_map.tiles.height == REDDO2D_FIXED(8)),
        "a map with tiles of 16 by 8 reads");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    check_that(
        (read_of(&s_map,
                 "<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">\n"
                 "<tileset firstgid=\"1\" tilecount=\"4\"/>\n<layer><data encoding=\"csv\">9</data></layer></map>",
                 &line) == REDDO2D_READ) &&
            (EMBED_CALL(reddo2d_map.finished, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner, .line_out = &line) ==
             REDDO2D_READ) &&
            (line == 0u) && (s_map.gids[0] == 9u) && (s_map.bits[0] == 0u) &&
            (EMBED_CALL(reddo2d_map.tileset, Reddo2dMapCfg, .map_read = &s_map, .gid = 9u) == REDDO2D_NONE),
        "a map with a gid past its last tileset finishes, and the tile has no tileset and no flag");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
}

// a map of 1 by 1 whose object layer, at the line 2, has the attributes `keys`
#define CHECK_KEYS(keys)                                                                                               \
    "<map width=\"1\" height=\"1\" tilewidth=\"16\" tileheight=\"16\">\n <objectgroup " keys "/>\n</map>\n"

// whether the first layer of the map `text` has the opacity `opacity` and the offset `offset_x`, each in 16.16
static int layer_reads(const char *text, embed_i32 opacity, embed_i32 offset_x)
{
    unsigned int line = 0u;
    const int read = (read_of(&s_map, text, &line) == REDDO2D_READ) && (s_map.layers[0].opacity == opacity) &&
                     (s_map.layers[0].offset_x == offset_x);
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    return read;
}

// The opacity 0.5 is 32768 in 16.16, and the offset 10 is 655360. An opacity of 1 over 3 is 21845 at the nearest
static void numbers_checked(void)
{
    check_that(layer_reads(CHECK_KEYS("opacity=\"5e-01\" offsetx=\"1e1\""), 32768, 655360) &&
                   layer_reads(CHECK_KEYS("opacity=\"+.5\" offsetx=\"1.E+1\""), 32768, 655360),
               "a number with an exponent reads");
    check_that(layer_reads("{\"width\": 1e0, \"height\": 1, \"tilewidth\": 16, \"tileheight\": 1.6e1, \"layers\": [\n"
                           " {\"type\": \"objectgroup\", \"opacity\": 5E-01, \"offsetx\": 1e+1}]}",
                           32768, 655360),
               "a number of TMJ with an exponent reads");
    check_that(layer_reads(CHECK_KEYS("opacity=\"0.33333333333333333333333333333333333333333333333333"
                                      "333333333333333333333333333333\""),
                           21845, 0),
               "a number with 80 digits after its point reads");
    check_that(refused(CHECK_KEYS("opacity=\"1e\""), REDDO2D_NUMBER, 2u) &&
                   refused(CHECK_KEYS("opacity=\"\""), REDDO2D_NUMBER, 2u) &&
                   refused(CHECK_KEYS("opacity=\" 1\""), REDDO2D_NUMBER, 2u) &&
                   refused(CHECK_KEYS("opacity=\"1 \""), REDDO2D_NUMBER, 2u) &&
                   refused(CHECK_KEYS("opacity=\"0x1\""), REDDO2D_NUMBER, 2u) &&
                   refused(CHECK_KEYS("opacity=\"nan\""), REDDO2D_NUMBER, 2u),
               "an exponent with no digits, an empty value, a blank and a word are each no number");
    check_that(refused(CHECK_KEYS("offsetx=\"1e999\""), REDDO2D_RANGE, 2u) &&
                   refused(CHECK_KEYS("parallaxx=\"-1e999\""), REDDO2D_RANGE, 2u) &&
                   refused("<map width=\"1\" height=\"1\" tilewidth=\"8\" tileheight=\"8\"><group parallaxx=\"1e300\">"
                           "<group parallaxx=\"1e300\">\n<objectgroup parallaxx=\"0\"/></group></group></map>",
                           REDDO2D_RANGE, 2u),
               "a number past those of a double, and a product of parallaxes past them, are past their bounds");
    unsigned int line = 0u;
    check_that((read_of(&s_map,
                        "{\"width\": 2, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8,\n"
                        " \"layers\": [{\"type\": \"tilelayer\", \"data\": [2e1, 4294967295]}]}",
                        &line) == REDDO2D_READ) &&
                   (s_map.gids[0] == 20u) && (s_map.gids[1] == 0xffffffffu),
               "a gid of TMJ with an exponent reads, and so does the greatest gid with its flips");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
}

// the groups of the map of groups_checked, one in the other, and the bytes of its text
#define CHECK_GROUPS 100u
#define CHECK_GROUPS_BYTES 8192u

// Groups one in the other, each with an offset of 1. The last one has an object layer
static void groups_checked(void)
{
    static char text[CHECK_GROUPS_BYTES];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8, \"layers\": [");
    for (unsigned int group = 0u; group < CHECK_GROUPS; group += 1u)
    {
        mmgr_line_put(&line, "{\"type\": \"group\", \"offsetx\": 1, \"layers\": [\n");
    }
    mmgr_line_put(&line, "{\"type\": \"objectgroup\"}");
    for (unsigned int group = 0u; group < CHECK_GROUPS; group += 1u)
    {
        mmgr_line_put(&line, "], \"visible\": true}");
    }
    mmgr_line_put(&line, "]}");
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    unsigned int refusal = 0u;
    check_that((mmgr_line_finish(&line) != 0u) && (read_of(&s_map, text, &refusal) == REDDO2D_READ) &&
                   (s_map.layers_count == 1u) && (s_map.layers[0].offset_x == REDDO2D_FIXED(100)) &&
                   (s_map.layers[0].line == (CHECK_GROUPS + 1u)),
               "a TMJ map of 100 groups, one in the other, reads, and its layer takes the offset of each");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell of the groups goes back");
    check_that(refused("{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8, \"layers\": [\n"
                       " {\"type\": \"group\"}, {\"type\": \"group\", \"layers\": 1},\n"
                       " {\"type\": \"group\", \"layers\": []}, {\"type\": \"shape\"}]}",
                       REDDO2D_UNKNOWN, 3u) &&
                   (mmgr_owner_in_use(g_view_owner) == before),
               "a group with no layers holds none, and a layer of no type of Tiled is refused at its line");
}

// the three bytes of the mark that an editor can put before a text in UTF-8
#define CHECK_MARK "\xef\xbb\xbf"

// A map in TMX and in TMJ after the mark. The lines of a refusal are those of the text with no mark
static void marks_checked(void)
{
    check_that(layer_reads(CHECK_MARK CHECK_KEYS("opacity=\"0.5\" offsetx=\"10\""), 32768, 655360) &&
                   layer_reads(CHECK_MARK "\n{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8,\n"
                                          " \"layers\": [{\"type\": \"objectgroup\", \"opacity\": 0.5, "
                                          "\"offsetx\": 10}]}",
                               32768, 655360),
               "a TMX map and a TMJ map read after a byte order mark");
    check_that(refused(CHECK_MARK CHECK_KEYS("opacity=\"2\""), REDDO2D_RANGE, 2u) &&
                   refused(CHECK_MARK "{\"width\": 1, \"height\": 1, \"tilewidth\": 8, \"tileheight\": 8,\n"
                                      " \"layers\": [\n{\"type\": \"objectgroup\", \"opacity\": 2}]}",
                           REDDO2D_RANGE, 3u) &&
                   refused(CHECK_MARK "{\"width\": 1,\n \"height\": }", REDDO2D_MARKUP, 2u),
               "a refusal after a byte order mark has the line of the text with no mark");
    check_that(refused(CHECK_MARK, REDDO2D_MARKUP, 0u) && refused("\xef\xbb{}", REDDO2D_MARKUP, 0u) &&
                   refused(CHECK_MARK CHECK_MARK "{}", REDDO2D_MARKUP, 0u),
               "a file of the mark alone, a part of the mark and two marks are no map");
}

// The TMX and the TMJ of the first two checks, each cut at each of its lengths. A cut that takes the blanks of the end
// alone reads. The count of the cells in use stays
static void cuts_checked(void)
{
    static const char *const texts[2] = {s_tmx, s_tmj};
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        const unsigned int length = length_of(texts[at]);
        unsigned int refusals = 0u;
        unsigned int kept = 0u;
        for (unsigned int size = 0u; size < length; size += 1u)
        {
            unsigned int line = 0u;
            const unsigned int answer = EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = texts[at], .length = size,
                                                   .map = &s_map, .owner = g_view_owner, .line_out = &line);
            EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
            refusals += (answer != REDDO2D_READ) ? 1u : 0u;
            kept += (mmgr_owner_in_use(g_view_owner) == before) ? 1u : 0u;
        }
        check_that((refusals == (length - 1u)) && (kept == length),
                   "each cut of a map is a refusal but that of its last line end, and each cell goes back");
    }
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    tmx_checked();
    tmj_checked();
    base64_checked();
    orientations_checked();
    orders_checked();
    modes_checked();
    flags_checked();
    solids_checked();
    surfaces_checked();
    early_refused();
    surface_refused();
    tints_checked();
    offsets_checked();
    animations_checked();
    frames_refused();
    refusals_checked();
    numbers_checked();
    groups_checked();
    marks_checked();
    cuts_checked();
    return check_ended();
}
