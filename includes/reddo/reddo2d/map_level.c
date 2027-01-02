// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_level.c: the read of a map of Tiled for a new project of LDtk (map_level.h). The first walk counts the tilesets,
// the layers, the objects and the fields, and the second one fills their tables.
//
// LDtk counts the columns of a tileset from the size of its image (its class TilesetDef). A part of a tile at the right
// is a column there too. Tiled does not count that part. Thus a tile has another number in the project
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_level_internal.h"
#include "map_text_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

// the first gid of a tileset that a template alone names, past those of a map, and the space for each
#define LEVEL_OTHER_GID 0x08000000u
#define LEVEL_OTHER_STEP 0x00010000u
// the words between two numbers of a row
#define LEVEL_BETWEEN " ,\t"

const Room *level_room(Level *level, unsigned int source)
{
    level->reader.args = &level->sources[source].cfg;
    return &level->reader;
}

void level_noted(const Level *level, const char *text)
{
    const Reddo2dXml file = {.text = level->args->text, .length = level->args->length};
    VerbaLinea *const line = &level->args->notes_out->line;
    mmgr_line_decimal(line, EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &file, .at = level->at), 1u);
    mmgr_line_put(line, ": ");
    mmgr_line_put(line, command_line_message(text));
    mmgr_line_ch(line, '\n');
}

int level_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           ((one.length == 0u) ||
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0));
}

// the word of the code `code`, a MAP_WORD_* (map_words.h)
static StatementWord level_word(unsigned int code)
{
    const char *const text = map_word_at(code);
    // a word of a ruleset is below REDDO2D_CHAIN_BYTES
    return (StatementWord){
        text, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_CHAIN_BYTES)};
}

const LevelTileset *level_tileset(const Level *level, embed_u32 gid)
{
    unsigned int low = 0u;
    unsigned int high = level->tilesets_count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = level->tilesets[middle].first <= gid;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    const LevelTileset *const found = (low != 0u) ? &level->tilesets[low - 1u] : EMBED_NULL;
    return ((found != EMBED_NULL) && ((gid - found->first) < found->count)) ? found : EMBED_NULL;
}

unsigned int level_tile(const LevelTileset *tileset, embed_u32 gid, unsigned int *x, unsigned int *y)
{
    const unsigned int index = gid - tileset->first;
    const unsigned int column = tileset->single ? 0u : (index % tileset->columns);
    const unsigned int row = tileset->single ? 0u : (index / tileset->columns);
    *x = tileset->margin + (column * (tileset->size + tileset->spacing));
    *y = tileset->margin + (row * (tileset->size + tileset->spacing));
    return (row * tileset->wide) + column;
}

// The path `path` from the folder of the file `from` into `out` of REDDO2D_CHAIN_BYTES. A `../` at its start takes a
// folder away. The answer is the count of its bytes, 0 for a path past the bound
static unsigned int level_path(char *out, StatementWord from, StatementWord path)
{
    static const char s_up[] = "../";
    const unsigned int up = EMBED_SIZEOF(s_up) - 1u;
    StatementWord folder = from;
    const char *slash =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = folder.text, .cap = folder.length, .byte = '/');
    // each place lies inside the path
    folder.length = (slash != EMBED_NULL) ? (unsigned int)(slash - folder.text) : 0u;
    while ((folder.length != 0u) && (path.length > up) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = path.text, .other = s_up, .bytes = up) == 0))
    {
        path = (StatementWord){path.text + up, path.length - up};
        slash = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = folder.text, .cap = folder.length, .byte = '/');
        folder.length = (slash != EMBED_NULL) ? (unsigned int)(slash - folder.text) : 0u;
    }
    VerbaLinea line = mmgr_line_over(out, REDDO2D_CHAIN_BYTES);
    (void)mmgr_line_put_n(&line, folder.text, folder.length);
    mmgr_line_put(&line, (folder.length != 0u) ? "/" : "");
    (void)mmgr_line_put_n(&line, path.text, path.length);
    return (unsigned int)mmgr_line_finish(&line);
}

// The text of the file at `path` from the text `from` into `source`. The first call for a path loads it. The answer is
// REDDO2D_READ, REDDO2D_UNREAD for a file that does not read, REDDO2D_TEXT_LONG or REDDO2D_TOO_LARGE
static unsigned int level_source(Level *level, unsigned int from, StatementWord path, unsigned int *source)
{
    const unsigned int length = level_path(level->path, level->sources[from].path, path);
    if (length == 0u)
    {
        return REDDO2D_TEXT_LONG;
    }
    for (unsigned int at = 1u; at < level->sources_count; at += 1u)
    {
        if (level_same(level->sources[at].path, (StatementWord){level->path, length}))
        {
            *source = at;
            return (level->sources[at].bytes != EMBED_NULL) ? REDDO2D_READ : REDDO2D_UNREAD;
        }
    }
    if (level->sources_count == LEVEL_SOURCES)
    {
        return REDDO2D_TOO_LARGE;
    }
    char *const own = (char *)g_platform_guard->temporary_buf_alloc((embed_word)length + 1u, level->args->owner);
    if (own == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = own, .src = level->path, .bytes = (embed_word)length + 1u);
    embed_word size = 0u;
    LevelSource *const added = &level->sources[level->sources_count];
    *added = (LevelSource){.path = {own, length}};
    const int read =
        (level->args->file != EMBED_NULL) && level->args->file(level->args->context, own, &added->bytes, &size);
    added->bytes = read ? added->bytes : EMBED_NULL;
    // the caller gives a text below REDDO2D_FILE_BYTES
    added->cfg = (Reddo2dMapRoomCfg){
        .text = read ? added->bytes : "", .length = read ? (unsigned int)size : 0u, .owner = level->args->owner};
    *source = level->sources_count;
    level->sources_count += 1u;
    return read ? REDDO2D_READ : REDDO2D_UNREAD;
}

// The first statement of the text `source` with the word of the code `word` from the place `at` on, before the end of
// its root. 1, or 0 for none
static int level_found(Level *level, unsigned int source, unsigned int at, unsigned int word, RoomStatement *statement)
{
    unsigned int next = at;
    while (next < level->sources[source].cfg.length)
    {
        if (room_statement(level_room(level, source), next, statement) != REDDO2D_READ)
        {
            return 0;
        }
        if (room_is(statement, word))
        {
            return 1;
        }
        next = statement->next;
    }
    return 0;
}

// the number of the key with the code `key` as a count, 0 for one that is none
static unsigned int level_count(const RoomStatement *statement, unsigned int key)
{
    const double number = room_number(statement, key, 0.0);
    // the comparisons come first, and thus the cast holds the number
    return ((number >= 0.0) && (number <= (double)REDDO2D_MAP_GID)) ? (unsigned int)number : 0u;
}

// The size of the image of `tileset`, from the statement `statement`, or from the file where that has none
static void level_image_sized(Level *level, const RoomStatement *statement, LevelTileset *tileset)
{
    tileset->image = room_value(statement, MAP_WORD_SOURCE);
    tileset->width = level_count(statement, MAP_WORD_WIDTH);
    tileset->height = level_count(statement, MAP_WORD_HEIGHT);
    if (((tileset->width == 0u) || (tileset->height == 0u)) && (tileset->image.length != 0u) &&
        (level->args->image != EMBED_NULL) && (level_path(level->path, tileset->folder, tileset->image) != 0u) &&
        !level->args->image(level->args->context, level->path, &tileset->width, &tileset->height))
    {
        tileset->width = 0u;
        tileset->height = 0u;
    }
}

// `tileset` after those before it. The first walk counts it alone
static void level_tileset_added(Level *level, const LevelTileset *tileset)
{
    if (level->write)
    {
        level->tilesets[level->tilesets_count] = *tileset;
    }
    level->tilesets_count += 1u;
}

// The tileset of the text `source` at the statement `statement`, whose first gid is `first`. A tileset of images has
// one for each of them. The place after the tileset goes into `next`
static unsigned int level_tileset_read(Level *level, unsigned int source, const RoomStatement *statement,
                                       unsigned int first, unsigned int *next)
{
    const unsigned int across = level_count(statement, MAP_WORD_TILEWIDTH);
    const unsigned int down = level_count(statement, MAP_WORD_TILEHEIGHT);
    LevelTileset own = {.first = first,
                        .count = level_count(statement, MAP_WORD_TILECOUNT),
                        .columns = level_count(statement, MAP_WORD_COLUMNS),
                        .size = across,
                        .spacing = level_count(statement, MAP_WORD_SPACING),
                        .margin = level_count(statement, MAP_WORD_MARGIN),
                        .source = source,
                        .at = statement->at,
                        .name = room_value(statement, MAP_WORD_NAME),
                        .folder = level->sources[source].path};
    unsigned int depth = statement->body ? 1u : 0u;
    unsigned int tile = REDDO2D_NONE;
    *next = statement->next;
    int whole = 0;
    while ((depth != 0u) && (*next < level->sources[source].cfg.length))
    {
        RoomStatement inside;
        const unsigned int answer = room_statement(level_room(level, source), *next, &inside);
        if (answer != REDDO2D_READ)
        {
            return answer;
        }
        *next = inside.next;
        if (room_is(&inside, MAP_WORD_END))
        {
            depth -= 1u;
            continue;
        }
        tile = ((depth == 1u) && room_is(&inside, MAP_WORD_TILE)) ? level_count(&inside, MAP_WORD_ID) : tile;
        if (room_is(&inside, MAP_WORD_IMAGE) && (depth <= 2u))
        {
            level_image_sized(level, &inside, &own);
            whole = whole || (depth == 1u);
        }
        if (room_is(&inside, MAP_WORD_IMAGE) && (depth == 2u) && (own.width != 0u) && (own.height != 0u))
        {
            // an image of its own is a tileset with one tile, of the size of a tile of the map where it is larger
            LevelTileset single = own;
            const unsigned int side = (own.width < own.height) ? own.width : own.height;
            single.first = first + tile;
            single.count = 1u;
            single.columns = 1u;
            single.spacing = 0u;
            single.margin = 0u;
            single.single = 1;
            single.size = (own.width == own.height) ? side : ((side < level->size) ? side : level->size);
            single.name = room_sprite(own.image);
            level_tileset_added(level, &single);
        }
        depth += inside.body ? 1u : 0u;
    }
    if (whole)
    {
        const unsigned int step = across + own.spacing;
        // a tileset with its columns gives the size that its image has at least
        const unsigned int rows =
            ((own.columns != 0u) && (own.count != 0u)) ? (((own.count + own.columns) - 1u) / own.columns) : 0u;
        const int sized = (own.width != 0u) && (own.height != 0u);
        own.width = (sized || (rows == 0u)) ? own.width : (((own.columns * step) - own.spacing) + (own.margin * 2u));
        own.height = (sized || (rows == 0u)) ? own.height : (((rows * step) - own.spacing) + (own.margin * 2u));
        const unsigned int counted =
            ((step != 0u) && (own.width > own.margin)) ? (((own.width - own.margin) + own.spacing) / step) : 0u;
        own.columns = (own.columns != 0u) ? own.columns : counted;
        own.count = (own.count != 0u) ? own.count
                                      : (own.columns * (((step != 0u) && (own.height > own.margin))
                                                            ? (((own.height - own.margin) + own.spacing) / step)
                                                            : 0u));
        const int known = (own.columns != 0u) && (own.count != 0u);
        const int square = (across == down) && (across != 0u) && known;
        level_tileset_added(level, &own);
        if (!square && level->write)
        {
            level_noted(level, known ? "reddo2d.note.tileset-square" : "reddo2d.note.tileset-image-unread");
            level->tilesets_count -= 1u;
        }
    }
    return REDDO2D_READ;
}

// The tileset of the statement `statement` of the map. One in a file of its own comes from there
static unsigned int level_tileset_begun(Level *level, const RoomStatement *statement, unsigned int *next)
{
    const unsigned int first = level_count(statement, MAP_WORD_FIRSTGID);
    const StatementWord path = room_value(statement, MAP_WORD_SOURCE);
    unsigned int source = 0u;
    if (path.length == 0u)
    {
        return level_tileset_read(level, 0u, statement, first, next);
    }
    const unsigned int answer = level_source(level, 0u, path, &source);
    RoomStatement root;
    if (answer != REDDO2D_READ)
    {
        if ((answer == REDDO2D_UNREAD) && level->write)
        {
            level_noted(level, "reddo2d.note.tileset-file-unread");
        }
        return (answer == REDDO2D_UNREAD) ? REDDO2D_READ : answer;
    }
    unsigned int inside = 0u;
    return level_found(level, source, 0u, MAP_WORD_TILESET, &root)
               ? level_tileset_read(level, source, &root, first, &inside)
               : REDDO2D_NO_HEAD;
}

// The field `name` after the prefix `prefix`. The caller gives it its value
static LevelField *level_field_added(Level *level, unsigned int object, unsigned int kind, const char *prefix,
                                     StatementWord name)
{
    LevelField *field = &level->spare;

    if (level->write)
    {
        VerbaLinea *const line = &level->words.line;
        // the names are below REDDO2D_FILE_BYTES, the bound of their text
        const unsigned int from = (unsigned int)statement_put_bytes(line);
        mmgr_line_put(line, prefix);
        (void)mmgr_line_put_n(line, name.text, name.length);
        field = &level->fields[level->fields_count];
        *field = (LevelField){.object = object,
                              .owner = REDDO2D_NONE,
                              .name = from,
                              .length = (unsigned int)statement_put_bytes(line) - from,
                              .kind = kind,
                              .tileset = REDDO2D_NONE,
                              .each = level->fields_count};
    }
    level->fields_count += 1u;
    return field;
}

// the field of `object` for the part of Tiled with the code `name`, with the word `value`
static void level_text_added(Level *level, unsigned int object, unsigned int kind, unsigned int name,
                             StatementWord value)
{
    level_field_added(level, object, kind, map_word_at(MAP_WORD_TILED), level_word(name))->value = value;
}

// that field for a mark that is there or not
static void level_truth_added(Level *level, unsigned int object, unsigned int name, int truth)
{
    const char *const word = statement_truth_word(truth);
    level_text_added(level, object, LEVEL_BOOL, name,
                     (StatementWord){word, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word,
                                                                    .cap = REDDO2D_CHAIN_BYTES)});
}

// that field with the number `number`
static void level_number_added(Level *level, unsigned int object, unsigned int name, double number)
{
    LevelField *const field =
        level_field_added(level, object, LEVEL_FLOAT, map_word_at(MAP_WORD_TILED), level_word(name));
    field->numbered = 1;
    field->number = number;
}

// The kind of the field for the property `statement` with the value `value`. A value that does not read as its type is
// a text, and so is a color with an alpha, which LDtk does not have
static unsigned int level_kind(const RoomStatement *statement, StatementWord value)
{
    // the kind of each type of MAP_WORDS_PROPERTY
    static const unsigned int s_kinds[] = {LEVEL_INT,  LEVEL_FLOAT, LEVEL_BOOL,
                                           LEVEL_PATH, LEVEL_COLOR, LEVEL_REFERENCE};
    const unsigned int type = map_words_code(MAP_WORDS_PROPERTY, room_value(statement, MAP_WORD_TYPE));
    const unsigned int kind =
        (type < (EMBED_SIZEOF(s_kinds) / EMBED_SIZEOF(s_kinds[0]))) ? s_kinds[type] : LEVEL_STRING;
    double number = 0.0;
    const int reads = statement_number(value, &number) == REDDO2D_READ;
    if ((kind == LEVEL_INT) || (kind == LEVEL_FLOAT) || (kind == LEVEL_REFERENCE))
    {
        return reads ? kind : LEVEL_STRING;
    }
    if (kind == LEVEL_BOOL)
    {
        return (statement_word_is(value, statement_truth_word(1)) || statement_word_is(value, statement_truth_word(0)))
                   ? kind
                   : LEVEL_STRING;
    }
    if (kind == LEVEL_COLOR)
    {
        const double color = room_color(value, -1.0);
        return ((value.length == 0u) || (color >= 4278190080.0)) ? kind : LEVEL_STRING;
    }
    return kind;
}

// The properties of the text `source` from the place `from` on as fields of `object`, each with the prefix at `depth`.
// A property of a class or a list has its members, with its name before each of them. `own` has the properties that
// come before those of a template, REDDO2D_NONE for none. The answer is REDDO2D_READ, or a refusal
static unsigned int level_properties(Level *level, unsigned int source, unsigned int from, unsigned int object,
                                     unsigned int depth, unsigned int own)
{
    unsigned int answer = REDDO2D_READ;
    unsigned int next = from;
    unsigned int items = 0u;
    RoomStatement inside;
    while ((answer == REDDO2D_READ) && (next != REDDO2D_NONE) && (next < level->sources[source].cfg.length))
    {
        answer = room_statement(level_room(level, source), next, &inside);
        if ((answer != REDDO2D_READ) || room_is(&inside, MAP_WORD_END))
        {
            break;
        }
        next = inside.next;
        const int item = room_is(&inside, MAP_WORD_ITEM);
        if (!item && !room_is(&inside, MAP_WORD_PROPERTY))
        {
            continue;
        }
        char number[REDDO2D_CHAIN_BYTES];
        VerbaLinea count = mmgr_line_over(number, EMBED_SIZEOF(number));
        mmgr_line_decimal(&count, items, 1u);
        const StatementWord index = {number, (unsigned int)mmgr_line_finish(&count)};
        const StatementWord name = item ? index : room_value(&inside, MAP_WORD_NAME);
        items += item ? 1u : 0u;
        // the place after the body, which comes first as the statement of a line of a text is no member
        unsigned int after = next;
        RoomStatement member;
        for (unsigned int deep = inside.body ? 1u : 0u; (deep != 0u) && (after < level->sources[source].cfg.length);)
        {
            answer = room_statement(level_room(level, source), after, &member);
            if (answer != REDDO2D_READ)
            {
                return answer;
            }
            deep = (deep + (member.body ? 1u : 0u)) - (room_is(&member, MAP_WORD_END) ? 1u : 0u);
            after = member.next;
        }
        // an object with the property has its own value and not that of the template
        RoomStatement other;
        StatementWord key;
        unsigned int each = own;
        int known = 0;
        while (!known && (each != REDDO2D_NONE) && room_property_next(level_room(level, 0u), &each, &other, &key))
        {
            known = level_same(room_value(&other, MAP_WORD_NAME), name);
        }
        if (known)
        {
            next = after;
            continue;
        }
        const StatementWord lines = inside.body ? map_carry_lines(level->sources[source].cfg.text,
                                                                  level->sources[source].cfg.length, inside.next)
                                                : (StatementWord){"", 0u};
        if (inside.body && (lines.length == 0u))
        {
            if ((depth + 1u) == LEVEL_DEPTH)
            {
                return REDDO2D_TOO_LARGE;
            }
            VerbaLinea line = mmgr_line_over(level->prefix[depth + 1u], REDDO2D_CHAIN_BYTES);
            mmgr_line_put(&line, level->prefix[depth]);
            (void)mmgr_line_put_n(&line, name.text, name.length);
            mmgr_line_ch(&line, '.');
            if (mmgr_line_finish(&line) == 0u)
            {
                return REDDO2D_TEXT_LONG;
            }
            const unsigned int members = room_properties(level_room(level, source), &inside);
            answer = level_properties(level, source, (members != REDDO2D_NONE) ? members : inside.next, object,
                                      depth + 1u, REDDO2D_NONE);
        }
        else
        {
            const StatementWord value = inside.body ? lines : room_value(&inside, MAP_WORD_VALUE);
            const unsigned int kind = inside.body ? LEVEL_STRING : level_kind(&inside, value);
            level_field_added(level, object, kind, level->prefix[depth], name)->value =
                ((kind == LEVEL_COLOR) && (value.length == 0u)) ? (StatementWord){EMBED_NULL, 0u} : value;
        }
        const StatementWord custom = room_value(&inside, MAP_WORD_PROPERTYTYPE);
        if (custom.length != 0u)
        {
            // the name of the type that the project of Tiled gives to the property
            char part[REDDO2D_CHAIN_BYTES];
            VerbaLinea line = mmgr_line_over(part, EMBED_SIZEOF(part));
            mmgr_line_put(&line, level->prefix[depth]);
            (void)mmgr_line_put_n(&line, name.text, name.length);
            mmgr_line_ch(&line, '.');
            if (mmgr_line_finish(&line) == 0u)
            {
                return REDDO2D_TEXT_LONG;
            }
            level_field_added(level, object, LEVEL_STRING, part, level_word(MAP_WORD_PROPERTYTYPE))->value = custom;
        }
        next = after;
    }
    return answer;
}

// The keys of the statement `statement` that are not in the table `known` as fields of the level, with the name of the
// thing before each. `name` is that name
static unsigned int level_keys(Level *level, const RoomStatement *statement, StatementWord name, unsigned int known)
{
    VerbaLinea line = mmgr_line_over(level->prefix[0], REDDO2D_CHAIN_BYTES);
    (void)mmgr_line_put_n(&line, name.text, name.length);
    mmgr_line_ch(&line, '.');
    if (mmgr_line_finish(&line) == 0u)
    {
        return REDDO2D_TEXT_LONG;
    }
    for (unsigned int at = 1u; (at + 1u) < statement->count; at += 2u)
    {
        if (!map_carry_listed(statement->words[at], known))
        {
            level_field_added(level, REDDO2D_NONE, LEVEL_STRING, level->prefix[0], statement->words[at])->value =
                statement->words[at + 1u];
        }
    }
    return REDDO2D_READ;
}

// The pixels of `number` that LDtk has, whole ones. Another number is a field of the level too
static double level_offset(Level *level, double number, unsigned int key)
{
    const double whole = (double)(long long)((number < 0.0) ? (number - 0.5) : (number + 0.5));
    if (whole != number)
    {
        LevelField *const field =
            level_field_added(level, REDDO2D_NONE, LEVEL_FLOAT, level->prefix[0], level_word(key));
        field->numbered = 1;
        field->number = number;
    }
    return whole;
}

// The layer or the group of the statement `statement` with what the group `outer` gives, into `layer`. Its other keys
// and its properties become fields of the level
static unsigned int level_layer_read(Level *level, const RoomStatement *statement, const LevelLayer *outer,
                                     LevelLayer *layer)
{
    StatementWord name = room_value(statement, MAP_WORD_NAME);
    name = (name.length != 0u) ? name : statement->words[0];
    *layer = (LevelLayer){.at = statement->at,
                          .columns = level_count(statement, MAP_WORD_WIDTH),
                          .objects = !room_is(statement, MAP_WORD_LAYER),
                          .visible = outer->visible && !statement_word_is(room_value(statement, MAP_WORD_VISIBLE), "0"),
                          .name = name,
                          .opacity = outer->opacity * room_number(statement, MAP_WORD_OPACITY, 1.0),
                          .x = outer->x + room_number(statement, MAP_WORD_OFFSETX, 0.0),
                          .y = outer->y + room_number(statement, MAP_WORD_OFFSETY, 0.0),
                          .across = outer->across * room_number(statement, MAP_WORD_PARALLAXX, 1.0),
                          .down = outer->down * room_number(statement, MAP_WORD_PARALLAXY, 1.0)};
    const unsigned int answer = level_keys(level, statement, name, MAP_WORDS_KNOWN_LAYER);
    return (answer == REDDO2D_READ) ? level_properties(level, 0u, room_properties(level_room(level, 0u), statement),
                                                       REDDO2D_NONE, 0u, REDDO2D_NONE)
                                    : answer;
}

// The gid `gid` of the text `source`, whose own tileset is the statement `tileset`, as one of the project
static embed_u32 level_template_gid(Level *level, unsigned int source, embed_u32 gid)
{
    RoomStatement tileset;
    const embed_u32 bare = gid & REDDO2D_MAP_GID;
    unsigned int file = 0u;
    unsigned int inside = 0u;
    if (!level_found(level, source, 0u, MAP_WORD_TILESET, &tileset) ||
        (level_source(level, source, room_value(&tileset, MAP_WORD_SOURCE), &file) != REDDO2D_READ))
    {
        return 0u;
    }
    const unsigned int first = level_count(&tileset, MAP_WORD_FIRSTGID);
    unsigned int found = REDDO2D_NONE;
    for (unsigned int at = 0u; level->write && (at < level->tilesets_count); at += 1u)
    {
        const LevelTileset *const each = &level->tilesets[at];
        const int is = (each->source == file) && (!each->single || (found == REDDO2D_NONE));
        found = (is && (found == REDDO2D_NONE)) ? each->first : found;
    }
    if (found == REDDO2D_NONE)
    {
        found = LEVEL_OTHER_GID + (level->others * LEVEL_OTHER_STEP);
        level->others += 1u;
        RoomStatement root;
        if (!level_found(level, file, 0u, MAP_WORD_TILESET, &root) ||
            (level_tileset_read(level, file, &root, found, &inside) != REDDO2D_READ))
        {
            return 0u;
        }
    }
    return (gid & ~REDDO2D_MAP_GID) | (found + (bare - first));
}

// The parts of the body of the object `object` that are no properties, as fields: its shape and its text
static unsigned int level_shape(Level *level, unsigned int source, const RoomStatement *statement, unsigned int object)
{
    unsigned int depth = statement->body ? 1u : 0u;
    unsigned int next = statement->next;
    while ((depth != 0u) && (next < level->sources[source].cfg.length))
    {
        RoomStatement inside;
        const unsigned int answer = room_statement(level_room(level, source), next, &inside);
        if (answer != REDDO2D_READ)
        {
            return answer;
        }
        next = inside.next;
        const int shape = (depth == 1u) && (map_words_code(MAP_WORDS_SHAPE, inside.words[0]) != REDDO2D_NONE);
        if (shape || ((depth == 1u) && (map_words_code(MAP_WORDS_LINE, inside.words[0]) != REDDO2D_NONE)))
        {
            // the field has the name of the shape
            const char *const is = statement_truth_word(1);
            const StatementWord truth = {
                is, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = is, .cap = REDDO2D_CHAIN_BYTES)};
            level_field_added(level, object, shape ? LEVEL_BOOL : LEVEL_STRING, map_word_at(MAP_WORD_TILED),
                              inside.words[0])
                ->value = shape ? truth : room_value(&inside, MAP_WORD_POINTS);
        }
        if ((depth == 1u) && room_is(&inside, MAP_WORD_TEXT))
        {
            const StatementWord rows =
                map_carry_lines(level->sources[source].cfg.text, level->sources[source].cfg.length, inside.next);
            level_text_added(level, object, LEVEL_STRING, MAP_WORD_TEXT, inside.body ? rows : (StatementWord){"", 0u});
            for (unsigned int at = 1u; (at + 1u) < inside.count; at += 2u)
            {
                level_field_added(level, object, LEVEL_STRING, map_word_at(MAP_WORD_TILED_TEXT), inside.words[at])
                    ->value = inside.words[at + 1u];
            }
        }
        depth = (depth + (inside.body ? 1u : 0u)) - (room_is(&inside, MAP_WORD_END) ? 1u : 0u);
    }
    return REDDO2D_READ;
}

// The place of an object with a tile in its box, by the word of its tileset. Tiled has the bottom left for no word
static void level_aligned(Level *level, const LevelTileset *tileset, LevelObject *object)
{
    RoomStatement statement;
    double across = 0.0;
    double down = 1.0;
    if (room_statement(level_room(level, tileset->source), tileset->at, &statement) == REDDO2D_READ)
    {
        const unsigned int place = map_words_code(MAP_WORDS_ALIGN, room_value(&statement, MAP_WORD_OBJECTALIGNMENT));
        // the places go in rows of three, from the top left one on
        across = (place != REDDO2D_NONE) ? ((double)(place % 3u) / 2.0) : across;
        down = (place != REDDO2D_NONE) ? ((double)(place / 3u) / 2.0) : down;
    }
    object->x -= across * object->width;
    object->y -= down * object->height;
}

// the tile `gid` of the object `object` as fields: the tile, and its flips
static void level_object_tile(Level *level, unsigned int object, embed_u32 gid)
{
    static const struct
    {
        embed_u32 bit;
        unsigned int name;
    } s_flips[] = {{REDDO2D_MAP_FLIP_ACROSS, MAP_WORD_FLIP_ACROSS},
                   {REDDO2D_MAP_FLIP_DOWN, MAP_WORD_FLIP_DOWN},
                   {REDDO2D_MAP_FLIP_DIAGONAL, MAP_WORD_FLIP_DIAGONAL}};
    const LevelTileset *const tileset = level->write ? level_tileset(level, gid & REDDO2D_MAP_GID) : EMBED_NULL;
    LevelField *const field =
        level_field_added(level, object, LEVEL_TILE, map_word_at(MAP_WORD_TILED), level_word(MAP_WORD_TILE));
    field->numbered = 1;
    field->number = (double)(gid & REDDO2D_MAP_GID);
    if (level->write && (tileset == EMBED_NULL))
    {
        // the gid stays as a number where its tileset is not in the project
        field->kind = LEVEL_INT;
        level_noted(level, "reddo2d.note.object-tileset");
    }
    // the tileset lies in the table
    field->tileset = (tileset != EMBED_NULL) ? (unsigned int)(tileset - level->tilesets) : REDDO2D_NONE;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_flips) / EMBED_SIZEOF(s_flips[0])); at += 1u)
    {
        if ((gid & s_flips[at].bit) != 0u)
        {
            level_truth_added(level, object, s_flips[at].name, 1);
        }
    }
}

// the object `object` of the last layer into the table, and its place as fields where LDtk has no such numbers
static void level_object_added(Level *level, const LevelObject *object)
{
    const struct
    {
        unsigned int name;
        double number;
        double least;
    } numbers[] = {{MAP_WORD_X, object->x, -1e15},
                   {MAP_WORD_Y, object->y, -1e15},
                   {MAP_WORD_WIDTH, object->width, 1.0},
                   {MAP_WORD_HEIGHT, object->height, 1.0}};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(numbers) / EMBED_SIZEOF(numbers[0])); at += 1u)
    {
        // the places of a map are far below 2^53
        if (((double)(long long)numbers[at].number != numbers[at].number) || (numbers[at].number < numbers[at].least))
        {
            level_number_added(level, level->objects_count, numbers[at].name, numbers[at].number);
        }
    }
    // the size of a tile comes with the second walk, and the first one thus counts each of the numbers
    level->fields_count += level->write ? 0u : 4u;
    if (level->write)
    {
        level->objects[level->objects_count] = *object;
        level->ids[level->objects_count] = (LevelId){object->id, level->objects_count};
    }
    level->objects_count += 1u;
}

// The object of the statement `statement` of the map. What it leaves out comes from its template
static unsigned int level_object_read(Level *level, const RoomStatement *statement)
{
    const unsigned int object = level->objects_count;
    const StatementWord path = room_value(statement, MAP_WORD_TEMPLATE);
    RoomStatement base;
    unsigned int source = 0u;
    unsigned int answer = REDDO2D_READ;
    int based = 0;
    if (path.length != 0u)
    {
        answer = level_source(level, 0u, path, &source);
        based = (answer == REDDO2D_READ) && level_found(level, source, 0u, MAP_WORD_OBJECT, &base);
        if (level->write && !based)
        {
            level_noted(level, "reddo2d.note.object-template");
        }
        answer = (answer == REDDO2D_UNREAD) ? REDDO2D_READ : answer;
        level_text_added(level, object, LEVEL_PATH, MAP_WORD_TEMPLATE, path);
    }
    base = based ? base : *statement;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const StatementWord words[] = {room_value(statement, MAP_WORD_TYPE), room_value(statement, MAP_WORD_CLASS),
                                   room_value(&base, MAP_WORD_TYPE),     room_value(&base, MAP_WORD_CLASS),
                                   room_value(statement, MAP_WORD_NAME), room_value(&base, MAP_WORD_NAME),
                                   level_word(MAP_WORD_TYPE_OBJECT)};
    StatementWord type = {"", 0u};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(words) / EMBED_SIZEOF(words[0])); at += 1u)
    {
        type = (type.length != 0u) ? type : words[at];
    }
    const StatementWord name = (words[4].length != 0u) ? words[4] : words[5];
    LevelObject own = {.layer = level->layers_count - 1u,
                       .id = level_count(statement, MAP_WORD_ID),
                       .type = type,
                       .x = room_number(statement, MAP_WORD_X, 0.0),
                       .y = room_number(statement, MAP_WORD_Y, 0.0),
                       .width = room_number(statement, MAP_WORD_WIDTH, room_number(&base, MAP_WORD_WIDTH, 0.0)),
                       .height = room_number(statement, MAP_WORD_HEIGHT, room_number(&base, MAP_WORD_HEIGHT, 0.0))};
    const double turn = room_number(statement, MAP_WORD_ROTATION, room_number(&base, MAP_WORD_ROTATION, 0.0));
    const int hidden = statement_word_is(room_value(statement, MAP_WORD_VISIBLE), "0") ||
                       ((room_value(statement, MAP_WORD_VISIBLE).length == 0u) &&
                        statement_word_is(room_value(&base, MAP_WORD_VISIBLE), "0"));
    if ((name.length != 0u) && !level_same(name, type))
    {
        level_text_added(level, object, LEVEL_STRING, MAP_WORD_NAME, name);
    }
    if (turn != 0.0)
    {
        level_number_added(level, object, MAP_WORD_ROTATION, turn);
    }
    if (hidden)
    {
        level_truth_added(level, object, MAP_WORD_VISIBLE, 0);
    }
    for (unsigned int at = 1u; (at + 1u) < statement->count; at += 2u)
    {
        if (!map_carry_listed(statement->words[at], MAP_WORDS_KNOWN_OBJECT))
        {
            level_field_added(level, object, LEVEL_STRING, map_word_at(MAP_WORD_TILED), statement->words[at])->value =
                statement->words[at + 1u];
        }
    }
    const double gids[2] = {room_number(statement, MAP_WORD_GID, 0.0),
                            based ? room_number(&base, MAP_WORD_GID, 0.0) : 0.0};
    const int held = (gids[0] >= 0.0) && (gids[0] <= 4294967295.0) && (gids[1] >= 0.0) && (gids[1] <= 4294967295.0);
    if (!held)
    {
        return REDDO2D_NUMBER;
    }
    // the comparisons above hold the gids
    embed_u32 gid = (embed_u32)gids[0];
    gid = ((gid == 0u) && (gids[1] >= 1.0)) ? level_template_gid(level, source, (embed_u32)gids[1]) : gid;
    if (gid != 0u)
    {
        level_object_tile(level, object, gid);
        const LevelTileset *const tileset = level->write ? level_tileset(level, gid & REDDO2D_MAP_GID) : EMBED_NULL;
        if (tileset != EMBED_NULL)
        {
            own.width = (own.width != 0.0) ? own.width : (double)(tileset->single ? tileset->width : tileset->size);
            own.height = (own.height != 0.0) ? own.height : (double)(tileset->single ? tileset->height : tileset->size);
            level_aligned(level, tileset, &own);
        }
    }
    level->prefix[0][0] = '\0';
    const unsigned int properties = room_properties(level_room(level, 0u), statement);
    answer = level_properties(level, 0u, properties, object, 0u, REDDO2D_NONE);
    answer = (answer == REDDO2D_READ) ? level_shape(level, 0u, statement, object) : answer;
    if (based && (answer == REDDO2D_READ))
    {
        answer =
            level_properties(level, source, room_properties(level_room(level, source), &base), object, 0u, properties);
        answer = (answer == REDDO2D_READ) ? level_shape(level, source, &base, object) : answer;
    }
    level_object_added(level, &own);
    return answer;
}

// The image `statement` of the last layer, an image layer, as an entity with the whole image as its tile
static void level_image_read(Level *level, const RoomStatement *statement)
{
    LevelTileset image = {.first = LEVEL_OTHER_GID + (level->others * LEVEL_OTHER_STEP),
                          .count = 1u,
                          .columns = 1u,
                          .at = statement->at,
                          .single = 1,
                          .folder = {"", 0u}};
    level_image_sized(level, statement, &image);
    image.name = room_sprite(image.image);
    const unsigned int side = (image.width < image.height) ? image.width : image.height;
    image.size = (side < level->size) ? side : level->size;
    if ((image.width == 0u) || (image.height == 0u) || (image.image.length == 0u))
    {
        if (level->write)
        {
            level_noted(level, "reddo2d.note.layer-image-unread");
        }
        return;
    }
    level->others += 1u;
    level_tileset_added(level, &image);
    level_object_tile(level, level->objects_count, image.first);
    level_object_added(level, &(LevelObject){.layer = level->layers_count - 1u,
                                             .type = level_word(MAP_WORD_TYPE_IMAGE),
                                             .width = (double)image.width,
                                             .height = (double)image.height});
}

// the numbers of the map in its first statement: REDDO2D_READ, or a refusal
static unsigned int level_head(Level *level, const RoomStatement *statement)
{
    const StatementWord way = room_value(statement, MAP_WORD_ORIENTATION);
    if (!room_is(statement, MAP_WORD_MAP))
    {
        return REDDO2D_NO_HEAD;
    }
    level->columns = level_count(statement, MAP_WORD_WIDTH);
    level->rows = level_count(statement, MAP_WORD_HEIGHT);
    level->size = level_count(statement, MAP_WORD_TILEWIDTH);
    level->color = room_value(statement, MAP_WORD_BACKGROUNDCOLOR);
    if (((way.length != 0u) && !statement_word_is(way, map_word_at(MAP_WORD_ORTHOGONAL))) ||
        statement_word_is(room_value(statement, MAP_WORD_INFINITE), "1") ||
        (level->size != level_count(statement, MAP_WORD_TILEHEIGHT)))
    {
        return REDDO2D_UNKNOWN;
    }
    if ((level->columns == 0u) || (level->rows == 0u) || (level->size == 0u))
    {
        return REDDO2D_NUMBER;
    }
    const unsigned int answer = level_keys(level, statement, level_word(MAP_WORD_MAP), MAP_WORDS_KNOWN_MAP);
    // the properties of the map are those of the level, with no name before them
    level->prefix[0][0] = '\0';
    return (answer == REDDO2D_READ) ? level_properties(level, 0u, room_properties(level_room(level, 0u), statement),
                                                       REDDO2D_NONE, 0u, REDDO2D_NONE)
                                    : answer;
}

// The walk over the map. The first one counts, and with `write` the second one fills the tables. The answer is
// REDDO2D_READ, or a refusal at the place of the project
static unsigned int level_walked(Level *level, int write)
{
    RoomStatement statement;
    unsigned int answer = REDDO2D_READ;
    unsigned int next = 0u;
    unsigned int depth = 0u;
    unsigned int groups = 0u;
    // the depth of the body of each group, and that of the last layer
    unsigned int depths[LEVEL_DEPTH];
    unsigned int inside = REDDO2D_NONE;
    int image = 0;
    int root = 0;
    level->write = write;
    level->tilesets_count = 0u;
    level->layers_count = 0u;
    level->objects_count = 0u;
    level->fields_count = 0u;
    level->others = 0u;
    level->groups[0] = (LevelLayer){.opacity = 1.0, .visible = 1, .across = 1.0, .down = 1.0};
    while ((answer == REDDO2D_READ) && (next < level->args->length))
    {
        level->at = next;
        answer = room_statement(level_room(level, 0u), next, &statement);
        next = statement.next;
        if ((answer != REDDO2D_READ) || (statement.count == 0u) || (!root && room_is(&statement, MAP_WORD_DOCTYPE)))
        {
            continue;
        }
        if (!root)
        {
            answer = level_head(level, &statement);
            root = 1;
            depth = 1u;
            continue;
        }
        if (room_is(&statement, MAP_WORD_END))
        {
            depth -= (depth != 0u) ? 1u : 0u;
            inside = ((inside != REDDO2D_NONE) && (depth < inside)) ? REDDO2D_NONE : inside;
            groups -= ((groups != 0u) && (depth < depths[groups])) ? 1u : 0u;
            continue;
        }
        const int group = room_is(&statement, MAP_WORD_GROUP);
        const int imaged = room_is(&statement, MAP_WORD_IMAGELAYER);
        // a layer lies in the map or in a group, and thus not in a layer or in a tile
        const int outer = inside == REDDO2D_NONE;
        if (outer && room_is(&statement, MAP_WORD_TILESET))
        {
            answer = level_tileset_begun(level, &statement, &next);
            continue;
        }
        if (outer &&
            (group || imaged || room_is(&statement, MAP_WORD_LAYER) || room_is(&statement, MAP_WORD_OBJECTGROUP)))
        {
            LevelLayer layer;
            answer = level_layer_read(level, &statement, &level->groups[groups], &layer);
            if (group && statement.body && (answer == REDDO2D_READ))
            {
                if ((groups + 1u) == LEVEL_DEPTH)
                {
                    return REDDO2D_TOO_LARGE;
                }
                groups += 1u;
                level->groups[groups] = layer;
                depths[groups] = depth + 1u;
            }
            if (!group && (answer == REDDO2D_READ))
            {
                layer.x = level_offset(level, layer.x, MAP_WORD_OFFSETX);
                layer.y = level_offset(level, layer.y, MAP_WORD_OFFSETY);
                if (level->write)
                {
                    level->layers[level->layers_count] = layer;
                }
                level->layers_count += 1u;
                image = imaged;
                inside = statement.body ? (depth + 1u) : inside;
            }
        }
        else if ((inside != REDDO2D_NONE) && (depth == inside) && room_is(&statement, MAP_WORD_OBJECT))
        {
            answer = level_object_read(level, &statement);
        }
        else if (image && (depth == inside) && room_is(&statement, MAP_WORD_IMAGE))
        {
            level_image_read(level, &statement);
        }
        depth += statement.body ? 1u : 0u;
    }
    return ((answer == REDDO2D_READ) && !root) ? REDDO2D_NO_HEAD : answer;
}

unsigned int level_tiles(Level *level, unsigned int layer, LevelTileTaken taken, unsigned int which)
{
    const LevelLayer *const own = &level->layers[layer];
    const char *const text = level->args->text;
    unsigned int next = statement_line(text, level->args->length, own->at).next;
    const unsigned int wide = (own->columns != 0u) ? own->columns : level->columns;
    unsigned int column = 0u;
    unsigned int row = 0u;
    int begun = 0;
    while (next < level->args->length)
    {
        const StatementLine line = statement_line(text, level->args->length, next);
        const int rowed = (line.length != 0u) &&
                          (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = line.text, .at = 0u) != EMBED_FALSE);
        // a layer with no data has no rows, and the next layer is not its own
        if ((begun && !rowed) || statement_begins(line, map_word_at(MAP_WORD_LAYER)) ||
            statement_begins(line, map_word_at(MAP_WORD_OBJECTGROUP)) ||
            statement_begins(line, map_word_at(MAP_WORD_IMAGELAYER)) ||
            statement_begins(line, map_word_at(MAP_WORD_GROUP)))
        {
            break;
        }
        next = line.next;
        begun = begun || rowed;
        unsigned int at = 0u;
        // a tile is a step, and a span jumps over the blanks between two of them
        while (rowed && (at < line.length))
        {
            const unsigned int length =
                (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text + at,
                                         .cap = line.length - at, .other = LEVEL_BETWEEN);
            double number = 0.0;
            if ((statement_number((StatementWord){line.text + at, length}, &number) != REDDO2D_READ) ||
                (number < 0.0) || (number > 4294967295.0))
            {
                return REDDO2D_NUMBER;
            }
            // the comparison above holds the gid
            if ((embed_u32)number != 0u)
            {
                taken(level, layer, column, row, (embed_u32)number, which);
            }
            const int last = (column + 1u) >= wide;
            column = last ? 0u : (column + 1u);
            row += last ? 1u : 0u;
            at += length;
            at += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = line.text + at, .cap = line.length - at,
                                           .other = LEVEL_BETWEEN);
        }
    }
    return REDDO2D_READ;
}

// the tile `gid` of a layer into the count of its tileset there
static void level_use_counted(Level *level, unsigned int layer, unsigned int column, unsigned int row, embed_u32 gid,
                              unsigned int which)
{
    const LevelTileset *const tileset = level_tileset(level, gid & REDDO2D_MAP_GID);
    const int inside = (column < level->columns) && (row < level->rows);
    const int own = (tileset != EMBED_NULL) && inside;
    (void)which;
    level->lost[0] += (tileset == EMBED_NULL) ? 1u : 0u;
    level->lost[1] += ((tileset != EMBED_NULL) && !inside) ? 1u : 0u;
    level->lost[2] += (own && ((gid & REDDO2D_MAP_FLIP_DIAGONAL) != 0u)) ? 1u : 0u;
    if (own)
    {
        // the tileset lies in the table
        level->uses[(layer * level->tilesets_count) + (unsigned int)(tileset - level->tilesets)] += 1u;
    }
}

// The tiles of the layer `layer` into the counts of its tilesets. A note tells each kind of tile that LDtk does not
// take as it is
static unsigned int level_layer_counted(Level *level, unsigned int layer)
{
    static const char *const s_notes[] = {"reddo2d.note.tiles-no-tileset", "reddo2d.note.tiles-outside",
                                          "reddo2d.note.tiles-turned"};
    level->at = level->layers[layer].at;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = level->lost, .val = 0, .bytes = EMBED_SIZEOF(level->lost));
    const unsigned int answer = level_tiles(level, layer, level_use_counted, 0u);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_notes) / EMBED_SIZEOF(s_notes[0])); at += 1u)
    {
        if (level->lost[at] != 0u)
        {
            char note[REDDO2D_CHAIN_BYTES];
            VerbaLinea line = mmgr_line_over(note, EMBED_SIZEOF(note));
            command_line_message_put(&(MessageCfg){.id = s_notes[at],
                                                   .out = &line,
                                                   .number_names = (const char *const[]){"count"},
                                                   .numbers = (const unsigned long long[]){level->lost[at]},
                                                   .number_count = 1u});
            (void)mmgr_line_finish(&line);
            level_noted(level, note);
        }
    }
    return answer;
}

unsigned int reddo2d_map_level_put(const Reddo2dMapLevelCfg *args)
{
    Level *const level = (Level *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(Level), args->owner);
    *args->line_out = 0u;
    if (level == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = level, .val = 0, .bytes = EMBED_SIZEOF(*level));
    level->args = args;
    level->out = &args->text_out->line;
    level->sources[0].cfg = (Reddo2dMapRoomCfg){.text = args->text, .length = args->length, .owner = args->owner};
    level->sources[0].path = (StatementWord){"", 0u};
    level->sources_count = 1u;
    platform_text_begun(&level->words, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    // a program with no words can not read a map
    unsigned int answer = map_words_ready() ? level_walked(level, 0) : REDDO2D_UNKNOWN;
    answer = ((answer == REDDO2D_READ) && (level->objects_count > REDDO2D_MAP_OBJECTS)) ? REDDO2D_TOO_LARGE : answer;
    answer = (answer == REDDO2D_READ) ? level_cells_taken(level) : answer;
    answer = (answer == REDDO2D_READ) ? level_walked(level, 1) : answer;
    const unsigned int refused_at = level->at;
    answer = (answer == REDDO2D_READ) ? level_defined(level) : answer;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < level->layers_count); at += 1u)
    {
        answer = level->layers[at].objects ? REDDO2D_READ : level_layer_counted(level, at);
    }
    answer = (answer == REDDO2D_READ) ? level_project_put(level) : answer;
    answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(level->out)) ? REDDO2D_TOO_LARGE : answer;
    const Reddo2dXml text = {.text = args->text, .length = args->length};
    *args->line_out = (answer != REDDO2D_READ)
                          ? EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &text, .at = refused_at)
                          : 0u;
    if (answer == REDDO2D_READ)
    {
        map_past_noted(&(Reddo2dMapTextCfg){.text = args->text, .length = args->length, .notes_out = args->notes_out});
    }
    level_ended(level);
    return answer;
}
