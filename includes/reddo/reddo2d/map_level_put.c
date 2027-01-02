// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_level_put.c: the tables of a map of Tiled as the text of a new project of LDtk (map_level.h). The ruleset
// ldtk_project has a template for each statement of it, and this file has the values alone (rules_template.h).
//
// A name of LDtk has letters, digits and `_`, with no digit first (the call cleanupIdentifier of its class Project). A
// name that Tiled has in another form is the text `doc` of its definition too
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/blake3/blake3.h"
#include "json_text_internal.h"
#include "map_level_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "rules_template.h"

// the bytes that a name of LDtk can have
#define LEVEL_NAME_BYTES "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
// the templates of the ruleset, in its order
#define LEVEL_PUT_PROJECT 0u
#define LEVEL_PUT_LAYER_DEFINITION 1u
#define LEVEL_PUT_ENTITY_DEFINITION 2u
#define LEVEL_PUT_TILESET_DEFINITION 3u
#define LEVEL_PUT_TILE_DATA 4u
#define LEVEL_PUT_FIELD_DEFINITION 5u
#define LEVEL_PUT_END 6u
#define LEVEL_PUT_LEVEL 7u
#define LEVEL_PUT_LAYER 8u
#define LEVEL_PUT_TILE 9u
#define LEVEL_PUT_ENTITY 10u
#define LEVEL_PUT_FIELD_NONE 11u
#define LEVEL_PUT_FIELD_NUMBER 12u
#define LEVEL_PUT_FIELD_TEXT 13u
#define LEVEL_PUT_FIELD_TILE 14u
#define LEVEL_PUT_FIELD_REFERENCE 15u
#define LEVEL_PUTS 16u
// the names of their values
#define LEVEL_GIVE_NAME 0u
#define LEVEL_GIVE_DOC 1u
#define LEVEL_GIVE_TYPE 2u
#define LEVEL_GIVE_UID 3u
#define LEVEL_GIVE_NEXT 4u
#define LEVEL_GIVE_SIZE 5u
#define LEVEL_GIVE_X 6u
#define LEVEL_GIVE_Y 7u
#define LEVEL_GIVE_WIDTH 8u
#define LEVEL_GIVE_HEIGHT 9u
#define LEVEL_GIVE_COLUMNS 10u
#define LEVEL_GIVE_ROWS 11u
#define LEVEL_GIVE_OPACITY 12u
#define LEVEL_GIVE_ACROSS 13u
#define LEVEL_GIVE_DOWN 14u
#define LEVEL_GIVE_PIVOT 15u
#define LEVEL_GIVE_TILESET 16u
#define LEVEL_GIVE_IMAGE 17u
#define LEVEL_GIVE_SPACING 18u
#define LEVEL_GIVE_MARGIN 19u
#define LEVEL_GIVE_TILE 20u
#define LEVEL_GIVE_DATA 21u
#define LEVEL_GIVE_DEFINITION 22u
#define LEVEL_GIVE_DISPLAY 23u
#define LEVEL_GIVE_LINK 24u
#define LEVEL_GIVE_ALLOWED 25u
#define LEVEL_GIVE_EDITOR 26u
#define LEVEL_GIVE_COLOR 27u
#define LEVEL_GIVE_VISIBLE 28u
#define LEVEL_GIVE_LEVEL_UID 29u
#define LEVEL_GIVE_LEFT 30u
#define LEVEL_GIVE_TOP 31u
#define LEVEL_GIVE_FLIP 32u
#define LEVEL_GIVE_PLACE 33u
#define LEVEL_GIVE_VALUE 34u
#define LEVEL_GIVE_NUMBER 35u
#define LEVEL_GIVE_PROJECT 36u
#define LEVEL_GIVE_WORLD 37u
#define LEVEL_GIVE_LEVEL 38u
#define LEVEL_GIVE_LAYER 39u
#define LEVEL_GIVE_ENTITY 40u
#define LEVEL_GIVES 41u

// The tables of the ruleset after those two: what an id belongs to, and then the words for each kind of a field
#define LEVEL_TABLE_OWNER 2u
#define LEVEL_TABLE_TYPE 3u
#define LEVEL_TABLE_DEFINITION 4u
#define LEVEL_TABLE_DISPLAY 5u
#define LEVEL_TABLE_LINK 6u
#define LEVEL_TABLE_ALLOWED 7u
#define LEVEL_TABLE_EDITOR 8u
#define LEVEL_TABLES 9u
#define LEVEL_KINDS 8u

// what an id of LDtk belongs to. Each kind counts its own numbers
#define LEVEL_ID_PROJECT 0u
#define LEVEL_ID_WORLD 1u
#define LEVEL_ID_LEVEL 2u
#define LEVEL_ID_LAYER 3u
#define LEVEL_ID_ENTITY 4u
#define LEVEL_IDS 5u

// The values that this file puts out by itself: an id, a name, and a name with its number. Then come the value of a
// field, the number of its editor, and the lines of a tile
#define LEVEL_OWN_ID TEMPLATE_OWN
#define LEVEL_OWN_NAME (TEMPLATE_OWN + 1u)
#define LEVEL_OWN_TWICE (TEMPLATE_OWN + 2u)
#define LEVEL_OWN_VALUE (TEMPLATE_OWN + 3u)
#define LEVEL_OWN_NUMBER (TEMPLATE_OWN + 4u)
#define LEVEL_OWN_LINES (TEMPLATE_OWN + 5u)

static void level_put(const Level *level, const char *text)
{
    mmgr_line_put(level->out, text);
}

static void level_number(const Level *level, double number)
{
    mmgr_line_general(level->out, number, 15u, 0u, EMBED_FALSE);
}

// the text `text` of the map in quotes, as a text of a JSON file
static void level_text(const Level *level, StatementWord text)
{
    mmgr_line_ch(level->out, '"');
    map_carry_json_put(level->out, text);
    mmgr_line_ch(level->out, '"');
}

// the word `code` of the table `table` of the ruleset
static const char *level_table_word(const Level *level, unsigned int table, unsigned int code)
{
    return level->made->rules.words[table].words[code];
}

// An id in the form of LDtk from the name of the level, the word `kind` and the number `number`
static void level_iid(const Level *level, StatementWord kind, unsigned int number)
{
    Blake3 digest;
    unsigned char bytes[BLAKE3_BYTES];
    blake3_begun(&digest);
    blake3_taken(&digest, level->args->name,
                 EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = level->args->name, .cap = REDDO2D_CHAIN_BYTES));
    blake3_taken(&digest, kind.text, kind.length);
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

// the id of the thing `number` of the kind `kind`, a LEVEL_ID_*, as the value `name`
static TemplateGiven level_id(const Level *level, unsigned int name, unsigned int kind, unsigned int number)
{
    return (TemplateGiven){.name = name,
                           .kind = LEVEL_OWN_ID,
                           .number = (double)number,
                           .text = statement_word_of(level_table_word(level, LEVEL_TABLE_OWNER, kind))};
}

// the name `word` of the thing `uid`
static TemplateGiven level_named(StatementWord word, int twice, unsigned int uid)
{
    return (TemplateGiven){
        .name = LEVEL_GIVE_NAME, .kind = twice ? LEVEL_OWN_TWICE : LEVEL_OWN_NAME, .number = (double)uid, .text = word};
}

// the text of the map for a name that has another form in LDtk, as one with its number has where `twice` is 1
static TemplateGiven level_doc(StatementWord word, int twice)
{
    char name[REDDO2D_CHAIN_BYTES];
    const unsigned int length = level_name(name, word);
    const int other = twice || (length != word.length) ||
                      (EMBED_CALL(memor.cmp, MemoriaCfg, .src = name, .other = word.text, .bytes = length) != 0);
    return template_where(other, template_text(LEVEL_GIVE_DOC, word));
}

// whether a thing before the one at `at` has the same name, and thus the number of this one goes to its name
static int level_tileset_twice(const Level *level, unsigned int at)
{
    int twice = 0;
    for (unsigned int each = 0u; !twice && (each < at); each += 1u)
    {
        twice = level_name_same(level->tilesets[each].name, level->tilesets[at].name);
    }
    return twice;
}

static int level_layer_twice(const Level *level, unsigned int at, unsigned int uid, unsigned int first)
{
    int twice = uid != first;
    for (unsigned int each = 0u; !twice && (each < at); each += 1u)
    {
        twice = level_name_same(level->layers[each].name, level->layers[at].name);
    }
    return twice;
}

static int level_type_twice(const Level *level, unsigned int at)
{
    int twice = 0;
    for (unsigned int each = 0u; !twice && (each < at); each += 1u)
    {
        twice = level_name_same(level->types[each].name, level->types[at].name);
    }
    return twice;
}

static int level_field_twice(const Level *level, unsigned int at)
{
    const LevelDefinition *const own = &level->definitions[at];
    int twice = 0;
    // the definitions of one entity are next to each other
    for (unsigned int left = at; !twice && (left > 0u) && (level->definitions[left - 1u].owner == own->owner);
         left -= 1u)
    {
        twice = level_name_same(level->definitions[left - 1u].word, own->word);
    }
    return twice;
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

// the values of this file onto the project
static void level_own_put(const void *context, const TemplateGiven *given, VerbaLinea *out)
{
    const Level *const level = (const Level *)context;
    (void)out;
    switch (given->kind)
    {
    case LEVEL_OWN_ID:
        // a number of a thing is a count, which a double holds
        level_iid(level, given->text, (unsigned int)given->number);
        break;
    case LEVEL_OWN_NAME:
    case LEVEL_OWN_TWICE:
        level_name_put(level, given->text, given->kind == LEVEL_OWN_TWICE, (unsigned int)given->number);
        break;
    case LEVEL_OWN_VALUE:
    case LEVEL_OWN_NUMBER:
        level_value_put(level, (const LevelField *)given->thing, given->kind == LEVEL_OWN_NUMBER);
        break;
    default:
        level_raw_put(level, given->text);
        break;
    }
}

// the template `which` at the depth `depth` with the `count` values at `given`
static void level_template_put(const Level *level, unsigned int which, unsigned int depth, const TemplateGiven *given,
                               unsigned int count)
{
    rules_template_put(&(TemplatePutCfg){.templates = level->made,
                                         .which = which,
                                         .depth = depth,
                                         .given = given,
                                         .count = count,
                                         .out = level->out,
                                         .own = level_own_put,
                                         .context = level});
}

// the definitions of the fields of `owner` at the depth `depth`
static void level_fields_defined(const Level *level, unsigned int owner, unsigned int depth)
{
    for (unsigned int at = 0u; at < level->definitions_count; at += 1u)
    {
        const LevelDefinition *const own = &level->definitions[at];
        if (own->owner != owner)
        {
            continue;
        }
        const int tile = own->kind == LEVEL_TILE;
        const int twice = level_field_twice(level, at);
        const TemplateGiven given[] = {
            level_named(own->word, twice, own->uid),
            level_doc(own->word, twice),
            template_word(LEVEL_GIVE_TYPE, level_table_word(level, LEVEL_TABLE_TYPE, own->kind)),
            template_number(LEVEL_GIVE_UID, own->uid),
            template_word(LEVEL_GIVE_DEFINITION, level_table_word(level, LEVEL_TABLE_DEFINITION, own->kind)),
            template_word(LEVEL_GIVE_DISPLAY, level_table_word(level, LEVEL_TABLE_DISPLAY, own->kind)),
            template_word(LEVEL_GIVE_LINK, level_table_word(level, LEVEL_TABLE_LINK, own->kind)),
            template_word(LEVEL_GIVE_ALLOWED, level_table_word(level, LEVEL_TABLE_ALLOWED, own->kind)),
            template_where(tile, template_number(LEVEL_GIVE_TILESET, tile ? level->tilesets[own->tileset].uid : 0u))};
        level_template_put(level, LEVEL_PUT_FIELD_DEFINITION, depth, given,
                           EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
    }
}

// The field of the definition `at` with its value and that of its editor. EMBED_NULL is no value
static void level_field_put(const Level *level, unsigned int at, const LevelField *field, unsigned int depth)
{
    const LevelDefinition *const own = &level->definitions[at];
    unsigned int which = 0u;
    const LevelObject *const referred =
        ((field != EMBED_NULL) && (field->kind == LEVEL_REFERENCE)) ? level_referred(level, field, &which) : EMBED_NULL;
    const int none = (field == EMBED_NULL) || (!field->numbered && (field->value.text == EMBED_NULL)) ||
                     ((field->kind == LEVEL_REFERENCE) && (referred == EMBED_NULL));
    // the kind of the field tells the value of its editor, and that of the definition tells the type
    const unsigned int editor = none ? own->kind : field->kind;
    TemplateGiven given[10] = {level_named(own->word, level_field_twice(level, at), own->uid),
                               template_word(LEVEL_GIVE_TYPE, level_table_word(level, LEVEL_TABLE_TYPE, own->kind)),
                               template_number(LEVEL_GIVE_UID, own->uid),
                               template_word(LEVEL_GIVE_EDITOR, level_table_word(level, LEVEL_TABLE_EDITOR, editor))};
    unsigned int count = 4u;
    unsigned int put = LEVEL_PUT_FIELD_NONE;
    if (!none && (field->kind == LEVEL_TILE))
    {
        const LevelTileset *const tileset = &level->tilesets[field->tileset];
        unsigned int x = 0u;
        unsigned int y = 0u;
        // the number is a gid
        (void)level_tile(tileset, (embed_u32)field->number, &x, &y);
        given[count++] = template_number(LEVEL_GIVE_TILESET, tileset->uid);
        given[count++] = template_number(LEVEL_GIVE_X, x);
        given[count++] = template_number(LEVEL_GIVE_Y, y);
        given[count++] = template_number(LEVEL_GIVE_WIDTH, tileset->single ? tileset->width : tileset->size);
        given[count++] = template_number(LEVEL_GIVE_HEIGHT, tileset->single ? tileset->height : tileset->size);
        put = LEVEL_PUT_FIELD_TILE;
    }
    else if (!none && (referred != EMBED_NULL))
    {
        given[count++] = level_id(level, LEVEL_GIVE_ENTITY, LEVEL_ID_ENTITY, which);
        given[count++] = level_id(level, LEVEL_GIVE_LAYER, LEVEL_ID_LAYER, level->layers[referred->layer].uid);
        given[count++] = level_id(level, LEVEL_GIVE_LEVEL, LEVEL_ID_LEVEL, 0u);
        given[count++] = level_id(level, LEVEL_GIVE_WORLD, LEVEL_ID_WORLD, 0u);
        put = LEVEL_PUT_FIELD_REFERENCE;
    }
    else if (!none)
    {
        const int number = (field->kind == LEVEL_INT) || (field->kind == LEVEL_FLOAT) || (field->kind == LEVEL_COLOR);
        given[count++] = (TemplateGiven){.name = LEVEL_GIVE_VALUE, .kind = LEVEL_OWN_VALUE, .thing = field};
        given[count++] = (TemplateGiven){.name = LEVEL_GIVE_NUMBER, .kind = LEVEL_OWN_NUMBER, .thing = field};
        put = number ? LEVEL_PUT_FIELD_NUMBER : LEVEL_PUT_FIELD_TEXT;
    }
    level_template_put(level, put, depth, given, count);
}

// The fields of the object `object` of the entity `owner`, or of the level where both are REDDO2D_NONE. `next` is the
// place of the first field of the object, and that after them goes into it
static void level_fields_put(const Level *level, unsigned int object, unsigned int owner, unsigned int *next,
                             unsigned int depth)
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
        level_field_put(level, at, has ? field : EMBED_NULL, depth);
        *next += has ? 1u : 0u;
        // a template can have a shape that the object has too, and the first one stays
        while (has && (*next < level->fields_count) && (level->fields[*next].object == object) &&
               (level->fields[*next].definition == at))
        {
            *next += 1u;
        }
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
            // the id of a tile is below that of the next tileset
            const TemplateGiven given[] = {
                template_number(LEVEL_GIVE_TILE, level_tile(tileset, tileset->first + (embed_u32)tile, &x, &y)),
                {.name = LEVEL_GIVE_DATA,
                 .kind = LEVEL_OWN_LINES,
                 .text = {cfg->text + from, (statement.next - 1u) - from}}};
            level_template_put(level, LEVEL_PUT_TILE_DATA, 3u, given, 2u);
        }
        from = (depth == 1u) ? 0u : from;
    }
}

// the path of the image of `tileset` from the project, into the REDDO2D_CHAIN_BYTES bytes at `path`
static StatementWord level_image_path(const LevelTileset *tileset, char *path)
{
    VerbaLinea line = mmgr_line_over(path, REDDO2D_CHAIN_BYTES);
    const char *const slash = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = tileset->folder.text,
                                         .cap = tileset->folder.length, .byte = '/');
    // the mark lies inside the path
    (void)mmgr_line_put_n(&line, tileset->folder.text,
                          (slash != EMBED_NULL) ? (embed_word)((slash - tileset->folder.text) + 1) : 0u);
    (void)mmgr_line_put_n(&line, tileset->image.text, tileset->image.length);
    return (StatementWord){path, (unsigned int)mmgr_line_finish(&line)};
}

static void level_tilesets_put(Level *level)
{
    for (unsigned int at = 0u; at < level->tilesets_count; at += 1u)
    {
        const LevelTileset *const tileset = &level->tilesets[at];
        char path[REDDO2D_CHAIN_BYTES];
        const TemplateGiven given[] = {level_named(tileset->name, level_tileset_twice(level, at), tileset->uid),
                                       template_number(LEVEL_GIVE_COLUMNS, tileset->wide),
                                       template_number(LEVEL_GIVE_ROWS, tileset->down),
                                       template_number(LEVEL_GIVE_UID, tileset->uid),
                                       template_text(LEVEL_GIVE_IMAGE, level_image_path(tileset, path)),
                                       template_number(LEVEL_GIVE_WIDTH, tileset->width),
                                       template_number(LEVEL_GIVE_HEIGHT, tileset->height),
                                       template_number(LEVEL_GIVE_SIZE, tileset->size),
                                       template_number(LEVEL_GIVE_SPACING, tileset->spacing),
                                       template_number(LEVEL_GIVE_MARGIN, tileset->margin)};
        level_template_put(level, LEVEL_PUT_TILESET_DEFINITION, 2u, given,
                           EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
        level_customs_put(level, tileset);
        level_template_put(level, LEVEL_PUT_END, 2u, EMBED_NULL, 0u);
    }
}

// the type of `layer`, which has entities or tiles
static TemplateGiven level_layer_type(const LevelLayer *layer)
{
    return template_word(LEVEL_GIVE_TYPE, map_word_at(layer->objects ? MAP_WORD_TYPE_ENTITIES : MAP_WORD_TYPE_TILES));
}

// The definition of the layer `at` for the tileset at `which`, REDDO2D_NONE for a layer of entities
static void level_layer_defined(const Level *level, unsigned int at, unsigned int which, unsigned int uid,
                                unsigned int first)
{
    const LevelLayer *const layer = &level->layers[at];
    const LevelTileset *const tileset = (which != REDDO2D_NONE) ? &level->tilesets[which] : EMBED_NULL;
    const int twice = level_layer_twice(level, at, uid, first);
    const TemplateGiven given[] = {
        level_named(layer->name, twice, uid), level_doc(layer->name, twice), level_layer_type(layer),
        template_number(LEVEL_GIVE_UID, uid), template_number(LEVEL_GIVE_SIZE, level->size),
        template_number(LEVEL_GIVE_OPACITY, layer->opacity), template_number(LEVEL_GIVE_X, layer->x),
        template_number(LEVEL_GIVE_Y, layer->y),
        // LDtk has 0 for a layer that moves with the level, and Tiled has 1
        template_number(LEVEL_GIVE_ACROSS, 1.0 - layer->across), template_number(LEVEL_GIVE_DOWN, 1.0 - layer->down),
        // Tiled puts a tile of another size on the bottom of its cell
        template_where((tileset != EMBED_NULL) && (tileset->size != level->size),
                       template_number(LEVEL_GIVE_PIVOT, 1.0)),
        template_where(tileset != EMBED_NULL,
                       template_number(LEVEL_GIVE_TILESET, (tileset != EMBED_NULL) ? tileset->uid : 0u))};
    level_template_put(level, LEVEL_PUT_LAYER_DEFINITION, 2u, given, EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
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
    const unsigned int flip =
        (((gid & REDDO2D_MAP_FLIP_ACROSS) != 0u) ? 1u : 0u) | (((gid & REDDO2D_MAP_FLIP_DOWN) != 0u) ? 2u : 0u);
    const TemplateGiven given[] = {template_number(LEVEL_GIVE_X, column * level->size),
                                   template_number(LEVEL_GIVE_Y, row * level->size),
                                   template_number(LEVEL_GIVE_LEFT, x),
                                   template_number(LEVEL_GIVE_TOP, y),
                                   template_number(LEVEL_GIVE_FLIP, flip),
                                   template_number(LEVEL_GIVE_TILE, tile),
                                   template_number(LEVEL_GIVE_PLACE, (row * level->columns) + column)};
    level_template_put(level, LEVEL_PUT_TILE, 3u, given, EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
}

// the entity of the object `at`, whose fields begin at `next`
static void level_entity_put(const Level *level, unsigned int at, unsigned int *next)
{
    const LevelObject *const object = &level->objects[at];
    const LevelType *const type = &level->types[object->which];
    const double x = (double)(long long)((object->x < 0.0) ? (object->x - 0.5) : (object->x + 0.5));
    const double y = (double)(long long)((object->y < 0.0) ? (object->y - 0.5) : (object->y + 0.5));
    // an entity has a pixel at least
    const double width = (object->width >= 1.0) ? (double)(long long)(object->width + 0.5) : (double)level->size;
    const double height = (object->height >= 1.0) ? (double)(long long)(object->height + 0.5) : (double)level->size;
    const TemplateGiven given[] = {level_named(type->name, level_type_twice(level, object->which), type->uid),
                                   // LDtk cuts the part of a cell off
                                   template_number(LEVEL_GIVE_ACROSS, (double)(long long)(x / level->size)),
                                   template_number(LEVEL_GIVE_DOWN, (double)(long long)(y / level->size)),
                                   level_id(level, LEVEL_GIVE_ENTITY, LEVEL_ID_ENTITY, at),
                                   template_number(LEVEL_GIVE_WIDTH, width), template_number(LEVEL_GIVE_HEIGHT, height),
                                   template_number(LEVEL_GIVE_UID, type->uid), template_number(LEVEL_GIVE_X, x),
                                   template_number(LEVEL_GIVE_Y, y)};
    level_template_put(level, LEVEL_PUT_ENTITY, 3u, given, EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
    level_fields_put(level, at, object->which, next, 4u);
    level_template_put(level, LEVEL_PUT_END, 3u, EMBED_NULL, 0u);
}

// The layer `at` of the level for the tileset at `which`. `object` and `next` are the first object of the layer and its
// first field
static unsigned int level_layer_put(Level *level, unsigned int at, unsigned int which, unsigned int uid,
                                    unsigned int first, unsigned int object, unsigned int next)
{
    const LevelLayer *const layer = &level->layers[at];
    const int tiled = which != REDDO2D_NONE;
    const StatementWord none = {"", 0u};
    char path[REDDO2D_CHAIN_BYTES];
    const TemplateGiven given[] = {
        level_named(layer->name, level_layer_twice(level, at, uid, first), uid),
        level_layer_type(layer),
        template_number(LEVEL_GIVE_COLUMNS, level->columns),
        template_number(LEVEL_GIVE_ROWS, level->rows),
        template_number(LEVEL_GIVE_SIZE, level->size),
        template_number(LEVEL_GIVE_OPACITY, layer->opacity),
        template_number(LEVEL_GIVE_X, layer->x),
        template_number(LEVEL_GIVE_Y, layer->y),
        template_where(tiled, template_number(LEVEL_GIVE_TILESET, tiled ? level->tilesets[which].uid : 0u)),
        template_where(tiled,
                       template_text(LEVEL_GIVE_IMAGE, tiled ? level_image_path(&level->tilesets[which], path) : none)),
        level_id(level, LEVEL_GIVE_LAYER, LEVEL_ID_LAYER, uid),
        template_number(LEVEL_GIVE_LEVEL_UID, level->uid),
        template_number(LEVEL_GIVE_UID, uid),
        template_word(LEVEL_GIVE_VISIBLE, statement_truth_word(layer->visible))};
    level_template_put(level, LEVEL_PUT_LAYER, 2u, given, EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
    const unsigned int answer = tiled ? level_tiles(level, at, level_tile_put, which) : REDDO2D_READ;
    for (unsigned int each = object;
         layer->objects && (each < level->objects_count) && (level->objects[each].layer == at); each += 1u)
    {
        level_entity_put(level, each, &next);
    }
    level_template_put(level, LEVEL_PUT_END, 2u, EMBED_NULL, 0u);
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

// the project from its tables
static unsigned int level_whole_put(Level *level)
{
    const double color = room_color(level->color, -1.0);
    const LevelField ground = {.kind = LEVEL_COLOR, .value = level->color};
    const TemplateGiven project[] = {level_id(level, LEVEL_GIVE_PROJECT, LEVEL_ID_PROJECT, 0u),
                                     template_number(LEVEL_GIVE_NEXT, (double)level->uid + 1.0),
                                     template_number(LEVEL_GIVE_SIZE, level->size),
                                     level_id(level, LEVEL_GIVE_WORLD, LEVEL_ID_WORLD, 0u)};
    level_template_put(level, LEVEL_PUT_PROJECT, 0u, project, EMBED_SIZEOF(project) / EMBED_SIZEOF(project[0]));
    unsigned int answer = level_layers_put(level, 1);
    for (unsigned int at = 0u; at < level->types_count; at += 1u)
    {
        const LevelType *const type = &level->types[at];
        const int twice = level_type_twice(level, at);
        const TemplateGiven given[] = {level_named(type->name, twice, type->uid), level_doc(type->name, twice),
                                       template_number(LEVEL_GIVE_UID, type->uid),
                                       template_number(LEVEL_GIVE_WIDTH, type->width),
                                       template_number(LEVEL_GIVE_HEIGHT, type->height)};
        level_template_put(level, LEVEL_PUT_ENTITY_DEFINITION, 2u, given, EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
        level_fields_defined(level, at, 3u);
        level_template_put(level, LEVEL_PUT_END, 2u, EMBED_NULL, 0u);
    }
    level_tilesets_put(level);
    level_fields_defined(level, REDDO2D_NONE, 2u);
    level_template_put(level, LEVEL_PUT_END, 1u, EMBED_NULL, 0u);
    const TemplateGiven own[] = {
        level_named(statement_word_of(level->args->name), 0, 0u),
        level_id(level, LEVEL_GIVE_LEVEL, LEVEL_ID_LEVEL, 0u),
        template_number(LEVEL_GIVE_UID, level->uid),
        template_number(LEVEL_GIVE_WIDTH, (double)level->columns * level->size),
        template_number(LEVEL_GIVE_HEIGHT, (double)level->rows * level->size),
        template_where(color >= 0.0,
                       (TemplateGiven){.name = LEVEL_GIVE_COLOR, .kind = LEVEL_OWN_VALUE, .thing = &ground})};
    level_template_put(level, LEVEL_PUT_LEVEL, 1u, own, EMBED_SIZEOF(own) / EMBED_SIZEOF(own[0]));
    unsigned int next = 0u;
    while ((next < level->fields_count) && (level->fields[next].object != REDDO2D_NONE))
    {
        next += 1u;
    }
    level_fields_put(level, REDDO2D_NONE, REDDO2D_NONE, &next, 2u);
    answer = (answer == REDDO2D_READ) ? level_layers_put(level, 0) : answer;
    level_template_put(level, LEVEL_PUT_END, 1u, EMBED_NULL, 0u);
    level_template_put(level, LEVEL_PUT_END, 0u, EMBED_NULL, 0u);
    return answer;
}

unsigned int level_project_put(Level *level)
{
    static const char s_ruleset[] = "ldtk_project";
    RulesTemplates made;
    unsigned int answer = rules_templates_begun(&made, s_ruleset, LEVEL_PUTS, LEVEL_GIVES, level->args->owner);
    int whole = (answer == REDDO2D_READ) && (made.rules.words_count == LEVEL_TABLES);
    for (unsigned int at = LEVEL_TABLE_OWNER; whole && (at < LEVEL_TABLES); at += 1u)
    {
        whole = made.rules.words[at].count == ((at == LEVEL_TABLE_OWNER) ? LEVEL_IDS : LEVEL_KINDS);
    }
    answer = (whole || (answer != REDDO2D_READ)) ? answer : REDDO2D_UNKNOWN;
    if (answer == REDDO2D_READ)
    {
        level->made = &made;
        level_numbered(level);
        answer = level_whole_put(level);
        level->made = EMBED_NULL;
    }
    rules_templates_ended(&made);
    return answer;
}
