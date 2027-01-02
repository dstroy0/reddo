// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_asset_text_test.c: the check of the files of other programs that go into a text of reddo and back
// (ui/reddo/reddo_asset_text.c). Each row is a small file of a program. Its import writes the text beside it, and the
// export of that text writes the file again into another folder
#include "../../../../../ui/reddo/reddo.h"
#include "../../check/check.h"
#include "platform/platform.h"

#define CHECK_BYTES 16384u

static char s_root[PATH_MAX_LEN];
static char s_said[CHECK_BYTES];
static VerbaLinea s_line;
static char s_file[CHECK_BYTES];

void reddo_said(const ReddoCfg *args)
{
    mmgr_line_put(&s_line, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    mmgr_line_put(&s_line, args->text);
    mmgr_line_ch(&s_line, '\n');
    return 1;
}

static embed_word length_of(const char *text)
{
    return EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_BYTES);
}

// the path `name` of the folder of the check
static const char *path_of(const char *name)
{
    static char s_path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(s_path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
    return s_path;
}

static void file_put(const char *name, const char *text)
{
    check_that(platform_file_written(path_of(name), text, length_of(text)), name);
}

// the file `name` into s_file with a zero after it: 1, or 0 where it is not there
static int file_got(const char *name)
{
    unsigned long long got = 0ULL;
    const int read = platform_file_read(path_of(name), s_file, CHECK_BYTES - 1u, &got);
    s_file[read ? got : 0ULL] = '\0';
    return read;
}

static int holds(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = CHECK_BYTES, .other = part,
                      .other_len = length_of(part)) != 0;
}

static int imported(const char *name)
{
    s_line = mmgr_line_over(s_said, EMBED_SIZEOF(s_said));
    const int answer = reddo_asset_imported(path_of(name));
    (void)mmgr_line_finish(&s_line);
    return answer;
}

static int exported(const char *name, const char *word, const char *version)
{
    char folder[PATH_MAX_LEN];
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = folder, .src = path_of("out"), .cap = PATH_MAX_LEN);
    s_line = mmgr_line_over(s_said, EMBED_SIZEOF(s_said));
    const int answer = reddo_asset_exported(path_of(name), folder, word, version);
    (void)mmgr_line_finish(&s_line);
    return answer;
}

// A file of a program, the text that its import gives, and the word of its export. `part` is a part of the text. The
// file comes back with the bytes of `back`, or with its own bytes for EMBED_NULL
typedef struct
{
    const char *file;
    const char *bytes;
    const char *text;
    const char *part;
    const char *word;
    const char *out;
    const char *back;
} AssetRow;

#define TMX_TILESET                                                                                                    \
    " <tileset firstgid=\"1\" name=\"walls\" tilewidth=\"16\" tileheight=\"16\" tilecount=\"4\" columns=\"2\">\n"      \
    "  <image source=\"walls.png\" width=\"32\" height=\"32\"/>\n"                                                     \
    " </tileset>\n"

static const AssetRow s_rows[] = {
    {"room.tmx",
     "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
     "<map version=\"1.10\" tiledversion=\"1.11.0\" orientation=\"orthogonal\" renderorder=\"right-down\" width=\"2\" "
     "height=\"2\" tilewidth=\"16\" tileheight=\"16\" infinite=\"0\" nextlayerid=\"3\" "
     "nextobjectid=\"2\">\n" TMX_TILESET " <layer id=\"1\" name=\"ground\" width=\"2\" height=\"2\">\n"
     "  <data encoding=\"csv\">\n1,2,\n3,0\n</data>\n </layer>\n"
     " <objectgroup id=\"2\" name=\"things\">\n"
     "  <object id=\"1\" name=\"door\" x=\"8\" y=\"8\" width=\"16\" height=\"16\"/>\n"
     " </objectgroup>\n</map>\n",
     "room.map", "ground", "tiled", "out/room.tmx", EMBED_NULL},
    {"walls.tsx",
     "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
     "<tileset version=\"1.10\" tiledversion=\"1.11.0\" name=\"walls\" tilewidth=\"16\" tileheight=\"16\" "
     "tilecount=\"4\" columns=\"2\">\n <image source=\"walls.png\" width=\"32\" height=\"32\"/>\n</tileset>\n",
     "walls.tileset", "walls.png", "tiled", "out/walls.tsx", EMBED_NULL},
    {"level.tmj",
     "{ \"height\":1,\n \"infinite\":false,\n \"layers\":[\n        {\n         \"data\":[1, 0],\n"
     "         \"height\":1,\n         \"id\":1,\n         \"name\":\"ground\",\n         \"opacity\":1,\n"
     "         \"type\":\"tilelayer\",\n         \"visible\":true,\n         \"width\":2,\n         \"x\":0,\n"
     "         \"y\":0\n        }],\n \"nextlayerid\":2,\n \"nextobjectid\":1,\n \"orientation\":\"orthogonal\",\n"
     " \"renderorder\":\"right-down\",\n \"tiledversion\":\"1.11.0\",\n \"tileheight\":16,\n \"tilesets\":[\n        "
     "{\n"
     "         \"firstgid\":1,\n         \"source\":\"walls.tsj\"\n        }],\n \"tilewidth\":16,\n "
     "\"type\":\"map\",\n"
     " \"version\":\"1.10\",\n \"width\":2\n}",
     "level.map", "ground", "tiled_json", "out/level.tmj", EMBED_NULL},
    {"pack.json",
     "{\"frames\":{\"idle.png\":{\"frame\":{\"x\":0,\"y\":0,\"w\":8,\"h\":8},\"rotated\":false,\"trimmed\":false,"
     "\"spriteSourceSize\":{\"x\":0,\"y\":0,\"w\":8,\"h\":8},\"sourceSize\":{\"w\":8,\"h\":8}}},"
     "\"meta\":{\"app\":\"maker\",\"version\":\"1.0\",\"image\":\"pack.png\",\"format\":\"RGBA8888\","
     "\"size\":{\"w\":16,\"h\":16},\"scale\":\"1\"}}",
     "pack.textureatlas", "idle.png", "texturepacker", "out/pack.json", EMBED_NULL},
    {"bird.xml",
     "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<TextureAtlas imagePath=\"bird.png\" width=\"16\" height=\"16\">\n"
     "    <SubTexture name=\"fly\" x=\"0\" y=\"0\" width=\"8\" height=\"8\"/>\n</TextureAtlas>\n",
     "bird.textureatlas", "fly", "starling", "out/bird.xml", EMBED_NULL},
    {"fish.plist",
     "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE plist PUBLIC \"-//Apple Computer//DTD PLIST 1.0//EN\" "
     "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n<plist version=\"1.0\">\n    <dict>\n"
     "        <key>frames</key>\n        <dict>\n            <key>swim.png</key>\n            <dict>\n"
     "                <key>frame</key>\n                <string>{{0,0},{8,8}}</string>\n"
     "                <key>offset</key>\n                <string>{0,0}</string>\n"
     "                <key>rotated</key>\n                <false/>\n"
     "                <key>sourceColorRect</key>\n                <string>{{0,0},{8,8}}</string>\n"
     "                <key>sourceSize</key>\n                <string>{8,8}</string>\n            </dict>\n"
     "        </dict>\n        <key>metadata</key>\n        <dict>\n            <key>format</key>\n"
     "            <integer>2</integer>\n            <key>size</key>\n            <string>{16,16}</string>\n"
     "            <key>textureFileName</key>\n            <string>fish.png</string>\n        </dict>\n"
     "    </dict>\n</plist>\n",
     "fish.textureatlas", "swim.png", "cocos", "out/fish.plist", EMBED_NULL},
    {"coin.pct", "PCT:1.0\nP:coin.png,RGBA8888,16,16,1\nF:coin\nspin|0|0,0,8,8\n", "coin.textureatlas", "spin",
     "phaser", "out/coin.pct", EMBED_NULL},
    {"small.fnt",
     "info face=\"A\" size=8\ncommon lineHeight=9 base=7 scaleW=16 scaleH=16 pages=1\npage id=0 file=\"small.png\"\n"
     "chars count=1\nchar id=65 x=0 y=0 width=4 height=4 xoffset=0 yoffset=0 xadvance=5 page=0 chnl=15\n",
     "small.font", "small.png", "bmfont", "out/small.fnt", EMBED_NULL},
    {"large.xml",
     "<?xml version=\"1.0\"?>\n<font>\n  <info face=\"A\" size=\"8\"/>\n  <common lineHeight=\"9\" base=\"7\"/>\n"
     "  <chars count=\"1\">\n    <char id=\"65\" x=\"0\" y=\"0\"/>\n  </chars>\n</font>\n",
     "large.font", "65", "bmfont", "out/large.fnt", EMBED_NULL},
    {"yard.tscn",
     "[gd_scene load_steps=2 format=3]\n\n[ext_resource type=\"Texture2D\" path=\"res://yard.png\" id=\"1\"]\n\n"
     "[node name=\"Yard\" type=\"Node2D\"]\n",
     "yard.scene", "Yard", "godot", "out/yard.tscn", EMBED_NULL},
    {"look.tres", "[gd_resource type=\"Theme\" format=3]\n\n[resource]\n", "look.resource", "Theme", "godot",
     "out/look.tres", EMBED_NULL},
    {"tree.atlas", "images {\n  image: \"/tree.png\"\n}\nmargin: 0\n", "tree.atlas.defold", "tree.png", "defold",
     "out/tree.atlas", EMBED_NULL},
    {"main.collection", "name: \"main\"\nscale_along_z: 0\n", "main.collection.defold", "main", "defold",
     "out/main.collection", EMBED_NULL},
    {"script.rpy", "label start:\n    \"Hello\"\n    return\n", "script.rpy.renpy", "start", "renpy", "out/script.rpy",
     EMBED_NULL},
    {"Map001.json",
     "{\n\"autoplayBgm\":false,\"displayName\":\"Yard\",\"encounterList\":[],\"height\":1,\"note\":\"\","
     "\"tilesetId\":1,\"width\":1,\n\"data\":[0,0,0,0,0,0],\n\"events\":[\nnull\n]\n}",
     "Map001.map", "Yard", "rpgmaker", "out/Map001.json", EMBED_NULL},
    {"Items.json", "[\nnull,\n{\"id\":1,\"name\":\"Potion\",\"note\":\"\",\"price\":50}\n]", "Items.asset", "Potion",
     "rpgmaker", "out/Items.json", EMBED_NULL},
    {"hero_ske.json",
     "{\"frameRate\":24,\"name\":\"hero\",\"version\":\"5.5\",\"compatibleVersion\":\"5.5\",\"armature\":[{\"type\":"
     "\"Armature\",\"frameRate\":24,\"name\":\"body\",\"bone\":[{\"name\":\"root\"}],\"slot\":[],\"skin\":[],"
     "\"animation\":[]}]}",
     "hero.armature", "root", "dragonbones", "out/hero_ske.json", EMBED_NULL},
    {"hero_tex.json",
     "{\"name\":\"hero\",\"imagePath\":\"hero_tex.png\",\"width\":16,\"height\":16,\"SubTexture\":[{\"name\":\"arm\","
     "\"x\":0,\"y\":0,\"width\":8,\"height\":8}]}",
     "hero.textureatlas", "arm", "dragonbones", "out/hero_tex.json", EMBED_NULL},
};

// The text of `row` with a comment before it, an empty line and a comment after it. It comes back from its file with
// the same bytes, or the export says that the file has no place for them
static void comments_checked(const AssetRow *row)
{
    static char s_own[CHECK_BYTES];
    char back[PATH_MAX_LEN];
    VerbaLinea path = mmgr_line_over(back, EMBED_SIZEOF(back));
    mmgr_line_put(&path, "out/");
    mmgr_line_put(&path, row->text);
    (void)mmgr_line_finish(&path);
    check_that(file_got(row->text), row->text);
    VerbaLinea line = mmgr_line_over(s_own, EMBED_SIZEOF(s_own));
    mmgr_line_put(&line, "; by hand -- \"with\" a | b | c \\\n\n");
    mmgr_line_put(&line, s_file);
    mmgr_line_put(&line, "\n; the last line\n");
    (void)mmgr_line_finish(&line);
    file_put(row->text, s_own);
    const int out = exported(row->text, row->word, EMBED_NULL);
    // these files have no comments, and neither has a list of RPG Maker
    const int bare = holds(row->word, "gamemaker") || holds(row->word, "aseprite") || holds(row->file, ".fnt") ||
                     holds(row->file, "Items.json");
    const int noted = holds(s_said, "have no place in the file");
    check_that(noted == bare, row->file);
    check_that(out, out ? "a text with comments goes out" : s_said);
    // an import leaves a text alone that is there and differs
    (void)platform_file_removed(path_of(back));
    const int in = noted || (imported(row->out) && file_got(back));
    check_that(in && (noted ||
                      (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_file, .other = s_own, .cap = CHECK_BYTES) != 0)),
               in ? row->text : s_said);
}

// each row in and out again. A row says the refusal where one comes
static void rows_checked(void)
{
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_rows) / EMBED_SIZEOF(s_rows[0])); at += 1u)
    {
        const AssetRow *const row = &s_rows[at];
        file_put(row->file, row->bytes);
        check_that(reddo_asset_is(path_of(row->file)) && reddo_asset_word(row->word), row->file);
        const int in = imported(row->file);
        check_that(in, in ? "its import" : s_said);
        check_that(file_got(row->text) && holds(s_file, row->part), row->text);
        const int out = exported(row->text, row->word, EMBED_NULL);
        check_that(out, out ? "its export" : s_said);
        const int got = file_got(row->out);
        check_that(got, row->out);
        check_text(s_file, length_of(s_file), (row->back != EMBED_NULL) ? row->back : row->bytes,
                   "the file comes back as it was");
        comments_checked(row);
    }
}

// a map of Tiled as the files of other programs, and one with the version of the program
static void others_checked(void)
{
    int out = exported("room.map", "gamemaker", EMBED_NULL);
    check_that(out && file_got("out/room.yy") && holds(s_file, "GMRoom") && holds(s_file, "ground"),
               out ? "a map of Tiled goes out as a room of GameMaker" : s_said);
    out = exported("room.map", "ldtk", EMBED_NULL);
    check_that(out && file_got("out/room.ldtk") && holds(s_file, "ground"), out ? "and as a project of LDtk" : s_said);
    out = exported("level.map", "tiled", EMBED_NULL);
    check_that(out && file_got("out/level.tmx") && holds(s_file, "<layer id=\"1\" name=\"ground\""),
               out ? "a text of the JSON of Tiled goes out as its XML" : s_said);
    check_that(!holds(s_file, "reddo.text"),
               "and the XML has no comment for the words that the JSON has in another way");
    check_that(!exported("room.map", "tiled", "0.0") && holds(s_said, "0.0"),
               "a version that the program does not have is refused by its name");
    check_that(!exported("coin.textureatlas", "phaser", "4") && holds(s_said, "phaser"),
               "and so is one for a program with no versions");
}

static void kept_checked(void)
{
    file_put("walls.tileset", "a text of a person\n");
    file_put("walls.tsx", "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<tileset version=\"1.10\" name=\"new\" "
                          "tilewidth=\"8\" tileheight=\"8\" tilecount=\"0\" columns=\"0\"/>\n");
    check_that(imported("walls.tsx"), s_said);
    check_that(file_got("walls.tileset") && holds(s_file, "a text of a person"),
               "a text that a person changed stays as it is");
}

static void refusals_checked(void)
{
    check_that(!imported("none.tmx") && holds(s_said, "none.tmx"), "a file that is not there is refused by its name");
    file_put("plain.json", "{\"a\":1}");
    check_that(!reddo_asset_is(path_of("plain.json")) && !imported("plain.json"),
               "a JSON file of no program here is refused");
    check_that(!reddo_asset_is(path_of("plain.none")) && !reddo_asset_word("none"), "and so are an end and a word");
    file_put("broken.tmx", "<map width=\"1\"\n");
    check_that(!imported("broken.tmx") && holds(s_said, "broken.tmx"), "a map that is cut is refused");
    check_that(!exported("none.map", "tiled", EMBED_NULL) && !exported("room.map", "none", EMBED_NULL),
               "an export of no text or of no program is refused");
    file_put("broken.map", "map width 1 :\n");
    check_that(!exported("broken.map", "tiled", EMBED_NULL) && holds(s_said, "broken.map"),
               "and so is one of a body with no end");
    check_that(reddo_asset_tiled_json("a.tmj") && reddo_asset_tiled_json("a.tsj") && !reddo_asset_tiled_json("a.tmx"),
               "the ends of the JSON of Tiled");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    check_folder("asset_text", s_root);
    rows_checked();
    others_checked();
    kept_checked();
    refusals_checked();
    return check_ended();
}
