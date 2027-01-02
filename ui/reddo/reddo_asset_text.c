// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_asset_text.c: the files of other programs that go into a text of reddo at the command line, and back.
//
// - `reddo import level.tmx` writes the map text `level.map` beside its file (map_text.h). A TSX gives a `.tileset`,
// and
//   a TX gives a `.template`. `reddo export level.map <folder> tiled` writes the file of Tiled into the folder.
// - A TMJ, a TSJ and a TJ of Tiled give the same texts, and so does a `.json` with a map in it. `tiled_json` is the
// word
//   of their export. The other words take such a text as the map text of its file (map_convert_tiled.c).
// - `reddo import hero.aseprite` writes the sprite text `hero.sprite` (sprite_text.h), and `reddo export hero.sprite
//   <folder> aseprite` writes the file of Aseprite.
// - A `.yy` file of GameMaker and a `.ldtk` file of LDtk give a text by what their root is (json_text.h). A room is a
//   `.map`, and `reddo export start.map <folder> gamemaker` writes its file.
// - A `_ske.json` and a `_tex.json` of DragonBones give an `.armature` and a `.textureatlas`, and `reddo export
//   hero.armature <folder> dragonbones` writes the file. The import gives the skeletons too (reddo_import_armature.c).
// - A `.json` of TexturePacker or of Aseprite with an atlas gives a `.textureatlas`, and `texturepacker` is the word of
//   its export. The import also gives the `.atlas` that a game plays from (atlas_convert.h).
// - A `.pct` of Phaser 4 gives a `.textureatlas` and the `.atlas` of a game. `phaser` is the word of its export
//   (line_text.h).
// - A `.fnt` of BMFont gives a `.font`, and so does a `.xml` with a bitmap font in it. `bmfont` is the word of its
//   export (font_text.h).
// - A `.tscn` of Godot gives a `.scene`, and a `.tres` gives a `.resource`. `godot` is the word of their export
//   (godot_text.h). Their animations also give the `.atlas` of a game.
// - An `.atlas`, a `.collection` and the other files of the editor of Defold keep their end and take `.defold` after
//   it, as `hero.atlas.defold` (defold_text.h). `defold` is the word of their export. An atlas and a tile source also
//   give the `.game.atlas` of a game.
//
// An import goes through the record `<file>.import` beside its file (import_record.h). Thus a text that a person
// changed stays, and the new one goes beside it. The record has the whole name of the file, as a map and a tileset can
// have one name with two ends
#include "../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../includes/reddo/reddo2d/defold_text.h"
#include "../../includes/reddo/reddo2d/font_text.h"
#include "../../includes/reddo/reddo2d/godot_text.h"
#include "../../includes/reddo/reddo2d/image_file.h"
#include "../../includes/reddo/reddo2d/image_keyed.h"
#include "../../includes/reddo/reddo2d/import_record.h"
#include "../../includes/reddo/reddo2d/json_text.h"
#include "../../includes/reddo/reddo2d/lcf_text.h"
#include "../../includes/reddo/reddo2d/line_text.h"
#include "../../includes/reddo/reddo2d/map_convert.h"
#include "../../includes/reddo/reddo2d/map_json.h"
#include "../../includes/reddo/reddo2d/map_level.h"
#include "../../includes/reddo/reddo2d/map_project.h"
#include "../../includes/reddo/reddo2d/map_room.h"
#include "../../includes/reddo/reddo2d/map_text.h"
#include "../../includes/reddo/reddo2d/renpy_text.h"
#include "../../includes/reddo/reddo2d/ruby_text.h"
#include "../../includes/reddo/reddo2d/sprite_text.h"
#include "../../includes/reddo/reddo2d/text_kept.h"
#include "base/system_calls/command_line_base_calls.h"
#include "reddo.h"
#include "reddo_started.h"
#include "text/messages/messages.h"

// the ends of the names of a program at most
#define ASSET_ENDS 24u

// What an import or an export takes: the bytes of a file or of a text, its output and its notes. `root` is the place of
// its root among the ends of the program. `line` is the line or the byte of a refusal. `path` is the path of the text
// of an export. `version` is the version of the program that the file is for, EMBED_NULL for the form of the text.
// `keeps` is 1 for an export of a text that a person has, whose file then keeps the comments and the blanks of it
typedef struct
{
    const char *path;
    const char *version;
    const char *bytes;
    unsigned int length;
    PlatformText *text;
    // the line that the output goes through in place of `text`, for a program with `gives`
    VerbaLinea *out;
    PlatformText *notes;
    unsigned int root;
    unsigned int line;
    int keeps;
} AssetTrip;

// a conversion of the text of an atlas into the atlas of a game
typedef unsigned int (*AssetConverted)(const Reddo2dAtlasConvertCfg *args);

// The files of a program. `word` is its word for an export and in a record. `ends` has the ends of its files, and
// `texts` has the end of the text for each of them. Then come its import and its export. Last
// is the conversion of its atlases, none for a program with no such text
typedef struct
{
    const char *word;
    const char *ends[ASSET_ENDS];
    const char *texts[ASSET_ENDS];
    unsigned int (*imported)(AssetTrip *trip);
    unsigned int (*exported)(AssetTrip *trip);
    AssetConverted converted;
    // what begins a comment of a file, whose lines then keep the bytes of its text (text_kept.h). It is empty for a
    // format with no comments, and EMBED_NULL for one whose export has a place of its own for them
    const char *mark;
    // Whether the other way of a trip gives a file again. Its output can then go through a line. EMBED_NULL is for a
    // program whose output is a text in memory
    int (*gives)(const AssetTrip *trip, const char *file, unsigned int length, int imports);
} AssetProgram;

static unsigned int asset_map_imported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_map_text.imported, Reddo2dMapTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .out = trip->out, .notes_out = trip->notes, .owner = g_reddo_owner,
                      .line_out = &trip->line);
}

static unsigned int asset_map_exported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_map_text.exported, Reddo2dMapTextCfg, .text = trip->bytes, .length = trip->length,
                      .keeps = trip->keeps, .version = trip->version, .text_out = trip->text, .out = trip->out,
                      .notes_out = trip->notes, .owner = g_reddo_owner, .root_out = &trip->root,
                      .line_out = &trip->line);
}

// whether the export of the text of `trip` gives the `length` bytes at `file`, or its import with `imports`
static int asset_map_gives(const AssetTrip *trip, const char *file, unsigned int length, int imports)
{
    const Reddo2dMapTextCfg own = {
        .text = trip->bytes, .length = trip->length, .file = file, .file_length = length, .owner = g_reddo_owner};
    return imports ? reddo2d_map_text.import_gives(&own) : reddo2d_map_text.export_gives(&own);
}

static unsigned int asset_sprite_imported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_sprite_text.imported, Reddo2dSpriteTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                      .line_out = &trip->line);
}

static unsigned int asset_sprite_exported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_sprite_text.exported, Reddo2dSpriteTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .owner = g_reddo_owner, .line_out = &trip->line);
}

// the trip `trip` as a cfg of the text of a JSON file of the program `program`
static Reddo2dJsonTextCfg asset_json(AssetTrip *trip, unsigned int program)
{
    return (Reddo2dJsonTextCfg){.text = trip->bytes,
                                .length = trip->length,
                                .program = program,
                                .keeps = trip->keeps,
                                .text_out = trip->text,
                                .notes_out = trip->notes,
                                .owner = g_reddo_owner,
                                .root_out = &trip->root,
                                .line_out = &trip->line};
}

static unsigned int asset_gamemaker_imported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_GAMEMAKER);
    return reddo2d_json_text.imported(&json);
}

static unsigned int asset_gamemaker_exported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_GAMEMAKER);
    return reddo2d_json_text.exported(&json);
}

static unsigned int asset_ldtk_imported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_LDTK);
    return reddo2d_json_text.imported(&json);
}

static unsigned int asset_ldtk_exported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_LDTK);
    return reddo2d_json_text.exported(&json);
}

static unsigned int asset_dragonbones_imported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_DRAGONBONES);
    return reddo2d_json_text.imported(&json);
}

static unsigned int asset_dragonbones_exported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_DRAGONBONES);
    return reddo2d_json_text.exported(&json);
}

static unsigned int asset_tiled_json_imported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_TILED);
    return reddo2d_json_text.imported(&json);
}

// the JSON file of Tiled of a text of one, or of the map text of an XML file
static unsigned int asset_tiled_json_exported(AssetTrip *trip)
{
    if (!EMBED_CALL(reddo2d_map_convert.is, Reddo2dMapConvertCfg, .text = trip->bytes, .length = trip->length))
    {
        return EMBED_CALL(reddo2d_map_json.put, Reddo2dMapJsonCfg, .text = trip->bytes, .length = trip->length,
                          .version = trip->version, .text_out = trip->text, .notes_out = trip->notes,
                          .owner = g_reddo_owner, .root_out = &trip->root, .line_out = &trip->line);
    }
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_TILED);
    return reddo2d_json_text.exported(&json);
}

static unsigned int asset_texturepacker_imported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_TEXTUREPACKER);
    return reddo2d_json_text.imported(&json);
}

static unsigned int asset_texturepacker_exported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_TEXTUREPACKER);
    return reddo2d_json_text.exported(&json);
}

static unsigned int asset_cocos_imported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_COCOS);
    const unsigned int answer = reddo2d_json_text.imported(&json);
    // many programs have property lists, and one with no `frames` is no atlas
    return ((answer == REDDO2D_READ) && (trip->root != REDDO2D_JSON_ATLAS)) ? REDDO2D_UNKNOWN : answer;
}

static unsigned int asset_cocos_exported(AssetTrip *trip)
{
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_COCOS);
    return reddo2d_json_text.exported(&json);
}

static unsigned int asset_starling_imported(AssetTrip *trip)
{
    trip->root = REDDO2D_JSON_ATLAS;
    return EMBED_CALL(reddo2d_map_text.imported, Reddo2dMapTextCfg, .text = trip->bytes, .length = trip->length,
                      .program = REDDO2D_MAP_TEXT_STARLING, .text_out = trip->text, .notes_out = trip->notes,
                      .owner = g_reddo_owner, .line_out = &trip->line);
}

static unsigned int asset_starling_exported(AssetTrip *trip)
{
    trip->root = REDDO2D_JSON_ATLAS;
    return EMBED_CALL(reddo2d_map_text.exported, Reddo2dMapTextCfg, .text = trip->bytes, .length = trip->length,
                      .keeps = trip->keeps, .program = REDDO2D_MAP_TEXT_STARLING, .text_out = trip->text,
                      .notes_out = trip->notes, .owner = g_reddo_owner, .line_out = &trip->line);
}

static unsigned int asset_font_imported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_font_text.imported, Reddo2dFontTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                      .line_out = &trip->line);
}

static unsigned int asset_font_exported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_font_text.exported, Reddo2dFontTextCfg, .text = trip->bytes, .length = trip->length,
                      .keeps = trip->keeps, .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                      .line_out = &trip->line);
}

// The ends of the files of RPG Maker with JSON. Those with the Marshal format of Ruby come after them, and then those
// of RPG Maker 2000
#define ASSET_RPGMAKER_JSON 7u
#define ASSET_RPGMAKER_RUBY 10u

static unsigned int asset_rpgmaker_imported(AssetTrip *trip)
{
    if (trip->root >= ASSET_RPGMAKER_RUBY)
    {
        return EMBED_CALL(reddo2d_lcf_text.imported, Reddo2dLcfTextCfg, .text = trip->bytes, .length = trip->length,
                          .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                          .line_out = &trip->line);
    }
    if (trip->root >= ASSET_RPGMAKER_JSON)
    {
        return EMBED_CALL(reddo2d_ruby_text.imported, Reddo2dRubyTextCfg, .text = trip->bytes, .length = trip->length,
                          .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                          .line_out = &trip->line);
    }
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_RPGMAKER);
    return reddo2d_json_text.imported(&json);
}

// The place among the ends of the program `word` of the end of the text of `trip`, ASSET_ENDS for a text of another end
static unsigned int asset_text_end(const AssetTrip *trip, const char *word);

static unsigned int asset_rpgmaker_exported(AssetTrip *trip)
{
    const unsigned int end = asset_text_end(trip, "rpgmaker");
    if ((end >= ASSET_RPGMAKER_RUBY) && (end < ASSET_ENDS))
    {
        trip->root = end;
        return EMBED_CALL(reddo2d_lcf_text.exported, Reddo2dLcfTextCfg, .text = trip->bytes, .length = trip->length,
                          .text_out = trip->text, .owner = g_reddo_owner, .line_out = &trip->line);
    }
    if ((end >= ASSET_RPGMAKER_JSON) && (end < ASSET_ENDS))
    {
        trip->root = end;
        return EMBED_CALL(reddo2d_ruby_text.exported, Reddo2dRubyTextCfg, .text = trip->bytes, .length = trip->length,
                          .text_out = trip->text, .owner = g_reddo_owner, .line_out = &trip->line);
    }
    const Reddo2dJsonTextCfg json = asset_json(trip, REDDO2D_JSON_RPGMAKER);
    return reddo2d_json_text.exported(&json);
}

static unsigned int asset_renpy_imported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_renpy_text.imported, Reddo2dRenpyTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                      .line_out = &trip->line);
}

static unsigned int asset_renpy_exported(AssetTrip *trip)
{
    trip->root = asset_text_end(trip, "renpy");
    return EMBED_CALL(reddo2d_renpy_text.exported, Reddo2dRenpyTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .owner = g_reddo_owner, .line_out = &trip->line);
}

static unsigned int asset_phaser_imported(AssetTrip *trip)
{
    trip->root = REDDO2D_JSON_ATLAS;
    return EMBED_CALL(reddo2d_line_text.imported, Reddo2dLineTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                      .line_out = &trip->line);
}

static unsigned int asset_phaser_exported(AssetTrip *trip)
{
    trip->root = REDDO2D_JSON_ATLAS;
    return EMBED_CALL(reddo2d_line_text.exported, Reddo2dLineTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .owner = g_reddo_owner, .line_out = &trip->line);
}

static unsigned int asset_godot_imported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_godot_text.imported, Reddo2dGodotTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner, .root_out = &trip->root,
                      .line_out = &trip->line);
}

static unsigned int asset_godot_exported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_godot_text.exported, Reddo2dGodotTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .owner = g_reddo_owner, .root_out = &trip->root, .line_out = &trip->line);
}

static unsigned int asset_defold_imported(AssetTrip *trip)
{
    return EMBED_CALL(reddo2d_defold_text.imported, Reddo2dDefoldTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .notes_out = trip->notes, .owner = g_reddo_owner,
                      .line_out = &trip->line);
}

static unsigned int asset_defold_exported(AssetTrip *trip);

static const AssetProgram s_programs[] = {
    {"tiled",
     {".tmx", ".tsx", ".tx"},
     {".map", ".tileset", ".template"},
     asset_map_imported,
     asset_map_exported,
     .gives = asset_map_gives},
    {"aseprite",
     {".aseprite", ".ase"},
     {".sprite", ".sprite"},
     asset_sprite_imported,
     asset_sprite_exported,
     .mark = ""},
    {"gamemaker",
     {".yy", ".yy", ".yy", ".yy", ".yy", ".yy", ".yy"},
     {".map", ".tileset", ".sprite", ".level", ".asset", ".asset", ".asset"},
     asset_gamemaker_imported,
     asset_gamemaker_exported},
    {"ldtk",
     {".ldtk", EMBED_NULL, EMBED_NULL, ".ldtkl"},
     {".map", ".tileset", ".sprite", ".level", ".asset", ".asset", ".asset"},
     asset_ldtk_imported,
     asset_ldtk_exported},
    {"dragonbones",
     {EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, "_ske.json", "_tex.json"},
     {".asset", ".asset", ".asset", ".asset", ".armature", ".textureatlas", ".asset"},
     asset_dragonbones_imported,
     asset_dragonbones_exported},
    {"tiled_json",
     {".tmj", ".tsj", EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, ".tj"},
     {".map", ".tileset", ".asset", ".asset", ".asset", ".asset", ".template"},
     asset_tiled_json_imported,
     asset_tiled_json_exported},
    {"texturepacker",
     {EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, ".json"},
     {".asset", ".asset", ".asset", ".asset", ".asset", ".textureatlas", ".asset"},
     asset_texturepacker_imported,
     asset_texturepacker_exported,
     reddo2d_atlas_converted},
    {"starling",
     {EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, ".xml"},
     {".asset", ".asset", ".asset", ".asset", ".asset", ".textureatlas", ".asset"},
     asset_starling_imported,
     asset_starling_exported,
     reddo2d_atlas_xml_converted},
    {"cocos",
     {EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, ".plist"},
     {".asset", ".asset", ".asset", ".asset", ".asset", ".textureatlas", ".asset"},
     asset_cocos_imported,
     asset_cocos_exported,
     reddo2d_atlas_plist_converted},
    {"phaser",
     {EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, ".pct"},
     {".asset", ".asset", ".asset", ".asset", ".asset", ".textureatlas", ".asset"},
     asset_phaser_imported,
     asset_phaser_exported,
     reddo2d_atlas_pct_converted,
     ";"},
    {"rpgmaker",
     {".json", EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, EMBED_NULL, ".json", ".rxdata", ".rvdata", ".rvdata2",
      ".lmu", ".ldb", ".lmt"},
     {".map", ".asset", ".asset", ".asset", ".asset", ".asset", ".asset", ".rxdata.ruby", ".rvdata.ruby",
      ".rvdata2.ruby", ".lmu.lcf", ".ldb.lcf", ".lmt.lcf"},
     asset_rpgmaker_imported,
     asset_rpgmaker_exported,
     reddo2d_map_rpgmaker_converted,
     ""},
    {"renpy",
     {".rpy", ".rpym"},
     {".rpy.renpy", ".rpym.renpy"},
     asset_renpy_imported,
     asset_renpy_exported,
     reddo2d_atlas_renpy_converted,
     "#"},
    {"bmfont", {".fnt"}, {".font"}, asset_font_imported, asset_font_exported, .mark = ""},
    {"godot",
     {".tscn", ".tres"},
     {".scene", ".resource"},
     asset_godot_imported,
     asset_godot_exported,
     reddo2d_atlas_godot_converted,
     ";"},
    {"defold",
     {".atlas",
      ".camera",
      ".collection",
      ".collectionfactory",
      ".collectionproxy",
      ".collisionobject",
      ".display_profiles",
      ".factory",
      ".font",
      ".gamepads",
      ".go",
      ".gui",
      ".input_binding",
      ".label",
      ".material",
      ".model",
      ".particlefx",
      ".render",
      ".sound",
      ".sprite",
      ".texture_profiles",
      ".tilegrid",
      ".tilemap",
      ".tilesource"},
     {".atlas.defold",
      ".camera.defold",
      ".collection.defold",
      ".collectionfactory.defold",
      ".collectionproxy.defold",
      ".collisionobject.defold",
      ".display_profiles.defold",
      ".factory.defold",
      ".font.defold",
      ".gamepads.defold",
      ".go.defold",
      ".gui.defold",
      ".input_binding.defold",
      ".label.defold",
      ".material.defold",
      ".model.defold",
      ".particlefx.defold",
      ".render.defold",
      ".sound.defold",
      ".sprite.defold",
      ".texture_profiles.defold",
      ".tilegrid.defold",
      ".tilemap.defold",
      ".tilesource.defold"},
     asset_defold_imported,
     asset_defold_exported,
     reddo2d_atlas_defold_converted,
     "#"}};
#define ASSET_PROGRAMS (EMBED_SIZEOF(s_programs) / EMBED_SIZEOF(s_programs[0]))

// the program of the word `word` of an export, EMBED_NULL for none
static const AssetProgram *asset_program_named(const char *word)
{
    const AssetProgram *found = EMBED_NULL;
    for (unsigned int at = 0u; at < ASSET_PROGRAMS; at += 1u)
    {
        found = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = s_programs[at].word, .cap = PATH_MAX_LEN)
                    ? &s_programs[at]
                    : found;
    }
    return found;
}

// The program of the file at `path`, whose end is `.json`, by what is in the file. Many programs have that end, and
// EMBED_NULL is for a file of none here. `end` takes the place of its end among those of the program
static const AssetProgram *asset_json_program(const char *path, unsigned int *end)
{
    static const char *const s_marks[] = {"\"tilewidth\"", "\"layers\"",        "\"skeleton\"", "\"frames\"",
                                          "\"meta\"",      "\"encounterList\"", "\"gameTitle\""};
    int has[EMBED_SIZEOF(s_marks) / EMBED_SIZEOF(s_marks[0])] = {0};
    const char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    if (reddo_asset_read(path, &bytes, &size) != REDDO2D_READ)
    {
        return EMBED_NULL;
    }
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_marks) / EMBED_SIZEOF(s_marks[0])); at += 1u)
    {
        const embed_word length =
            EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_marks[at], .cap = REDDO2D_CHAIN_BYTES);
        // the file is below REDDO2D_FILE_BYTES
        has[at] = EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = bytes, .cap = (embed_word)size, .other = s_marks[at],
                             .other_len = length, .other_cap = length) != 0;
    }
    // a list of RPG Maker has no thing at the place 0
    const embed_word from =
        EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = bytes, .cap = (embed_word)size, .other = " \t\r\n[");
    const int listed = (from != 0u) && (((embed_word)size - from) >= 4u) &&
                       (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes + from, .other = "null", .bytes = 4u) == 0);
    reddo_asset_read_ended(bytes, size);
    if (listed || has[5] || has[6])
    {
        *end = has[5] ? REDDO2D_JSON_MAP : REDDO2D_JSON_ASSET;
        return asset_program_named("rpgmaker");
    }
    const int tiled = has[0] && !has[2];
    const int atlas = !has[0] && !has[2] && has[3] && has[4];
    *end = tiled ? (has[1] ? REDDO2D_JSON_MAP : REDDO2D_JSON_TILESET) : (atlas ? REDDO2D_JSON_ATLAS : *end);
    return tiled ? asset_program_named("tiled_json") : (atlas ? asset_program_named("texturepacker") : EMBED_NULL);
}

// The program of the file at `path`, whose end is `.xml`. A file with the element `font` is a bitmap font, and each
// other file is an atlas of Starling. `end` takes the place of the text of a font
static const AssetProgram *asset_xml_program(const char *path, unsigned int *end)
{
    static const char s_font[] = "<font>";
    const char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    int font = 0;
    if (reddo_asset_read(path, &bytes, &size) == REDDO2D_READ)
    {
        // the file is below REDDO2D_FILE_BYTES
        font = EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = bytes, .cap = (embed_word)size, .other = s_font,
                          .other_len = EMBED_SIZEOF(s_font) - 1u, .other_cap = EMBED_SIZEOF(s_font) - 1u) != 0;
        reddo_asset_read_ended(bytes, size);
    }
    *end = font ? 0u : *end;
    return asset_program_named(font ? "bmfont" : "starling");
}

int reddo_asset_sprite_is(const char *path)
{
    static const char s_blanks[] = " \t\r\n";
    const char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    int is = 0;
    if (reddo_path_ends(path, ".sprite") && (reddo_asset_read(path, &bytes, &size) == REDDO2D_READ))
    {
        // the file is below REDDO2D_FILE_BYTES, which a size holds
        const embed_word length = (embed_word)size;
        embed_word at = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = bytes, .cap = length, .other = s_blanks);
        at +=
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = bytes + at, .cap = length - at, .other = " \t\r\n:{;");
        at += EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = bytes + at, .cap = length - at, .other = s_blanks);
        is = (at < length) && ((bytes[at] == ':') || (bytes[at] == '{'));
        reddo_asset_read_ended(bytes, size);
    }
    return is;
}

// The program whose files have the end of the path `path`, with the place of that end into `end`. EMBED_NULL is none
static const AssetProgram *asset_program_found(const char *path, unsigned int *end)
{
    static const char s_json[] = ".json";
    const AssetProgram *found = EMBED_NULL;
    for (unsigned int at = 0u; at < (ASSET_PROGRAMS * ASSET_ENDS); at += 1u)
    {
        const AssetProgram *const program = &s_programs[at / ASSET_ENDS];
        const char *const own = program->ends[at % ASSET_ENDS];
        // the end `.json` alone does not tell the program
        const int is = (own != EMBED_NULL) && reddo_path_ends(path, own) &&
                       !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own, .other = s_json, .cap = PATH_MAX_LEN);
        found = is ? program : found;
        *end = is ? (at % ASSET_ENDS) : *end;
    }
    // a sprite text of reddo has the end of a sprite of Defold
    found = (reddo_path_ends(path, ".sprite") && !reddo_asset_sprite_is(path)) ? EMBED_NULL : found;
    // the ends `.json` and `.xml` are those of more than one program
    found = reddo_path_ends(path, ".xml") ? asset_xml_program(path, end) : found;
    return ((found == EMBED_NULL) && reddo_path_ends(path, s_json)) ? asset_json_program(path, end) : found;
}

static unsigned int asset_text_end(const AssetTrip *trip, const char *word)
{
    const AssetProgram *const program = asset_program_named(word);
    unsigned int found = ASSET_ENDS;
    for (unsigned int at = 0u; (trip->path != EMBED_NULL) && (at < ASSET_ENDS); at += 1u)
    {
        const char *const end = program->texts[at];
        found = ((end != EMBED_NULL) && reddo_path_ends(trip->path, end)) ? at : found;
    }
    return found;
}

// the end of the file comes from that of its text, as each file of Defold has one form
static unsigned int asset_defold_exported(AssetTrip *trip)
{
    trip->root = asset_text_end(trip, "defold");
    return EMBED_CALL(reddo2d_defold_text.exported, Reddo2dDefoldTextCfg, .text = trip->bytes, .length = trip->length,
                      .text_out = trip->text, .owner = g_reddo_owner, .line_out = &trip->line);
}

// What the two calls of the keeper take: the program of a text, and the trip that the text makes
typedef struct
{
    const AssetProgram *program;
    AssetTrip *trip;
} AssetKept;

// the text of the file `file` of the program of `args`. The trip gets what its root is where the notes go too
static unsigned int asset_kept_imported(const void *args, StatementWord file, PlatformText *text, PlatformText *notes)
{
    const AssetKept *const kept = (const AssetKept *)args;
    AssetTrip own = *kept->trip;
    own.bytes = file.text;
    own.length = file.length;
    own.text = text;
    own.notes = notes;
    const unsigned int answer = kept->program->imported(&own);
    kept->trip->root = (notes != EMBED_NULL) ? own.root : kept->trip->root;
    return answer;
}

// the file of the text `text` of the program of `args`, with no bytes that it keeps
static unsigned int asset_kept_exported(const void *args, StatementWord text, PlatformText *file)
{
    const AssetKept *const kept = (const AssetKept *)args;
    AssetTrip own = *kept->trip;
    own.bytes = text.text;
    own.length = text.length;
    own.text = file;
    own.notes = EMBED_NULL;
    // the end of the text tells the form of the file, and the import has the path of no text
    own.path = (own.path != EMBED_NULL) ? own.path : kept->program->texts[own.root];
    return kept->program->exported(&own);
}

// The file of `trip` by its program, with the bytes of its text that the file has no place for. The answer is that of
// the export
static unsigned int asset_exported(const AssetProgram *program, AssetTrip *trip)
{
    const unsigned int answer = program->exported(trip);
    const int listed = (program->exported == asset_rpgmaker_exported) && (trip->root < ASSET_RPGMAKER_JSON);
    if ((answer != REDDO2D_READ) || !trip->keeps || listed || (program->mark == EMBED_NULL))
    {
        return answer;
    }
    const AssetKept kept = {program, trip};
    const Reddo2dKeptWay way = {&kept, g_reddo_owner, asset_kept_imported, asset_kept_exported};
    return EMBED_CALL(reddo2d_text_kept.put, Reddo2dTextKeptCfg, .way = &way, .text = trip->bytes,
                      .length = trip->length, .mark = program->mark, .text_out = trip->text, .notes_out = trip->notes);
}

// The text of `trip` by its program, with the bytes that its file keeps. The answer is that of the import
static unsigned int asset_imported(const AssetProgram *program, AssetTrip *trip)
{
    const AssetKept kept = {program, trip};
    const Reddo2dKeptWay way = {&kept, g_reddo_owner, asset_kept_imported, asset_kept_exported};
    int taken = 0;
    const unsigned int answer = ((program->mark != EMBED_NULL) && (program->mark[0] != '\0'))
                                    ? EMBED_CALL(reddo2d_text_kept.taken, Reddo2dTextKeptCfg, .way = &way,
                                                 .text = trip->bytes, .length = trip->length, .mark = program->mark,
                                                 .text_out = trip->text, .notes_out = trip->notes, .taken_out = &taken)
                                    : REDDO2D_READ;
    return taken ? answer : program->imported(trip);
}

// The output of `trip` by its program through the shadow `shadow`, with the import for `imports`. The answer is 1 where
// the other way then gives each byte of the trip again. Else the shadow has no bytes. The caller then takes the way
// with a text in memory, which keeps what the output has no place for
static int asset_shadowed(const AssetProgram *program, AssetTrip *trip, ReddoShadow *shadow, int imports)
{
    *shadow = (ReddoShadow){.file = EMBED_NULL};
    AssetTrip own = *trip;
    own.text = EMBED_NULL;
    own.out = (program->gives != EMBED_NULL) ? reddo_shadow_begun(shadow) : EMBED_NULL;
    int whole =
        (own.out != EMBED_NULL) && ((imports ? program->imported(&own) : program->exported(&own)) == REDDO2D_READ);
    whole = whole && reddo_shadow_read(shadow);
    if (whole && (imports || trip->keeps))
    {
        // a file that reads is below REDDO2D_FILE_BYTES
        const AssetTrip made = {.bytes = shadow->bytes, .length = (unsigned int)shadow->size};
        whole = program->gives(&made, trip->bytes, trip->length, !imports);
    }
    if (whole)
    {
        *trip = own;
        return 1;
    }
    reddo_shadow_ended(shadow);
    platform_text_reset(trip->notes);
    return 0;
}

int reddo_asset_is(const char *path)
{
    unsigned int end = 0u;
    return asset_program_found(path, &end) != EMBED_NULL;
}

int reddo_asset_word(const char *word)
{
    return asset_program_named(word) != EMBED_NULL;
}

unsigned int reddo_asset_read(const char *path, const char **bytes, unsigned long long *size)
{
    *bytes = EMBED_NULL;
    if (!platform_file_size(path, size))
    {
        return REDDO2D_UNREAD;
    }
    if (*size >= REDDO2D_FILE_BYTES)
    {
        return REDDO2D_TOO_LARGE;
    }
    *bytes = (const char *)platform_file_mapped(path, size);
    return (*bytes != EMBED_NULL) ? REDDO2D_READ : REDDO2D_UNREAD;
}

void reddo_asset_read_ended(const char *bytes, unsigned long long size)
{
    platform_file_unmapped((const unsigned char *)bytes, size);
}

void reddo_asset_notes_said(const char *path, PlatformText *notes)
{
    const char *const text = platform_text_bytes(notes);
    // the notes are below REDDO2D_FILE_BYTES, which a size holds
    const embed_word size = (text != EMBED_NULL) ? (embed_word)platform_text_size(notes) : 0u;
    embed_word at = 0u;
    while (at < size)
    {
        const embed_word length =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text + at, .cap = size - at, .other = "\n");
        const embed_word digits =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text + at, .cap = length, .other = ":");
        const int lined = (digits != 1u) || (text[at] != '0');
        char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
        VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
        mmgr_line_put(&line, path);
        mmgr_line_put(&line, lined ? ":" : "");
        (void)mmgr_line_put_n(&line, text + at, lined ? digits : 0u);
        mmgr_line_put(&line, ": ");
        mmgr_line_put(&line, command_line_message("import.note"));
        // the rest of the note begins at its colon
        (void)mmgr_line_put_n(&line, text + at + digits, length - digits);
        mmgr_line_ch(&line, '\n');
        (void)mmgr_line_finish(&line);
        EMBED_CALL(reddo_said, ReddoCfg, .text = said);
        at += length + 1u;
    }
}

int reddo_asset_path_cut(const char *path, char *folder, char *name)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = PATH_MAX_LEN);
    const char *const slash = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path, .cap = length, .byte = '/');
    const char *const back = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path, .cap = length, .byte = '\\');
    // the later one of the two marks of a folder
    const char *const last = ((slash == EMBED_NULL) || ((back != EMBED_NULL) && (back > slash))) ? back : slash;
    const char *const own = (last != EMBED_NULL) ? (last + 1) : path;
    VerbaLinea line = mmgr_line_over(folder, PATH_MAX_LEN);
    // the mark of the root of a tree stays with its folder
    (void)mmgr_line_put_n(&line, path, (embed_word)(own - path));
    mmgr_line_put(&line, (last == EMBED_NULL) ? "." : "");
    const int fits = mmgr_line_finish(&line) != 0u;
    return EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = name, .src = own, .cap = REDDO2D_CHAIN_BYTES) && fits;
}

// The name `name` with the end `end` in place of its end `own`, into `out` of PATH_MAX_LEN bytes. With EMBED_NULL for
// `own` that is the end after its last point. 1, or 0 past its bound
static int asset_name_ended(const char *name, const char *own, const char *end, char *out)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    const embed_word last =
        (own != EMBED_NULL) ? EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = own, .cap = REDDO2D_CHAIN_BYTES) : 0u;
    const char *const dot = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = name, .cap = length, .byte = '.');
    const embed_word stem = (dot != EMBED_NULL) ? (embed_word)(dot - name) : length;
    VerbaLinea line = mmgr_line_over(out, PATH_MAX_LEN);
    (void)mmgr_line_put_n(&line, name, ((last != 0u) && (last <= length)) ? (length - last) : stem);
    mmgr_line_put(&line, end);
    return mmgr_line_finish(&line) != 0u;
}

void reddo_asset_written(const char *file)
{
    char said[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    command_line_message_put(&(MessageCfg){.id = "reddo.import-spine-written",
                                           .out = &line,
                                           .names = (const char *const[]){"file"},
                                           .values = (const char *const[]){file},
                                           .count = 1u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
}

// Whether the file at `path` is a tile map of Defold, whose import gives a map for a game in place of an atlas
static int asset_defold_map(const char *path)
{
    return reddo_path_ends(path, ".tilemap") || reddo_path_ends(path, ".tilegrid");
}

// Whether the file at `path` is a map of RPG Maker 2000 to VX Ace, as `Map001.rxdata` is. The other files of those
// programs have other names
static int asset_rpgmaker_map(const char *path)
{
    char folder[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    return (reddo_path_ends(path, ".rxdata") || reddo_path_ends(path, ".rvdata") || reddo_path_ends(path, ".rvdata2") ||
            reddo_path_ends(path, ".lmu")) &&
           reddo_asset_path_cut(path, folder, name) &&
           (EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES, .other = "Map") != 0);
}

// The folder of a text that an import reads the other files from. `map` is the text of a map for a game, empty for
// none. `page` is the image of that map as a PNG file, in a cell that the import gives back
typedef struct
{
    char path[PATH_MAX_LEN];
    PlatformText map;
    unsigned char *page;
    unsigned long long page_size;
} AssetFolder;

// The `made_size` bytes at `made`, the text of the file at `path`, written beside it through its record. `program` is
// the program of the file, and `end` is the place of its end. `own` is the end of the name of the file. An `atlas` with
// bytes goes beside the text as a `.atlas`, through the same record. The answer is REDDO2D_READ, or a refusal
static unsigned int asset_text_recorded(const AssetProgram *program, unsigned int end, const char *own,
                                        const char *path, const char *bytes, unsigned long long size, const char *made,
                                        unsigned long long made_size, PlatformText *atlas, AssetFolder *made_for)
{
    char folder[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    char record_path[PATH_MAX_LEN];
    Reddo2dImportRecord record;
    const char *const game_end = (program->imported == asset_defold_imported) ? ".game.atlas" : ".atlas";
    const int mapped = platform_text_size(&made_for->map) != 0ULL;
    const int played = platform_text_size(atlas) != 0ULL;
    // the text, then the atlas and the map for a game, and the image of the map
    const struct
    {
        const char *end;
        const void *bytes;
        unsigned long long size;
    } files[] = {
        {program->texts[end], made, made_size},
        {game_end, played ? platform_text_bytes(atlas) : EMBED_NULL, platform_text_size(atlas)},
        {".game.map", mapped ? platform_text_bytes(&made_for->map) : EMBED_NULL, platform_text_size(&made_for->map)},
        {".game.png", mapped ? made_for->page : EMBED_NULL, made_for->page_size}};
    char puts[EMBED_SIZEOF(files) / EMBED_SIZEOF(files[0])][REDDO2D_ART_PATH];
    if ((files[0].bytes == EMBED_NULL) || !reddo_asset_path_cut(path, folder, name))
    {
        return (files[0].bytes == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TEXT_LONG;
    }
    VerbaLinea line = mmgr_line_over(record_path, EMBED_SIZEOF(record_path));
    mmgr_line_put(&line, path);
    mmgr_line_put(&line, ".import");
    const int fits = mmgr_line_finish(&line) != 0u;
    unsigned int answer =
        EMBED_CALL(reddo2d_import_record.begun, Reddo2dImportRecordCfg, .record = &record, .folder = folder,
                   .name = name, .kind = program->word, .source = name, .bytes = bytes, .size = size,
                   .owner = g_reddo_owner, .text_place = platform_owner_place(g_reddo_owner));
    answer = ((answer == REDDO2D_READ) && !fits) ? REDDO2D_TEXT_LONG : answer;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < (EMBED_SIZEOF(files) / EMBED_SIZEOF(files[0])));
         at += 1u)
    {
        char file[PATH_MAX_LEN];
        puts[at][0] = '\0';
        if (files[at].bytes != EMBED_NULL)
        {
            answer = asset_name_ended(name, own, files[at].end, file)
                         ? EMBED_CALL(reddo2d_import_record.put, Reddo2dImportRecordCfg, .record = &record,
                                      .bytes = files[at].bytes, .size = files[at].size, .path = file,
                                      .owner = g_reddo_owner, .path_out = puts[at])
                         : REDDO2D_TEXT_LONG;
        }
    }
    const unsigned int ended =
        EMBED_CALL(reddo2d_import_record.ended, Reddo2dImportRecordCfg, .record = &record,
                   .path = (answer == REDDO2D_READ) ? record_path : EMBED_NULL, .owner = g_reddo_owner);
    const int whole = (answer == REDDO2D_READ) && (ended == REDDO2D_READ);
    for (unsigned int at = 0u; whole && (at < (EMBED_SIZEOF(files) / EMBED_SIZEOF(files[0]))); at += 1u)
    {
        if (puts[at][0] != '\0')
        {
            reddo_asset_written(puts[at]);
        }
    }
    return (answer == REDDO2D_READ) ? ended : answer;
}

// the folders from a file up to its project at most
#define ASSET_FOLDERS 32u

// The size of the image at `path` of a text in the folder `context`. It is `sized` of atlas_convert.h. A path that
// begins with `res://` goes from the project of Godot, and one with `/` from that of Defold. The project is the first
// folder upward with the file `project.godot` or `game.project`. With `upward://` it is the first folder upward with
// the image. An image of RPG Maker that the project does not have can be in a run-time package
static int asset_project_path(const char *context, const char *path, unsigned int *up, char *whole)
{
    static const struct
    {
        const char *start;
        const char *project;
    } s_ways[] = {{"res://", "project.godot"}, {"upward://", EMBED_NULL}, {"/", "game.project"}, {"", EMBED_NULL}};
    unsigned int way = 0u;
    // the last start is empty, and thus one of them fits
    while (EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = path, .cap = PATH_MAX_LEN, .other = s_ways[way].start) ==
           0)
    {
        way += 1u;
    }
    const char *const own =
        path + EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_ways[way].start, .cap = REDDO2D_CHAIN_BYTES);
    // a path with no start goes from the folder of the text alone
    const unsigned int folders = (s_ways[way].start[0] != '\0') ? ASSET_FOLDERS : 1u;
    int found = 0;
    *up = 0u;
    for (unsigned int at = 0u; !found && (at < folders); at += 1u)
    {
        VerbaLinea line = mmgr_line_over(whole, PATH_MAX_LEN);
        mmgr_line_put(&line, context);
        for (unsigned int folder = 0u; folder < at; folder += 1u)
        {
            mmgr_line_put(&line, "/..");
        }
        mmgr_line_put(&line, "/");
        VerbaLinea image = line;
        unsigned long long size = 0ULL;
        mmgr_line_put(&line, (s_ways[way].project != EMBED_NULL) ? s_ways[way].project : own);
        found = (mmgr_line_finish(&line) != 0u) && platform_file_size(whole, &size);
        if (found)
        {
            mmgr_line_put(&image, own);
            found = mmgr_line_finish(&image) != 0u;
            *up = at;
            break;
        }
    }
    const int maker =
        EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = path, .cap = PATH_MAX_LEN, .other = "../Graphics/") != 0;
    return found || (maker && reddo_asset_package_found(context, path, "", whole));
}

// the size of the image at `path` of a text in the folder `context`. It is `sized` of atlas_convert.h
static int asset_project_image(void *context, const char *path, unsigned int *up, unsigned int *width,
                               unsigned int *height)
{
    char whole[PATH_MAX_LEN];
    // Explicit cast reads the context as the folder that the import gave
    return asset_project_path(((const AssetFolder *)context)->path, path, up, whole) &&
           (EMBED_CALL(reddo2d_image_file.sized, Reddo2dImageFileCfg, .path = whole, .width_out = width,
                       .height_out = height, .owner = g_reddo_owner) == REDDO2D_READ);
}

// the file at `path` of a text in the folder `context`. It is `file` of atlas_convert.h
static int asset_project_file(void *context, const char *path, char **bytes, embed_word *size)
{
    char whole[PATH_MAX_LEN];
    unsigned int up = 0u;
    unsigned long long length = 0ULL;
    const char *file = EMBED_NULL;
    *bytes = EMBED_NULL;
    *size = 0u;
    // Explicit cast reads the context as the folder that the import gave
    if (!asset_project_path(((const AssetFolder *)context)->path, path, &up, whole) ||
        (reddo_asset_read(whole, &file, &length) != REDDO2D_READ))
    {
        return 0;
    }
    // the caller gives the cell back. A file that reads is below REDDO2D_FILE_BYTES
    char *const cell = (char *)g_platform_guard->temporary_buf_alloc((embed_word)length + 1u, g_reddo_owner);
    if (cell != EMBED_NULL)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = cell, .src = file, .bytes = (embed_word)length);
        cell[length] = '\0';
        *bytes = cell;
        *size = (embed_word)length;
    }
    reddo_asset_read_ended(file, length);
    return cell != EMBED_NULL;
}

// The image at `path` of a text in the folder `context` with its pixels. It is `pixels` of atlas_convert.h
static int asset_project_pixels(void *context, const char *path, Raster *raster)
{
    char whole[PATH_MAX_LEN];
    unsigned int up = 0u;
    // Explicit cast reads the context as the folder that the import gave
    const int found =
        asset_project_path(((const AssetFolder *)context)->path, path, &up, whole) &&
        (EMBED_CALL(reddo2d_image_file.sized, Reddo2dImageFileCfg, .path = whole, .width_out = &raster->width,
                    .height_out = &raster->height, .owner = g_reddo_owner) == REDDO2D_READ);
    // a side of an image is PNG_SIDE_MAX at most, and its bytes fit a size
    raster->pixels = found ? (Color *)g_platform_guard->temporary_buf_alloc(
                                 (embed_word)raster->width * raster->height * EMBED_SIZEOF(Color), g_reddo_owner)
                           : EMBED_NULL;
    const int read =
        (raster->pixels != EMBED_NULL) && (EMBED_CALL(reddo2d_image_file.read, Reddo2dImageFileCfg, .path = whole,
                                                      .raster = raster, .owner = g_reddo_owner) == REDDO2D_READ);
    if (!read && (raster->pixels != EMBED_NULL))
    {
        g_platform_guard->buf_release(raster->pixels, g_reddo_owner);
    }
    return read;
}

// An image of RPG Maker 2000 or 2003 at `path`, which has no end, of the project or else of a run-time package. It is
// `keyed` of atlas_convert.h
static int asset_project_keyed(void *context, const char *path, Raster *raster)
{
    static const char *const s_kinds[] = {".png", ".xyz", ".bmp"};
    const unsigned int kinds = (unsigned int)(EMBED_SIZEOF(s_kinds) / EMBED_SIZEOF(s_kinds[0]));
    // Explicit cast reads the context as the folder that the import gave
    const char *const folder = ((const AssetFolder *)context)->path;
    int read = 0;
    for (unsigned int at = 0u; !read && (at < (2u * kinds)); at += 1u)
    {
        const char *const kind = s_kinds[at % kinds];
        char whole[PATH_MAX_LEN];
        VerbaLinea line = mmgr_line_over(whole, EMBED_SIZEOF(whole));
        mmgr_line_put(&line, folder);
        mmgr_line_ch(&line, '/');
        mmgr_line_put(&line, path);
        mmgr_line_put(&line, kind);
        const int own = mmgr_line_finish(&line) != 0u;
        read = ((at < kinds) ? own : reddo_asset_package_found(folder, path, kind, whole)) &&
               (EMBED_CALL(reddo2d_image_keyed_read, Reddo2dImageKeyedCfg, .path = whole, .raster = raster,
                           .owner = g_reddo_owner) == REDDO2D_READ);
    }
    return read;
}

// the image of a map as a PNG file for the folder `context`. It is `page_put` of atlas_convert.h
static unsigned int asset_page_put(void *context, const Raster *page)
{
    // Explicit cast reads the context as the folder that the import gave
    AssetFolder *const folder = (AssetFolder *)context;
    return reddo_png_made(page, &folder->page, &folder->page_size);
}

// the message `id` as a note with no line of the file
static void asset_noted(PlatformText *notes, const char *id)
{
    mmgr_line_put(&notes->line, "0: ");
    mmgr_line_put(&notes->line, command_line_message(id));
    mmgr_line_ch(&notes->line, '\n');
}

// The atlas of a game from the text `text` of the atlas at `path` onto `atlas`, which stays empty for another text.
// `converted` is the conversion of its program. An image that is not there is a note onto `notes`. 1, or 0 with the
// refusal said
static int asset_atlas_made(const char *path, PlatformText *text, PlatformText *atlas, PlatformText *notes,
                            AssetConverted converted, AssetFolder *folder)
{
    char name[REDDO2D_CHAIN_BYTES];
    char image[PATH_MAX_LEN];
    unsigned int line = 0u;
    const int mapped = atlas == &folder->map;
    const int maker = mapped && (converted != reddo2d_map_defold_converted);
    const char *const bytes = platform_text_bytes(text);
    // an atlas that names no image has the PNG of its own name
    const int named = reddo_asset_path_cut(path, folder->path, name) &&
                      asset_name_ended(name, EMBED_NULL, maker ? ".game.png" : ".png", image);
    // the text is below REDDO2D_FILE_BYTES, its bound
    const Reddo2dAtlasConvertCfg cfg = {.text = bytes,
                                        .length = (unsigned int)platform_text_size(text),
                                        .image = image,
                                        .sized = asset_project_image,
                                        .file = asset_project_file,
                                        .pixels = asset_project_pixels,
                                        .keyed = asset_project_keyed,
                                        .page_put = asset_page_put,
                                        .context = folder,
                                        .text_out = atlas,
                                        .notes_out = notes,
                                        .owner = g_reddo_owner,
                                        .line_out = &line};
    unsigned int answer = (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : (named ? REDDO2D_READ : REDDO2D_TEXT_LONG);
    if (answer == REDDO2D_READ)
    {
        answer = converted(&cfg);
    }
    if (answer != REDDO2D_READ)
    {
        platform_text_reset(atlas);
    }
    if (answer == REDDO2D_NO_IMAGE)
    {
        asset_noted(notes, mapped ? "import.map-image-missing" : "import.atlas-image-missing");
        answer = REDDO2D_READ;
    }
    const int named_out = (answer == REDDO2D_TWICE) || (answer == REDDO2D_TEXT_LONG) || (answer == REDDO2D_TABLE_FULL);
    if (!mapped && named_out && (converted == reddo2d_atlas_godot_converted))
    {
        // the text of the scene is whole, and an atlas that cannot hold its animations is no refusal of it
        asset_noted(notes, "import.atlas-names");
        answer = REDDO2D_READ;
    }
    const int bound = (answer == REDDO2D_TOO_LARGE) || (answer == REDDO2D_TABLE_FULL) || (answer == REDDO2D_RANGE);
    if (mapped && bound)
    {
        // the text of the file is whole, and a map that a game cannot hold is no refusal of it
        asset_noted(notes, "import.map-bound");
        answer = REDDO2D_READ;
    }
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}

int reddo_asset_imported(const char *path)
{
    unsigned int end = 0u;
    int skinned = 1;
    AssetFolder folder = {.page = EMBED_NULL};
    const AssetProgram *const program = asset_program_found(path, &end);
    const char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int answer = (program != EMBED_NULL) ? reddo_asset_read(path, &bytes, &size) : REDDO2D_UNKNOWN;
    if (answer != REDDO2D_READ)
    {
        return reddo_file_refused(path, 0u, answer);
    }
    PlatformText text;
    PlatformText notes;
    PlatformText atlas;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&atlas, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&folder.map, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the file is below REDDO2D_FILE_BYTES, which an unsigned int holds
    AssetTrip trip = {.bytes = bytes, .length = (unsigned int)size, .text = &text, .notes = &notes, .root = end};
    ReddoShadow shadow;
    const int shadowed = asset_shadowed(program, &trip, &shadow, 1);
    answer = shadowed ? REDDO2D_READ : asset_imported(program, &trip);
    const int played = (trip.root == REDDO2D_JSON_ATLAS) || (program->imported == asset_godot_imported) ||
                       (program->imported == asset_defold_imported) || (program->imported == asset_renpy_imported) ||
                       ((program->imported == asset_rpgmaker_imported) &&
                        ((trip.root == REDDO2D_JSON_MAP) || asset_rpgmaker_map(path)));
    if ((answer == REDDO2D_READ) && played && (program->converted != EMBED_NULL))
    {
        // a file of maps gives its map alone, and a scene of Godot gives both
        const int godot = program->imported == asset_godot_imported;
        const int mapped = asset_defold_map(path) || (program->imported == asset_rpgmaker_imported);
        skinned = mapped || asset_atlas_made(path, &text, &atlas, &notes, program->converted, &folder);
        if (skinned && (mapped || godot))
        {
            skinned = asset_atlas_made(path, &text, &folder.map, &notes,
                                       godot                    ? reddo2d_map_godot_converted
                                       : asset_defold_map(path) ? reddo2d_map_defold_converted
                                                                : program->converted,
                                       &folder);
        }
    }
    reddo_asset_notes_said(path, &notes);
    const char *const made = shadowed ? shadow.bytes : platform_text_bytes(&text);
    const unsigned long long made_size = shadowed ? shadow.size : platform_text_size(&text);
    answer = (answer == REDDO2D_READ)
                 ? asset_text_recorded(program, trip.root,
                                       reddo_path_ends(path, program->ends[end]) ? program->ends[end] : EMBED_NULL,
                                       path, bytes, size, made, made_size, &atlas, &folder)
                 : answer;
    if ((answer == REDDO2D_READ) && (made != EMBED_NULL) && (trip.root == REDDO2D_JSON_SKELETON) &&
        (program->imported == asset_dragonbones_imported))
    {
        // the text is below REDDO2D_FILE_BYTES, its bound
        skinned = reddo_armature_imported(&(ReddoArmatureCfg){
            .path = path, .bytes = bytes, .size = size, .text = made, .length = (unsigned int)made_size});
    }
    reddo_shadow_ended(&shadow);
    if (folder.page != EMBED_NULL)
    {
        g_platform_guard->buf_release(folder.page, g_reddo_owner);
    }
    platform_text_ended(&folder.map);
    platform_text_ended(&atlas);
    platform_text_ended(&notes);
    platform_text_ended(&text);
    reddo_asset_read_ended(bytes, size);
    return ((answer == REDDO2D_READ) || reddo_file_refused(path, trip.line, answer)) && skinned;
}

// The `size` bytes at `bytes`, the file of the text at `path`, written into the folder `folder` with the end `end` in
// place of `own`, the end of the text. With EMBED_NULL for `own` that is the end after its last point. The call makes
// the folder. The answer is REDDO2D_READ, or a refusal
static unsigned int asset_file_written(const char *path, const char *folder, const char *own, const char *end,
                                       const char *bytes, unsigned long long size)
{
    char from[PATH_MAX_LEN];
    char name[REDDO2D_CHAIN_BYTES];
    char file[PATH_MAX_LEN];
    char out[PATH_MAX_LEN];
    if ((bytes == EMBED_NULL) || !reddo_asset_path_cut(path, from, name) || !asset_name_ended(name, own, end, file))
    {
        return (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TEXT_LONG;
    }
    VerbaLinea line = mmgr_line_over(out, EMBED_SIZEOF(out));
    mmgr_line_put(&line, folder);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, file);
    if (mmgr_line_finish(&line) == 0u)
    {
        return REDDO2D_TEXT_LONG;
    }
    const int written = platform_folder_made(folder) && platform_file_written(out, bytes, size);
    return written ? REDDO2D_READ : REDDO2D_UNWRITTEN;
}

int reddo_asset_tiled_json(const char *path)
{
    return reddo_path_ends(path, ".tmj") || reddo_path_ends(path, ".tsj") || reddo_path_ends(path, ".tj") ||
           reddo_path_ends(path, ".json");
}

unsigned int reddo_asset_tiled_put(const char *bytes, unsigned int length, PlatformText *text, PlatformText *notes,
                                   unsigned int *line)
{
    char name[REDDO2D_CHAIN_BYTES];
    unsigned int count = 0u;
    return EMBED_CALL(reddo2d_map_convert.level, Reddo2dMapConvertCfg, .text = bytes, .length = length,
                      .text_out = text, .notes_out = notes, .name_out = name, .count_out = &count,
                      .owner = g_reddo_owner, .line_out = line);
}

// The text of a JSON file of Tiled at `path` as its map text onto `text`, in the place of `bytes` and `size`. The
// answer is REDDO2D_READ, or a refusal at the line in `line`
static unsigned int asset_tiled_turned(const char *path, PlatformText *text, const char **bytes,
                                       unsigned long long *size, unsigned int *line)
{
    PlatformText notes;
    platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the text is below REDDO2D_FILE_BYTES, its bound
    const unsigned int answer = reddo_asset_tiled_put(*bytes, (unsigned int)*size, text, &notes, line);
    reddo_asset_notes_said(path, &notes);
    platform_text_ended(&notes);
    const char *const made = (answer == REDDO2D_READ) ? platform_text_bytes(text) : EMBED_NULL;
    if (made != EMBED_NULL)
    {
        *bytes = made;
        *size = platform_text_size(text);
    }
    return ((answer == REDDO2D_READ) && (made == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
}

// The tileset or the template at `path` from the folder `context` of a map. It is `file` of map_level.h
static int asset_map_file(void *context, const char *path, char **bytes, embed_word *size)
{
    char whole[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(whole, EMBED_SIZEOF(whole));
    // Explicit cast reads the context as the folder that the export gave
    mmgr_line_put(&line, (const char *)context);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, path);
    unsigned long long length = 0ULL;
    return (mmgr_line_finish(&line) != 0u) && platform_file_size(whole, &length) &&
           reddo_map_text_read(whole, bytes, size);
}

// The size of the image at `path` from the folder `context` of a map. It is `image` of map_level.h
static int asset_map_image(void *context, const char *path, unsigned int *width, unsigned int *height)
{
    char whole[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(whole, EMBED_SIZEOF(whole));
    // Explicit cast reads the context as the folder that the export gave
    mmgr_line_put(&line, (const char *)context);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, path);
    return (mmgr_line_finish(&line) != 0u) &&
           (EMBED_CALL(reddo2d_image_file.sized, Reddo2dImageFileCfg, .path = whole, .width_out = width,
                       .height_out = height, .owner = g_reddo_owner) == REDDO2D_READ);
}

// The map text of Tiled of the `length` bytes at `bytes`, at `path`, as a file in the folder `folder`. It is a room of
// GameMaker, or a project of LDtk with `leveled`. 1, or 0 with the refusal said
static int asset_room_exported(const char *path, const char *folder, const char *bytes, unsigned int length,
                               int leveled)
{
    PlatformText room;
    PlatformText notes;
    PlatformText file;
    char name[REDDO2D_CHAIN_BYTES];
    char own[PATH_MAX_LEN];
    unsigned int line = 0u;
    char home[PATH_MAX_LEN];
    const int named = reddo_asset_path_cut(path, home, name) && asset_name_ended(name, EMBED_NULL, "", own);
    platform_text_begun(&room, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&file, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer =
        !named    ? REDDO2D_TEXT_LONG
        : leveled ? EMBED_CALL(reddo2d_map_level.put, Reddo2dMapLevelCfg, .file = asset_map_file,
                               .image = asset_map_image, .context = home, .text = bytes, .length = length, .name = own,
                               .text_out = &room, .notes_out = &notes, .owner = g_reddo_owner, .line_out = &line)
                  : EMBED_CALL(reddo2d_map_room.put, Reddo2dMapRoomCfg, .text = bytes, .length = length, .name = own,
                               .text_out = &room, .notes_out = &notes, .owner = g_reddo_owner, .line_out = &line);
    reddo_asset_notes_said(path, &notes);
    const char *const text = (answer == REDDO2D_READ) ? platform_text_bytes(&room) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    AssetTrip trip = {.bytes = text, .length = (unsigned int)platform_text_size(&room), .text = &file};
    answer = (text != EMBED_NULL) ? (leveled ? asset_ldtk_exported(&trip) : asset_gamemaker_exported(&trip))
                                  : ((answer == REDDO2D_READ) ? REDDO2D_NO_CELL : answer);
    answer = (answer == REDDO2D_READ) ? asset_file_written(path, folder, EMBED_NULL, leveled ? ".ldtk" : ".yy",
                                                           platform_text_bytes(&file), platform_text_size(&file))
                                      : answer;
    platform_text_ended(&file);
    platform_text_ended(&notes);
    platform_text_ended(&room);
    return (answer == REDDO2D_READ) || reddo_file_refused(path, line, answer);
}

// Whether the program `word` has the version `version`, EMBED_NULL for none. A refusal says the versions that it has
static int asset_versioned(const char *word, const char *version)
{
    char versions[ERR_MSG_MAX_LEN];
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea list = mmgr_line_over(versions, EMBED_SIZEOF(versions));
    if ((version == EMBED_NULL) ||
        EMBED_CALL(reddo2d_map_text.versions, Reddo2dMapTextCfg, .name = word, .version = version, .words_out = &list))
    {
        return 1;
    }
    (void)mmgr_line_finish(&list);
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    command_line_message_put(
        &(MessageCfg){.id = (versions[0] != '\0') ? "reddo.export-version-unknown" : "reddo.export-version-none",
                      .out = &line,
                      .names = (const char *const[]){"version", "program", "versions"},
                      .values = (const char *const[]){version, word, versions},
                      .count = 3u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
    return 0;
}

int reddo_asset_exported(const char *path, const char *folder, const char *word, const char *version)
{
    const AssetProgram *const program = asset_program_named(word);
    if (!asset_versioned(word, version))
    {
        return 0;
    }
    const char *bytes = EMBED_NULL;
    unsigned long long size = 0ULL;
    unsigned int answer = (program != EMBED_NULL) ? reddo_asset_read(path, &bytes, &size) : REDDO2D_UNKNOWN;
    if (answer != REDDO2D_READ)
    {
        return reddo_file_refused(path, 0u, answer);
    }
    const char *const file = bytes;
    const unsigned long long file_size = size;
    PlatformText tiled;
    platform_text_begun(&tiled, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // The text of a JSON file of Tiled goes out as a map text of it does. To its own program it goes as it is, where
    // the export has no version
    unsigned int line = 0u;
    int turned = 0;
    if (((program->exported != asset_tiled_json_exported) || (version != EMBED_NULL)) &&
        EMBED_CALL(reddo2d_map_convert.is, Reddo2dMapConvertCfg, .text = bytes, .length = (unsigned int)size) &&
        EMBED_CALL(reddo2d_map_convert.tiled, Reddo2dMapConvertCfg, .text = bytes, .length = (unsigned int)size))
    {
        turned = 1;
        answer = asset_tiled_turned(path, &tiled, &bytes, &size, &line);
        if (answer != REDDO2D_READ)
        {
            platform_text_ended(&tiled);
            reddo_asset_read_ended(file, file_size);
            return reddo_file_refused(path, line, answer);
        }
    }
    // A text of another program goes out as Tiled level by level, and one of Tiled goes out as a room or as a project.
    // The file is below REDDO2D_FILE_BYTES
    const int other =
        EMBED_CALL(reddo2d_map_convert.is, Reddo2dMapConvertCfg, .text = bytes, .length = (unsigned int)size);
    const int leveled = !other && (program->exported == asset_ldtk_exported);
    const int roomed = leveled || (!other && (program->exported == asset_gamemaker_exported));
    if (roomed || (other && (program == &s_programs[0])))
    {
        const int gone = roomed ? asset_room_exported(path, folder, bytes, (unsigned int)size, leveled)
                                : reddo_levels_exported(path, folder, bytes, (unsigned int)size, version);
        platform_text_ended(&tiled);
        reddo_asset_read_ended(file, file_size);
        return gone;
    }
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    // the file is below REDDO2D_FILE_BYTES, which an unsigned int holds
    AssetTrip trip = {.path = path,
                      .version = version,
                      .bytes = bytes,
                      .length = (unsigned int)size,
                      .text = &text,
                      .notes = &notes,
                      .keeps = !turned};
    ReddoShadow shadow;
    const int shadowed = asset_shadowed(program, &trip, &shadow, 0);
    answer = shadowed ? REDDO2D_READ : asset_exported(program, &trip);
    reddo_asset_notes_said(path, &notes);
    platform_text_ended(&notes);
    answer = ((answer == REDDO2D_READ) && ((trip.root >= ASSET_ENDS) || (program->ends[trip.root] == EMBED_NULL)))
                 ? REDDO2D_UNKNOWN
                 : answer;
    answer = (answer == REDDO2D_READ)
                 ? asset_file_written(path, folder,
                                      reddo_path_ends(path, program->texts[trip.root]) ? program->texts[trip.root]
                                                                                       : EMBED_NULL,
                                      program->ends[trip.root], shadowed ? shadow.bytes : platform_text_bytes(&text),
                                      shadowed ? shadow.size : platform_text_size(&text))
                 : answer;
    reddo_shadow_ended(&shadow);
    platform_text_ended(&text);
    platform_text_ended(&tiled);
    reddo_asset_read_ended(file, file_size);
    return (answer == REDDO2D_READ) || reddo_file_refused(path, trip.line, answer);
}
