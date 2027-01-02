// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_level_put.c: the tables of a map of Tiled as the text of a new project of LDtk (map_level.h). The members are
// those of the JSON format of LDtk 1.5.3, https://ldtk.io/json.
//
// A name of LDtk has letters, digits and `_`, with no digit first (the call cleanupIdentifier of its class Project). A
// name that Tiled has in another form is the text `doc` of its definition too
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/blake3/blake3.h"
#include "json_text_internal.h"
#include "map_level_internal.h"
#include "memoria_operor/memoria_operor.h"

// the bytes that a name of LDtk can have
#define LEVEL_NAME_BYTES "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
// the color of an entity, as Tiled has none for it, and that of a level with no color of its own
#define LEVEL_ENTITY_COLOR "#A0A0A4"
#define LEVEL_GROUND "#808080"

// what an id of LDtk belongs to. Each kind counts its own numbers
#define LEVEL_ID_PROJECT "project"
#define LEVEL_ID_WORLD "world"
#define LEVEL_ID_LEVEL "level"
#define LEVEL_ID_LAYER "layer"
#define LEVEL_ID_ENTITY "entity"

static void level_put(const Level *level, const char *text)
{
    mmgr_line_put(level->out, text);
}

static void level_number(const Level *level, double number)
{
    mmgr_line_general(level->out, number, 15u, 0u, EMBED_FALSE);
}

// the key `key` with the number `number`
static void level_key(const Level *level, const char *key, double number)
{
    level_put(level, " ");
    level_put(level, key);
    level_put(level, " ");
    level_number(level, number);
}

// the text `text` of the map in quotes, as a text of a JSON file
static void level_text(const Level *level, StatementWord text)
{
    mmgr_line_ch(level->out, '"');
    map_carry_json_put(level->out, text);
    mmgr_line_ch(level->out, '"');
}

// An id in the form of LDtk from the name of the level, the kind `kind` and the number `number`
static void level_iid(const Level *level, const char *kind, unsigned int number)
{
    Blake3 digest;
    unsigned char bytes[BLAKE3_BYTES];
    blake3_begun(&digest);
    blake3_taken(&digest, level->args->name,
                 EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = level->args->name, .cap = REDDO2D_CHAIN_BYTES));
    blake3_taken(&digest, kind, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = kind, .cap = REDDO2D_CHAIN_BYTES));
    blake3_taken(&digest, &number, EMBED_SIZEOF(number));
    blake3_digest(&digest, bytes);
    for (unsigned int at = 0u; at < 16u; at += 1u)
    {
        level_put(level, ((at == 4u) || (at == 6u) || (at == 8u) || (at == 10u)) ? "-" : "");
        mmgr_line_hex(level->out, bytes[at], 2u);
    }
}

// The name `word` in the letters of LDtk into `out` of REDDO2D_CHAIN_BYTES: the count of its bytes
static unsigned int level_name(char *out, StatementWord word)
{
    VerbaLinea line = mmgr_line_over(out, REDDO2D_CHAIN_BYTES);
    const int digit =
        (word.length != 0u) && (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = word.text, .at = 0u) != EMBED_FALSE);
    unsigned int at = 0u;
    mmgr_line_put(&line, (digit || (word.length == 0u)) ? "_" : "");
    while (at < word.length)
    {
        // each span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = word.text + at,
                                                            .cap = word.length - at, .other = LEVEL_NAME_BYTES);
        (void)mmgr_line_put_n(&line, word.text + at, plain);
        at += plain;
        const unsigned int other = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at,
                                                            .cap = word.length - at, .other = LEVEL_NAME_BYTES);
        mmgr_line_put(&line, (other != 0u) ? "_" : "");
        at += other;
    }
    return (unsigned int)mmgr_line_finish(&line);
}

// whether the names `one` and `other` are the same one in LDtk
static int level_name_same(StatementWord one, StatementWord other)
{
    char names[2][REDDO2D_CHAIN_BYTES];
    const unsigned int lengths[2] = {level_name(names[0], one), level_name(names[1], other)};
    return (lengths[0] == lengths[1]) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = names[0], .other = names[1], .bytes = lengths[0]) == 0);
}

// the name `word` as one of LDtk. With `twice` another thing has it too, and the name ends with the number `uid`
static void level_name_put(const Level *level, StatementWord word, int twice, unsigned int uid)
{
    char name[REDDO2D_CHAIN_BYTES];
    const unsigned int length = level_name(name, word);
    (void)mmgr_line_put_n(level->out, name, length);
    if (twice)
    {
        mmgr_line_ch(level->out, '_');
        mmgr_line_decimal(level->out, uid, 1u);
    }
}

// the text of the map for a name that has another form in LDtk, as one with its number has where `twice` is 1
static void level_doc_put(const Level *level, StatementWord word, int twice)
{
    char name[REDDO2D_CHAIN_BYTES];
    const unsigned int length = level_name(name, word);
    if (twice || (length != word.length) ||
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = name, .other = word.text, .bytes = length) != 0))
    {
        level_put(level, " doc ");
        level_text(level, word);
    }
}

// The names of the tables. A thing before it with the same name gives the number of the thing to its name, and the
// answer is then 1
static void level_tileset_name(const Level *level, unsigned int at)
{
    const LevelTileset *const tileset = &level->tilesets[at];
    int twice = 0;
    for (unsigned int each = 0u; !twice && (each < at); each += 1u)
    {
        twice = level_name_same(level->tilesets[each].name, tileset->name);
    }
    level_name_put(level, tileset->name, twice, tileset->uid);
}

static int level_layer_name(const Level *level, unsigned int at, unsigned int uid, unsigned int first)
{
    int twice = uid != first;
    for (unsigned int each = 0u; !twice && (each < at); each += 1u)
    {
        twice = level_name_same(level->layers[each].name, level->layers[at].name);
    }
    level_name_put(level, level->layers[at].name, twice, uid);
    return twice;
}

static int level_type_name(const Level *level, unsigned int at)
{
    int twice = 0;
    for (unsigned int each = 0u; !twice && (each < at); each += 1u)
    {
        twice = level_name_same(level->types[each].name, level->types[at].name);
    }
    level_name_put(level, level->types[at].name, twice, level->types[at].uid);
    return twice;
}

static int level_field_name(const Level *level, unsigned int at)
{
    const LevelDefinition *const own = &level->definitions[at];
    int twice = 0;
    // the definitions of one entity are next to each other
    for (unsigned int left = at; !twice && (left > 0u) && (level->definitions[left - 1u].owner == own->owner);
         left -= 1u)
    {
        twice = level_name_same(level->definitions[left - 1u].word, own->word);
    }
    level_name_put(level, own->word, twice, own->uid);
    return twice;
}

// the words of LDtk for the kind of a field: for its value, for its type, and for the value of its editor
static const char *const s_kinds[][3] = {{"Int", "F_Int", "V_Int"},
                                         {"Float", "F_Float", "V_Float"},
                                         {"Bool", "F_Bool", "V_Bool"},
                                         {"Color", "F_Color", "V_Int"},
                                         {"String", "F_Text", "V_String"},
                                         {"FilePath", "F_Path", "V_String"},
                                         {"EntityRef", "F_EntityRef", "V_String"},
                                         {"Tile", "F_Tile", "V_String"}};

// the definitions of the fields of `owner` with `blanks` before each
static void level_fields_defined(const Level *level, unsigned int owner, const char *blanks)
{
    for (unsigned int at = 0u; at < level->definitions_count; at += 1u)
    {
        const LevelDefinition *const own = &level->definitions[at];
        if (own->owner != owner)
        {
            continue;
        }
        const int tile = own->kind == LEVEL_TILE;
        const int reference = own->kind == LEVEL_REFERENCE;
        level_put(level, blanks);
        level_put(level, "fielddef identifier ");
        level_doc_put(level, own->word, level_field_name(level, at));
        level_put(level, " __type ");
        level_put(level, s_kinds[own->kind][0]);
        level_key(level, "uid", own->uid);
        level_put(level, " type ");
        level_put(level, s_kinds[own->kind][1]);
        // a field with no value tells an object that does not have the property
        level_put(level, " canBeNull true editorDisplayMode ");
        level_put(level, tile ? "EntityTile" : (reference ? "RefLinkBetweenCenters" : "Hidden"));
        level_put(level, reference ? " editorLinkStyle CurvedArrow allowedRefs Any" : " editorLinkStyle StraightArrow");
        level_put(level, " tilesetUid ");
        if (tile)
        {
            level_number(level, level->tilesets[own->tileset].uid);
        }
        level_put(level, tile ? "\n" : "null\n");
    }
}

// The object of the reference of `field`, EMBED_NULL for an object that is not in the map
static const LevelObject *level_referred(const Level *level, const LevelField *field, unsigned int *which)
{
    double number = 0.0;
    unsigned int low = 0u;
    unsigned int high = level->objects_count;
    (void)statement_number(field->value, &number);
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = (double)level->ids[middle].id < number;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    if ((number < 1.0) || (low == level->objects_count) || ((double)level->ids[low].id != number))
    {
        return EMBED_NULL;
    }
    *which = level->ids[low].object;
    return &level->objects[*which];
}

// The value of `field` as the word of the editor, or as the value beside it, and its member `value` for an object
static void level_value_put(const Level *level, const LevelField *field, int editor)
{
    if (field->kind == LEVEL_COLOR)
    {
        // the read gives a color below 32 bits, with the red in its low byte
        const embed_u32 bits = (embed_u32)room_color(field->value, 0.0);
        const embed_u32 color = ((bits & 0xffu) << 16u) | (bits & 0xff00u) | ((bits >> 16u) & 0xffu);
        if (editor)
        {
            mmgr_line_decimal(level->out, color, 1u);
        }
        else
        {
            level_put(level, "#");
            mmgr_line_hex(level->out, color, 6u);
        }
    }
    else if (field->numbered)
    {
        level_number(level, field->number);
    }
    else if ((field->kind == LEVEL_INT) || (field->kind == LEVEL_FLOAT) || (field->kind == LEVEL_BOOL))
    {
        (void)mmgr_line_put_n(level->out, field->value.text, field->value.length);
    }
    else
    {
        level_text(level, field->value);
    }
}

// the start of the body of the value of an editor with one member
static void level_editor_begun(const Level *level, const LevelField *field, const char *blanks)
{
    level_put(level, blanks);
    level_put(level, "  editorvalue id ");
    level_put(level, s_kinds[field->kind][2]);
}

// The value of `field`, and that of its editor, after `field name <name> type <type>`. EMBED_NULL is no value
static void level_field_ended(const Level *level, const LevelField *field, unsigned int uid, const char *blanks)
{
    unsigned int which = 0u;
    const LevelObject *const referred =
        ((field != EMBED_NULL) && (field->kind == LEVEL_REFERENCE)) ? level_referred(level, field, &which) : EMBED_NULL;
    const int none = (field == EMBED_NULL) || (!field->numbered && (field->value.text == EMBED_NULL)) ||
                     ((field->kind == LEVEL_REFERENCE) && (referred == EMBED_NULL));
    if (none)
    {
        level_put(level, " value null");
        level_key(level, "defUid", uid);
        level_put(level, "\n");
        return;
    }
    if (field->kind == LEVEL_TILE)
    {
        const LevelTileset *const tileset = &level->tilesets[field->tileset];
        unsigned int x = 0u;
        unsigned int y = 0u;
        // the number is a gid
        (void)level_tile(tileset, (embed_u32)field->number, &x, &y);
        const double box[4] = {(double)x, (double)y, (double)(tileset->single ? tileset->width : tileset->size),
                               (double)(tileset->single ? tileset->height : tileset->size)};
        level_key(level, "defUid", uid);
        level_put(level, " :\n");
        level_put(level, blanks);
        level_put(level, "  value object");
        level_key(level, "tilesetUid", tileset->uid);
        level_key(level, "x", box[0]);
        level_key(level, "y", box[1]);
        level_key(level, "w", box[2]);
        level_key(level, "h", box[3]);
        level_put(level, "\n");
        level_put(level, blanks);
        level_put(level, "  tilepart");
        level_key(level, "tilesetUid", tileset->uid);
        level_key(level, "x", box[0]);
        level_key(level, "y", box[1]);
        level_key(level, "w", box[2]);
        level_key(level, "h", box[3]);
        level_put(level, "\n");
        level_editor_begun(level, field, blanks);
        level_put(level, " :\n");
        level_put(level, blanks);
        level_put(level, "    params list :\n");
        level_put(level, blanks);
        level_put(level, "      item \"");
        for (unsigned int at = 0u; at < 4u; at += 1u)
        {
            level_put(level, (at != 0u) ? "," : "");
            level_number(level, box[at]);
        }
        level_put(level, "\"\n");
    }
    else if (referred != EMBED_NULL)
    {
        level_key(level, "defUid", uid);
        level_put(level, " :\n");
        level_put(level, blanks);
        level_put(level, "  value object entityIid \"");
        level_iid(level, LEVEL_ID_ENTITY, which);
        level_put(level, "\" layerIid \"");
        level_iid(level, LEVEL_ID_LAYER, level->layers[referred->layer].uid);
        level_put(level, "\" levelIid \"");
        level_iid(level, LEVEL_ID_LEVEL, 0u);
        level_put(level, "\" worldIid \"");
        level_iid(level, LEVEL_ID_WORLD, 0u);
        level_put(level, "\"\n");
        level_editor_begun(level, field, blanks);
        level_put(level, " :\n");
        level_put(level, blanks);
        level_put(level, "    params list :\n");
        level_put(level, blanks);
        level_put(level, "      item \"");
        level_iid(level, LEVEL_ID_ENTITY, which);
        level_put(level, "\"\n");
    }
    else
    {
        const int number = (field->kind == LEVEL_INT) || (field->kind == LEVEL_FLOAT) || (field->kind == LEVEL_COLOR);
        level_put(level, " value ");
        level_value_put(level, field, 0);
        level_key(level, "defUid", uid);
        level_put(level, " :\n");
        level_editor_begun(level, field, blanks);
        if (number)
        {
            level_put(level, " params [");
            level_value_put(level, field, 1);
            level_put(level, "]\n");
            level_put(level, blanks);
            level_put(level, "end\n");
            return;
        }
        level_put(level, " :\n");
        level_put(level, blanks);
        level_put(level, "    params list :\n");
        level_put(level, blanks);
        level_put(level, "      item ");
        level_value_put(level, field, 1);
        level_put(level, "\n");
    }
    level_put(level, blanks);
    level_put(level, "    end\n");
    level_put(level, blanks);
    level_put(level, "  end\n");
    level_put(level, blanks);
    level_put(level, "end\n");
}

// The fields of the object `object` of the entity `owner`, or of the level where both are REDDO2D_NONE. `next` is the
// place of the first field of the object, and that after them goes into it
static void level_fields_put(const Level *level, unsigned int object, unsigned int owner, unsigned int *next,
                             const char *blanks)
{
    for (unsigned int at = 0u; at < level->definitions_count; at += 1u)
    {
        const LevelDefinition *const own = &level->definitions[at];
        if (own->owner != owner)
        {
            continue;
        }
        const LevelField *const field = &level->fields[*next];
        const int has = (*next < level->fields_count) && (field->object == object) && (field->definition == at);
        level_put(level, blanks);
        level_put(level, "field name ");
        (void)level_field_name(level, at);
        level_put(level, " type ");
        level_put(level, s_kinds[own->kind][0]);
        level_field_ended(level, has ? field : EMBED_NULL, own->uid, blanks);
        *next += has ? 1u : 0u;
        // a template can have a shape that the object has too, and the first one stays
        while (has && (*next < level->fields_count) && (level->fields[*next].object == object) &&
               (level->fields[*next].definition == at))
        {
            *next += 1u;
        }
    }
}

// the tiles of `text`, a statement with its body, as a text of a JSON file
static void level_raw_put(const Level *level, StatementWord text)
{
    unsigned int next = 0u;
    while (next < text.length)
    {
        const StatementLine line = statement_line(text.text, text.length, next);
        unsigned int at = 0u;
        mmgr_line_put(level->out, (next != 0u) ? "\\n" : "");
        while (at < line.length)
        {
            // the span lies inside the line
            const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text + at,
                                                                .cap = line.length - at, .other = "\"\\&");
            (void)mmgr_line_put_n(level->out, line.text + at, plain);
            at += plain;
            if (at < line.length)
            {
                const char byte = line.text[at];
                mmgr_line_put(level->out, (byte == '"') ? "&quot;" : ((byte == '&') ? "&amp;" : "\\\\"));
                at += 1u;
            }
        }
        next = line.next;
    }
}

// The tiles of the tileset `tileset` that have more than their picture, each as a text of the project. LDtk has one
// text for each tile. It has the statement of the map text here, with the properties, the shapes and the animation
static void level_customs_put(Level *level, const LevelTileset *tileset)
{
    RoomStatement statement;
    const Reddo2dMapRoomCfg *const cfg = &level->sources[tileset->source].cfg;
    if (tileset->single ||
        (room_statement(level_room(level, tileset->source), tileset->at, &statement) != REDDO2D_READ))
    {
        return;
    }
    unsigned int depth = statement.body ? 1u : 0u;
    unsigned int next = statement.next;
    unsigned int from = 0u;
    double tile = 0.0;
    while ((depth != 0u) && (next < cfg->length) &&
           (room_statement(level_room(level, tileset->source), next, &statement) == REDDO2D_READ))
    {
        next = statement.next;
        const int own = (depth == 1u) && room_is(&statement, MAP_WORD_TILE);
        from = own ? statement.at : from;
        tile = own ? room_number(&statement, MAP_WORD_ID, 0.0) : tile;
        const int ends = room_is(&statement, MAP_WORD_END);
        depth = (depth + (statement.body ? 1u : 0u)) - (ends ? 1u : 0u);
        if ((own && !statement.body) || (ends && (depth == 1u) && (from != 0u)))
        {
            unsigned int x = 0u;
            unsigned int y = 0u;
            level_put(level, "      customdata tileId ");
            // the id of a tile is below that of the next tileset
            mmgr_line_decimal(level->out, level_tile(tileset, tileset->first + (embed_u32)tile, &x, &y), 1u);
            level_put(level, " data \"");
            level_raw_put(level, (StatementWord){cfg->text + from, (statement.next - 1u) - from});
            level_put(level, "\"\n");
        }
        from = (depth == 1u) ? 0u : from;
    }
}

static void level_tilesets_put(Level *level)
{
    for (unsigned int at = 0u; at < level->tilesets_count; at += 1u)
    {
        LevelTileset *const tileset = &level->tilesets[at];
        char path[REDDO2D_CHAIN_BYTES];
        VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
        const char *const slash = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = tileset->folder.text,
                                             .cap = tileset->folder.length, .byte = '/');
        // the mark lies inside the path
        (void)mmgr_line_put_n(&line, tileset->folder.text,
                              (slash != EMBED_NULL) ? (embed_word)((slash - tileset->folder.text) + 1) : 0u);
        (void)mmgr_line_put_n(&line, tileset->image.text, tileset->image.length);
        const StatementWord image = {path, (unsigned int)mmgr_line_finish(&line)};
        level_put(level, "    tilesetdef");
        level_key(level, "columns", tileset->wide);
        level_key(level, "rows", tileset->down);
        level_put(level, " name ");
        level_tileset_name(level, at);
        level_key(level, "uid", tileset->uid);
        level_put(level, " image ");
        level_text(level, image);
        level_key(level, "imagewidth", tileset->width);
        level_key(level, "imageheight", tileset->height);
        level_key(level, "tilewidth", tileset->size);
        level_key(level, "spacing", tileset->spacing);
        level_key(level, "margin", tileset->margin);
        level_put(level, " cachedPixelData null :\n");
        level_customs_put(level, tileset);
        level_put(level, "    end\n");
    }
}

// The definition of the layer `at` for the tileset at `which`, REDDO2D_NONE for a layer of entities
static void level_layer_defined(const Level *level, unsigned int at, unsigned int which, unsigned int uid,
                                unsigned int first)
{
    const LevelLayer *const layer = &level->layers[at];
    const char *const type = layer->objects ? "Entities" : "Tiles";
    level_put(level, "    layerdef __type ");
    level_put(level, type);
    level_put(level, " identifier ");
    level_doc_put(level, layer->name, level_layer_name(level, at, uid, first));
    level_put(level, " type ");
    level_put(level, type);
    level_key(level, "uid", uid);
    level_put(level, " uiColor null");
    level_key(level, "gridSize", level->size);
    level_key(level, "displayOpacity", layer->opacity);
    level_key(level, "pxOffsetX", layer->x);
    level_key(level, "pxOffsetY", layer->y);
    // LDtk has 0 for a layer that moves with the level, and Tiled has 1
    level_key(level, "parallaxFactorX", 1.0 - layer->across);
    level_key(level, "parallaxFactorY", 1.0 - layer->down);
    level_put(level, " parallaxScaling false useAsyncRender false");
    // Tiled puts a tile of another size on the bottom of its cell
    level_put(level, ((which != REDDO2D_NONE) && (level->tilesets[which].size != level->size)) ? " tilePivotY 1" : "");
    level_put(level, " tilesetDefUid ");
    if (which != REDDO2D_NONE)
    {
        level_number(level, level->tilesets[which].uid);
    }
    level_put(level, (which != REDDO2D_NONE) ? "\n" : "null\n");
}

// The tile `gid` as one of the layer of the project for the tileset at `which`
static void level_tile_put(Level *level, unsigned int layer, unsigned int column, unsigned int row, embed_u32 gid,
                           unsigned int which)
{
    const embed_u32 bare = gid & REDDO2D_MAP_GID;
    const LevelTileset *const tileset = &level->tilesets[which];
    (void)layer;
    if ((bare < tileset->first) || ((bare - tileset->first) >= tileset->count) || (column >= level->columns) ||
        (row >= level->rows))
    {
        return;
    }
    unsigned int x = 0u;
    unsigned int y = 0u;
    const unsigned int tile = level_tile(tileset, bare, &x, &y);
    const unsigned int numbers[] = {column * level->size,
                                    row * level->size,
                                    x,
                                    y,
                                    (((gid & REDDO2D_MAP_FLIP_ACROSS) != 0u) ? 1u : 0u) |
                                        (((gid & REDDO2D_MAP_FLIP_DOWN) != 0u) ? 2u : 0u),
                                    tile,
                                    (row * level->columns) + column};
    static const char *const s_before[] = {"      tile at [", ",", "] src [", ",", "] flip ", " tile ", " d ["};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(numbers) / EMBED_SIZEOF(numbers[0])); at += 1u)
    {
        level_put(level, s_before[at]);
        mmgr_line_decimal(level->out, numbers[at], 1u);
    }
    level_put(level, "]\n");
}

// the entity of the object `at`, whose fields begin at `next`
static void level_entity_put(const Level *level, unsigned int at, unsigned int *next)
{
    const LevelObject *const object = &level->objects[at];
    const double x = (double)(long long)((object->x < 0.0) ? (object->x - 0.5) : (object->x + 0.5));
    const double y = (double)(long long)((object->y < 0.0) ? (object->y - 0.5) : (object->y + 0.5));
    // an entity has a pixel at least
    const double width = (object->width >= 1.0) ? (double)(long long)(object->width + 0.5) : (double)level->size;
    const double height = (object->height >= 1.0) ? (double)(long long)(object->height + 0.5) : (double)level->size;
    level_put(level, "      object name ");
    (void)level_type_name(level, object->which);
    level_put(level, " __grid [");
    // LDtk cuts the part of a cell off
    level_number(level, (double)(long long)(x / level->size));
    level_put(level, ",");
    level_number(level, (double)(long long)(y / level->size));
    level_put(level, "] pivot [0,0] __tags [] __smartColor " LEVEL_ENTITY_COLOR " iid \"");
    level_iid(level, LEVEL_ID_ENTITY, at);
    level_put(level, "\"");
    level_key(level, "width", width);
    level_key(level, "height", height);
    level_key(level, "defUid", level->types[object->which].uid);
    level_put(level, " at [");
    level_number(level, x);
    level_put(level, ",");
    level_number(level, y);
    level_put(level, "]");
    level_key(level, "__worldX", x);
    level_key(level, "__worldY", y);
    level_put(level, " :\n");
    level_fields_put(level, at, object->which, next, "        ");
    level_put(level, "      end\n");
}

// The layer `at` of the level for the tileset at `which`. `object` and `next` are the first object of the layer and its
// first field
static unsigned int level_layer_put(Level *level, unsigned int at, unsigned int which, unsigned int uid,
                                    unsigned int first, unsigned int object, unsigned int next)
{
    const LevelLayer *const layer = &level->layers[at];
    level_put(level, "    layer name ");
    (void)level_layer_name(level, at, uid, first);
    level_put(level, layer->objects ? " type Entities" : " type Tiles");
    level_key(level, "width", level->columns);
    level_key(level, "height", level->rows);
    level_key(level, "tilewidth", level->size);
    level_key(level, "opacity", layer->opacity);
    level_key(level, "offsetx", layer->x);
    level_key(level, "offsety", layer->y);
    if (which != REDDO2D_NONE)
    {
        const LevelTileset *const tileset = &level->tilesets[which];
        level_key(level, "tileset", tileset->uid);
        char path[REDDO2D_CHAIN_BYTES];
        VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
        const char *const slash = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = tileset->folder.text,
                                             .cap = tileset->folder.length, .byte = '/');
        // the mark lies inside the path
        (void)mmgr_line_put_n(&line, tileset->folder.text,
                              (slash != EMBED_NULL) ? (embed_word)((slash - tileset->folder.text) + 1) : 0u);
        (void)mmgr_line_put_n(&line, tileset->image.text, tileset->image.length);
        level_put(level, " __tilesetRelPath ");
        level_text(level, (StatementWord){path, (unsigned int)mmgr_line_finish(&line)});
    }
    else
    {
        level_put(level, " tileset null __tilesetRelPath null");
    }
    level_put(level, " iid \"");
    level_iid(level, LEVEL_ID_LAYER, uid);
    level_put(level, "\"");
    level_key(level, "levelId", level->uid);
    level_key(level, "layerDefUid", uid);
    level_put(level, layer->visible ? " visible true" : " visible false");
    level_key(level, "seed", uid);
    level_put(level, " :\n");
    unsigned int answer = REDDO2D_READ;
    if (which != REDDO2D_NONE)
    {
        answer = level_tiles(level, at, level_tile_put, which);
    }
    for (unsigned int each = object;
         layer->objects && (each < level->objects_count) && (level->objects[each].layer == at); each += 1u)
    {
        level_entity_put(level, each, &next);
    }
    level_put(level, "    end\n");
    return answer;
}

// The layers from the top one down, as LDtk has them. With `defined` they are the definitions, and else the layers of
// the level. The answer is REDDO2D_READ, or a refusal
static unsigned int level_layers_put(Level *level, int defined)
{
    unsigned int answer = REDDO2D_READ;
    // the objects and the fields are in the order of the layers from the bottom one up
    unsigned int object = level->objects_count;
    unsigned int field = level->fields_count;
    while ((field > 0u) && (level->fields[field - 1u].object == REDDO2D_NONE))
    {
        field -= 1u;
    }
    for (unsigned int left = level->layers_count; (answer == REDDO2D_READ) && (left > 0u); left -= 1u)
    {
        const unsigned int at = left - 1u;
        const LevelLayer *const layer = &level->layers[at];
        while ((object > 0u) && (level->objects[object - 1u].layer == at))
        {
            object -= 1u;
        }
        while ((field > 0u) && (level->fields[field - 1u].object >= object))
        {
            field -= 1u;
        }
        // a layer with no tile has a layer with no tileset
        unsigned int first = 0u;
        unsigned int count = 0u;
        for (unsigned int which = 0u; !layer->objects && (answer == REDDO2D_READ) && (which < level->tilesets_count);
             which += 1u)
        {
            const unsigned int uid = level->uses[(at * level->tilesets_count) + which];
            if (uid == 0u)
            {
                continue;
            }
            first = (count == 0u) ? uid : first;
            count += 1u;
            if (defined)
            {
                level_layer_defined(level, at, which, uid, first);
            }
            else
            {
                answer = level_layer_put(level, at, which, uid, first, object, field);
            }
        }
        if ((count == 0u) && (answer == REDDO2D_READ))
        {
            if (defined)
            {
                level_layer_defined(level, at, REDDO2D_NONE, layer->uid, layer->uid);
            }
            else
            {
                answer = level_layer_put(level, at, REDDO2D_NONE, layer->uid, layer->uid, object, field);
            }
        }
    }
    return answer;
}

static unsigned int level_uid(Level *level)
{
    level->uid += 1u;
    return level->uid;
}

// the numbers of the definitions, and the sizes of the tilesets in the count of LDtk
static void level_numbered(Level *level)
{
    for (unsigned int at = 0u; at < level->tilesets_count; at += 1u)
    {
        LevelTileset *const tileset = &level->tilesets[at];
        const unsigned int step = tileset->size + tileset->spacing;
        const unsigned int edges = tileset->margin * 2u;
        tileset->uid = level_uid(level);
        tileset->wide =
            ((tileset->width > edges) && (step != 0u)) ? (((tileset->width - edges) + (step - 1u)) / step) : 1u;
        tileset->down =
            ((tileset->height > edges) && (step != 0u)) ? (((tileset->height - edges) + (step - 1u)) / step) : 1u;
    }
    for (unsigned int at = 0u; at < level->layers_count; at += 1u)
    {
        level->layers[at].uid = level_uid(level);
        for (unsigned int which = 0u; which < level->tilesets_count; which += 1u)
        {
            unsigned int *const use = &level->uses[(at * level->tilesets_count) + which];
            *use = (*use != 0u) ? level_uid(level) : 0u;
        }
    }
    for (unsigned int at = 0u; at < level->types_count; at += 1u)
    {
        level->types[at].uid = level_uid(level);
    }
    for (unsigned int at = 0u; at < level->definitions_count; at += 1u)
    {
        level->definitions[at].uid = level_uid(level);
    }
    (void)level_uid(level);
}

unsigned int level_project_put(Level *level)
{
    level_numbered(level);
    const double color = room_color(level->color, -1.0);
    const LevelField ground = {.kind = LEVEL_COLOR, .value = level->color};
    const StatementWord name = {
        level->args->name,
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = level->args->name, .cap = REDDO2D_CHAIN_BYTES)};
    level_put(level, "format ldtk\nmap iid \"");
    level_iid(level, LEVEL_ID_PROJECT, 0u);
    level_put(level, "\" jsonVersion \"1.5.3\" appBuildId 473702");
    level_key(level, "nextUid", (double)level->uid + 1.0);
    level_put(level, " identifierStyle Free worldLayout Free worldGridWidth 256 worldGridHeight 256");
    level_key(level, "defaultGridSize", level->size);
    level_put(level,
              " bgColor #40465B defaultLevelBgColor " LEVEL_GROUND " tutorialDesc null flags [] dummyWorldIid \"");
    level_iid(level, LEVEL_ID_WORLD, 0u);
    level_put(level, "\" :\n  __header__ object fileType \"LDtk Project JSON\" app LDtk doc \"https://ldtk.io/json\" "
                     "schema \"https://ldtk.io/files/JSON_SCHEMA.json\" appAuthor \"Sebastien 'deepnight' Benard\" "
                     "appVersion \"1.5.3\" url \"https://ldtk.io\"\n  defs :\n");
    unsigned int answer = level_layers_put(level, 1);
    for (unsigned int at = 0u; at < level->types_count; at += 1u)
    {
        const LevelType *const type = &level->types[at];
        level_put(level, "    entitydef identifier ");
        const int twice = level_type_name(level, at);
        level_key(level, "uid", type->uid);
        level_put(level, " tags []");
        level_doc_put(level, type->name, twice);
        level_key(level, "width", type->width);
        level_key(level, "height", type->height);
        level_put(level, " allowOutOfBounds true resizableX true resizableY true fillOpacity 0.2 lineOpacity 1 "
                         "color " LEVEL_ENTITY_COLOR " renderMode Rectangle tilesetId null pivotX 0 pivotY 0 :\n");
        level_fields_defined(level, at, "      ");
        level_put(level, "    end\n");
    }
    level_tilesets_put(level);
    level_fields_defined(level, REDDO2D_NONE, "    ");
    level_put(level, "  end\n  level name ");
    level_name_put(level, name, 0, 0u);
    level_put(level, " iid \"");
    level_iid(level, LEVEL_ID_LEVEL, 0u);
    level_put(level, "\"");
    level_key(level, "uid", level->uid);
    level_key(level, "x", 0.0);
    level_key(level, "y", 0.0);
    level_key(level, "width", (double)level->columns * level->size);
    level_key(level, "height", (double)level->rows * level->size);
    static const char *const s_colors[] = {" backgroundcolor ", " bgColor ", " __smartColor "};
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        level_put(level, s_colors[at]);
        if (color >= 0.0)
        {
            level_value_put(level, &ground, 0);
        }
        else
        {
            level_put(level, (at == 1u) ? "null" : LEVEL_GROUND);
        }
    }
    level_put(level, " :\n");
    unsigned int next = 0u;
    while ((next < level->fields_count) && (level->fields[next].object != REDDO2D_NONE))
    {
        next += 1u;
    }
    level_fields_put(level, REDDO2D_NONE, REDDO2D_NONE, &next, "    ");
    answer = (answer == REDDO2D_READ) ? level_layers_put(level, 0) : answer;
    level_put(level, "  end\nend\n");
    return answer;
}
