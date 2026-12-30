// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_room.c: a map text of Tiled as the text of a room of GameMaker. A first walk over the lines finds the tilesets,
// the layers and the count of the objects. The first layer of a room is its top one, and thus the second walk goes from
// the last layer to the first.
//
// The bits of a tile are those of the public HTML5 runtime of GameMaker, as in map_convert_room.c. The first tile of a
// tileset is always the empty one there
#include "map_room.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "map.h"
#include "map_text.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"
#include "statement.h"
#include "xml.h"

// the bits of a tile of GameMaker: a flip across, one down, and a turn. The highest index has the bits below them
#define ROOM_ACROSS 0x10000000u
#define ROOM_DOWN 0x20000000u
#define ROOM_TURN 0x40000000u
#define ROOM_INDEX 0x0007ffffu
// the space between the depths of two layers, and the views that each room has
#define ROOM_DEPTH_STEP 100u
#define ROOM_VIEWS 8u
// the words between two numbers of a row
#define ROOM_BETWEEN " ,\t"

// A tileset of the map: its first gid and its name
typedef struct
{
    unsigned int first;
    StatementWord name;
} RoomTileset;

// A room: its caller, its output, and the map. A layer has the place of its line. `names` has the name of each instance
// that is out, with their count in `named`
typedef struct
{
    const Reddo2dMapRoomCfg *args;
    VerbaLinea *out;
    RoomTileset tilesets[REDDO2D_MAP_TILESETS];
    unsigned int tilesets_count;
    unsigned int layers[REDDO2D_MAP_LAYERS];
    unsigned int layers_count;
    unsigned int objects;
    double width;
    double height;
    StatementWord color;
    StatementWord *names;
    unsigned int named;
    unsigned int depth;
} Room;

// A statement of the map text: its words, the place of its line, and that of the next one. `body` is 1 for a body
typedef struct
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count;
    unsigned int at;
    unsigned int next;
    int body;
    int row;
} RoomStatement;

// The statement at `at` into `statement`. An empty line and a comment have no words. A line of tiles has `row` 1. The
// answer is REDDO2D_READ, or a refusal of the split
static unsigned int room_statement(const Room *room, unsigned int at, RoomStatement *statement)
{
    const StatementLine line = statement_line(room->args->text, room->args->length, at);
    statement->at = line.at;
    statement->next = line.next;
    statement->count = 0u;
    statement->body = 0;
    statement->row =
        (line.length != 0u) && (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = line.text, .at = 0u) != EMBED_FALSE);
    if ((line.length == 0u) || statement->row || (line.text[0] == ';'))
    {
        return REDDO2D_READ;
    }
    const unsigned int answer = statement_words_split(line.text, line.length, statement->words, &statement->count);
    if ((answer != REDDO2D_READ) || (statement->count < 2u))
    {
        return answer;
    }
    const StatementWord last = statement->words[statement->count - 1u];
    statement->body = statement_word_is(last, ":") && (last.text[-1] != '"');
    statement->count -= statement->body ? 1u : 0u;
    return REDDO2D_READ;
}

static int room_is(const RoomStatement *statement, const char *word)
{
    return (statement->count != 0u) && statement_word_is(statement->words[0], word);
}

// the value of the key `key` of `statement`, empty for none
static StatementWord room_value(const RoomStatement *statement, const char *key)
{
    StatementWord value = {"", 0u};
    for (unsigned int at = 1u; (at + 1u) < statement->count; at += 2u)
    {
        value = statement_word_is(statement->words[at], key) ? statement->words[at + 1u] : value;
    }
    return value;
}

// the number of the key `key` of `statement`, `other` for none
static double room_number(const RoomStatement *statement, const char *key, double other)
{
    const StatementWord value = room_value(statement, key);
    double number = other;
    return ((value.length != 0u) && (statement_number(value, &number) == REDDO2D_READ)) ? number : other;
}

// a note of the line at `at` onto the notes
static void room_noted(const Room *room, unsigned int at, const char *text)
{
    if (room->args->notes_out != EMBED_NULL)
    {
        const Reddo2dXml file = {.text = room->args->text, .length = room->args->length};
        VerbaLinea *const line = &room->args->notes_out->line;
        mmgr_line_decimal(line, EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &file, .at = at), 1u);
        mmgr_line_put(line, ": ");
        mmgr_line_put(line, text);
        mmgr_line_ch(line, '\n');
    }
}

// The text `text` of the map in quotes, with `_` and the text `part` after it where that is not empty. The text of a
// room has two entities, and each other one of XML goes out as its byte. A backslash goes out as its escape in JSON
static void room_part_put(const Room *room, StatementWord text, StatementWord part)
{
    static const struct
    {
        const char *entity;
        unsigned int length;
        const char *byte;
    } s_entities[] = {{"&lt;", 4u, "<"}, {"&gt;", 4u, ">"}, {"&apos;", 6u, "'"}, {"\\", 1u, "\\\\"}};
    unsigned int at = 0u;
    mmgr_line_ch(room->out, '"');
    while (at < text.length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                            .cap = text.length - at, .other = "&\\");
        (void)mmgr_line_put_n(room->out, text.text + at, plain);
        at += plain;
        const char *byte = EMBED_NULL;
        unsigned int taken = 0u;
        for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_entities) / EMBED_SIZEOF(s_entities[0])); each += 1u)
        {
            const int is = ((text.length - at) >= s_entities[each].length) &&
                           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = text.text + at, .other = s_entities[each].entity,
                                       .bytes = s_entities[each].length) == 0);
            byte = is ? s_entities[each].byte : byte;
            taken = is ? s_entities[each].length : taken;
        }
        // each other entity is one of the text of a room too
        mmgr_line_put(room->out, (byte != EMBED_NULL) ? byte : ((at < text.length) ? "&" : ""));
        at += (byte != EMBED_NULL) ? taken : ((at < text.length) ? 1u : 0u);
    }
    mmgr_line_put(room->out, (part.length != 0u) ? "_" : "");
    (void)mmgr_line_put_n(room->out, part.text, part.length);
    mmgr_line_ch(room->out, '"');
}

static void room_text_put(const Room *room, StatementWord text)
{
    const StatementWord none = {"", 0u};
    room_part_put(room, text, none);
}

static void room_number_put(const Room *room, const char *key, double number)
{
    mmgr_line_ch(room->out, ' ');
    mmgr_line_put(room->out, key);
    mmgr_line_ch(room->out, ' ');
    mmgr_line_general(room->out, number, 17u, 0u, EMBED_FALSE);
}

// The number `number` of an instance. GameMaker has a point in each of them
static void room_real_put(const Room *room, const char *key, double number)
{
    char digits[48];
    VerbaLinea line = mmgr_line_over(digits, EMBED_SIZEOF(digits));
    mmgr_line_general(&line, number, 9u, 0u, EMBED_FALSE);
    const embed_word length = mmgr_line_finish(&line);
    const int whole =
        EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = digits, .cap = length, .other = ".eE") == length;
    mmgr_line_ch(room->out, ' ');
    mmgr_line_put(room->out, key);
    mmgr_line_ch(room->out, ' ');
    mmgr_line_put(room->out, digits);
    mmgr_line_put(room->out, whole ? ".0" : "");
}

// the last part of the path `path`, with no end after its last point
static StatementWord room_base(StatementWord path)
{
    const char *const slash =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path.text, .cap = path.length, .byte = '/');
    // each place lies inside the path
    const unsigned int first = (slash != EMBED_NULL) ? (unsigned int)((slash - path.text) + 1) : 0u;
    const char *const point =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path.text + first, .cap = path.length - first, .byte = '.');
    const unsigned int end = (point != EMBED_NULL) ? (unsigned int)(point - path.text) : path.length;
    return (StatementWord){path.text + first, end - first};
}

// The sprite of the image at `path`. An image of a project of GameMaker is in the folder of its sprite, and another one
// has the name of its file
static StatementWord room_sprite(StatementWord path)
{
    static const char s_sprites[] = "sprites/";
    const embed_word key = EMBED_SIZEOF(s_sprites) - 1u;
    const char *const found = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = path.text, .cap = path.length,
                                         .other = s_sprites, .other_len = key, .other_cap = key);
    const char *const name = (found != EMBED_NULL) ? (found + key) : path.text;
    // the name lies inside the path
    const unsigned int left = path.length - (unsigned int)(name - path.text);
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = name, .cap = left, .other = "/");
    return ((found != EMBED_NULL) && (length < left)) ? (StatementWord){name, length} : room_base(path);
}

// The color `text` as `#rrggbb` or `#aarrggbb` in the number of GameMaker, whose low byte is the red, `other` for a
// text that is no color
static double room_color(StatementWord text, double other)
{
    const unsigned int sharp = ((text.length != 0u) && (text.text[0] == '#')) ? 1u : 0u;
    const StatementWord digits = {text.text + sharp, text.length - sharp};
    double number = 0.0;
    const int read = ((digits.length == 6u) || (digits.length == 8u)) &&
                     (statement_color(digits, digits.length, &number) == REDDO2D_READ);
    // 8 hex digits are 32 bits
    const embed_u32 bits = read ? (embed_u32)number : 0u;
    const embed_u32 alpha = (digits.length == 8u) ? (bits & 0xff000000u) : 0xff000000u;
    return read ? (double)(alpha | ((bits & 0xffu) << 16u) | (bits & 0xff00u) | ((bits >> 16u) & 0xffu)) : other;
}

// The map of the first statement of `statement` into the room. The answer is REDDO2D_READ, or a refusal
static unsigned int room_head(Room *room, const RoomStatement *statement)
{
    const StatementWord infinite = room_value(statement, "infinite");
    const StatementWord orientation = room_value(statement, "orientation");
    const int flat = (orientation.length == 0u) || statement_word_is(orientation, "orthogonal");
    if (!flat || statement_word_is(infinite, "1"))
    {
        room_noted(room, statement->at,
                   flat ? "a room has a size, and this map is infinite"
                        : "a room has square cells, and this map does not");
        return REDDO2D_UNKNOWN;
    }
    room->width = room_number(statement, "width", 0.0) * room_number(statement, "tilewidth", 0.0);
    room->height = room_number(statement, "height", 0.0) * room_number(statement, "tileheight", 0.0);
    room->color = room_value(statement, "backgroundcolor");
    return ((room->width > 0.0) && (room->height > 0.0)) ? REDDO2D_READ : REDDO2D_NUMBER;
}

// The walk that finds the tilesets, the layers and the objects of the map. The answer is REDDO2D_READ, or a refusal at
// the place in `at`
static unsigned int room_walked(Room *room, unsigned int *at)
{
    RoomStatement statement;
    unsigned int answer = REDDO2D_READ;
    int root = 0;
    unsigned int next = 0u;
    while ((answer == REDDO2D_READ) && (next < room->args->length))
    {
        *at = next;
        answer = room_statement(room, next, &statement);
        next = statement.next;
        if ((answer != REDDO2D_READ) || (statement.count == 0u))
        {
            continue;
        }
        // a file of an early Tiled has a line before its root
        if (!root && room_is(&statement, "doctype"))
        {
            continue;
        }
        if (!root)
        {
            answer = room_is(&statement, "map") ? room_head(room, &statement) : REDDO2D_NO_HEAD;
            root = 1;
        }
        else if (room_is(&statement, "tileset"))
        {
            const double first = room_number(&statement, "firstgid", 0.0);
            const StatementWord name = room_value(&statement, "name");
            const int held = (first >= 1.0) && (first <= (double)REDDO2D_MAP_GID);
            if (!held || (room->tilesets_count == REDDO2D_MAP_TILESETS))
            {
                return held ? REDDO2D_TOO_LARGE : REDDO2D_NUMBER;
            }
            // the comparison above holds the gid
            room->tilesets[room->tilesets_count] = (RoomTileset){
                (unsigned int)first, (name.length != 0u) ? name : room_base(room_value(&statement, "source"))};
            room->tilesets_count += 1u;
        }
        else if (room_is(&statement, "layer") || room_is(&statement, "objectgroup") ||
                 room_is(&statement, "imagelayer"))
        {
            // the object group of a tile lies in a tileset, and a tileset comes before each layer
            const int collision = room_is(&statement, "objectgroup") && (room_value(&statement, "name").length == 0u) &&
                                  (room->layers_count == 0u);
            if (room->layers_count == REDDO2D_MAP_LAYERS)
            {
                return REDDO2D_TOO_LARGE;
            }
            room->layers[room->layers_count] = statement.at;
            room->layers_count += collision ? 0u : 1u;
        }
        room->objects += room_is(&statement, "object") ? 1u : 0u;
    }
    return ((answer == REDDO2D_READ) && !root) ? REDDO2D_NO_HEAD : answer;
}

// the keys of the layer `statement` as the start of the statement `word`, with no line end
static void room_layer_begun(Room *room, const RoomStatement *statement, const char *word, StatementWord part)
{
    const StatementWord name = room_value(statement, "name");
    mmgr_line_put(room->out, "  ");
    mmgr_line_put(room->out, word);
    mmgr_line_put(room->out, " name ");
    // a layer with more than one tileset has the name of the tileset after its own
    room_part_put(room, name, part);
    mmgr_line_put(room->out, " depth ");
    mmgr_line_decimal(room->out, room->depth, 1u);
    room->depth += ROOM_DEPTH_STEP;
    mmgr_line_put(room->out, " userdefinedDepth false");
    mmgr_line_put(room->out, statement_word_is(room_value(statement, "visible"), "0") ? " visible false" : "");
}

// the offset of the layer `statement` as its place
static void room_offset_put(const Room *room, const RoomStatement *statement)
{
    const double x = room_number(statement, "offsetx", 0.0);
    const double y = room_number(statement, "offsety", 0.0);
    if ((x != 0.0) || (y != 0.0))
    {
        room_number_put(room, "x", x);
        room_number_put(room, "y", y);
    }
}

// The tile of GameMaker of the gid `gid`, whose tileset begins at `first`. It is the way back of room_gid in
// map_convert_room.c
static embed_u32 room_tile(embed_u32 gid, unsigned int first)
{
    const int turn = (gid & REDDO2D_MAP_FLIP_DIAGONAL) != 0u;
    const int across = (gid & REDDO2D_MAP_FLIP_ACROSS) != 0u;
    const int down = (gid & REDDO2D_MAP_FLIP_DOWN) != 0u;
    const int own_across = turn ? down : across;
    const int own_down = turn ? !across : down;
    return ((gid & REDDO2D_MAP_GID) - first) | (turn ? ROOM_TURN : 0u) | (own_across ? ROOM_ACROSS : 0u) |
           (own_down ? ROOM_DOWN : 0u);
}

// The tiles of the layer at the line after `from` that the tileset `tileset` has. With `write` they go out as the rows
// of a layer, and else the walk counts them. `lost` has the count of the first tiles of the tileset, which are empty in
// a room. The answer is REDDO2D_READ, or REDDO2D_NUMBER for a tile that does not read
static unsigned int room_rows(const Room *room, unsigned int from, unsigned int tileset, int write, unsigned int *count,
                              unsigned int *lost)
{
    const unsigned int first = room->tilesets[tileset].first;
    // the tilesets have their gids in order
    const unsigned int end =
        ((tileset + 1u) < room->tilesets_count) ? room->tilesets[tileset + 1u].first : (REDDO2D_MAP_GID + 1u);
    unsigned int next = from;
    int rows = 0;
    *count = 0u;
    *lost = 0u;
    while (next < room->args->length)
    {
        const StatementLine line = statement_line(room->args->text, room->args->length, next);
        const int row = (line.length != 0u) &&
                        (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = line.text, .at = 0u) != EMBED_FALSE);
        if (rows && !row)
        {
            break;
        }
        next = line.next;
        rows = rows || row;
        unsigned int at = 0u;
        mmgr_line_put(room->out, (row && write) ? "     " : "");
        // a tile is a step, and a span jumps over the blanks between two of them
        while (row && (at < line.length))
        {
            const unsigned int length =
                (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text + at,
                                         .cap = line.length - at, .other = ROOM_BETWEEN);
            double number = 0.0;
            if ((statement_number((StatementWord){line.text + at, length}, &number) != REDDO2D_READ) ||
                (number < 0.0) || (number > 4294967295.0))
            {
                return REDDO2D_NUMBER;
            }
            // the comparison above holds the gid
            const embed_u32 gid = (embed_u32)number;
            const embed_u32 bare = gid & REDDO2D_MAP_GID;
            const int own = (bare >= first) && (bare < end) && ((bare - first) <= ROOM_INDEX);
            *count += own ? 1u : 0u;
            *lost += (own && (bare == first)) ? 1u : 0u;
            if (write)
            {
                mmgr_line_ch(room->out, ' ');
                mmgr_line_decimal(room->out, (own && (bare != first)) ? room_tile(gid, first) : 0u, 1u);
            }
            at += length;
            at += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = line.text + at, .cap = line.length - at,
                                           .other = ROOM_BETWEEN);
        }
        mmgr_line_put(room->out, (row && write) ? "\n" : "");
    }
    return REDDO2D_READ;
}

// The layer of tiles `statement`, a layer of the room for each tileset that it has. The answer is REDDO2D_READ, or a
// refusal
static unsigned int room_tiles_put(Room *room, const RoomStatement *statement)
{
    unsigned int used = 0u;
    unsigned int count = 0u;
    unsigned int lost = 0u;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < room->tilesets_count); at += 1u)
    {
        answer = room_rows(room, statement->next, at, 0, &count, &lost);
        used += (count != 0u) ? 1u : 0u;
    }
    if ((answer == REDDO2D_READ) && (used == 0u))
    {
        room_noted(room, statement->at, "a layer with no tile stays out, as a layer of a room has a tileset");
    }
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < room->tilesets_count); at += 1u)
    {
        const StatementWord none = {"", 0u};
        answer = room_rows(room, statement->next, at, 0, &count, &lost);
        if ((answer != REDDO2D_READ) || (count == 0u))
        {
            continue;
        }
        room_layer_begun(room, statement, "layer", (used > 1u) ? room->tilesets[at].name : none);
        room_offset_put(room, statement);
        room_number_put(room, "height", room_number(statement, "height", 0.0));
        room_number_put(room, "width", room_number(statement, "width", 0.0));
        mmgr_line_put(room->out, " tileset ");
        room_text_put(room, room->tilesets[at].name);
        mmgr_line_put(room->out, " :\n    data.packed :\n");
        answer = room_rows(room, statement->next, at, 1, &count, &lost);
        mmgr_line_put(room->out, "    end\n  end\n");
        if (lost != 0u)
        {
            room_noted(room, statement->at, "the first tile of a tileset is empty in GameMaker, and the layer has it");
        }
    }
    return answer;
}

// The background `statement` with its sprite. Its image is the next statement `image` of its body
static unsigned int room_image_put(Room *room, const RoomStatement *statement)
{
    RoomStatement inside = *statement;
    StatementWord source = {"", 0u};
    unsigned int answer = REDDO2D_READ;
    unsigned int next = statement->next;
    int open = statement->body;
    while (open && (answer == REDDO2D_READ) && (next < room->args->length))
    {
        answer = room_statement(room, next, &inside);
        next = inside.next;
        source = room_is(&inside, "image") ? room_value(&inside, "source") : source;
        open = (source.length == 0u) && !room_is(&inside, "end");
    }
    if ((answer != REDDO2D_READ) || (source.length == 0u))
    {
        return answer;
    }
    const StatementWord none = {"", 0u};
    room_layer_begun(room, statement, "imagelayer", none);
    room_offset_put(room, statement);
    mmgr_line_put(room->out, statement_word_is(room_value(statement, "repeatx"), "1") ? " htiled true" : "");
    mmgr_line_put(room->out, statement_word_is(room_value(statement, "repeaty"), "1") ? " vtiled true" : "");
    mmgr_line_put(room->out, " stretch false image ");
    room_text_put(room, room_sprite(source));
    const double color = room_color(room_value(statement, "tintcolor"), 4294967295.0);
    if (color != 4294967295.0)
    {
        room_number_put(room, "colour", color);
    }
    mmgr_line_ch(room->out, '\n');
    return REDDO2D_READ;
}

// The name of the instance `statement`: its own where no instance before it has that name, and else one from its number
static void room_name_put(Room *room, const RoomStatement *statement)
{
    const StatementWord name = room_value(statement, "name");
    int own = name.length != 0u;
    for (unsigned int at = 0u; own && (at < room->named); at += 1u)
    {
        own =
            !((room->names[at].length == name.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = room->names[at].text,
                                                                     .other = name.text, .bytes = name.length) == 0));
    }
    if (own)
    {
        room->names[room->named] = name;
        room->named += 1u;
        room_text_put(room, name);
        return;
    }
    // an id of Tiled is a count from 1
    mmgr_line_put(room->out, "inst_");
    mmgr_line_hex(room->out, (embed_u32)room_number(statement, "id", 0.0), 8u);
}

// The properties of the instance whose body begins at `from` onto its line. The answer is REDDO2D_READ, or a refusal
static unsigned int room_properties_put(const Room *room, unsigned int from)
{
    RoomStatement inside;
    unsigned int answer = REDDO2D_READ;
    unsigned int depth = 1u;
    unsigned int next = from;
    while ((depth != 0u) && (answer == REDDO2D_READ) && (next < room->args->length))
    {
        answer = room_statement(room, next, &inside);
        next = inside.next;
        depth = depth + (inside.body ? 1u : 0u) - (room_is(&inside, "end") ? 1u : 0u);
        if (!room_is(&inside, "property"))
        {
            continue;
        }
        const StatementWord name = room_value(&inside, "name");
        if (statement_word_is(name, "scalex") || statement_word_is(name, "scaley"))
        {
            room_real_put(room, statement_word_is(name, "scalex") ? "scalex" : "scaley",
                          room_number(&inside, "value", 1.0));
        }
        else if (statement_word_is(name, "colour"))
        {
            room_number_put(room, "colour", room_color(room_value(&inside, "value"), 4294967295.0));
        }
        else
        {
            room_noted(room, inside.at, "a room has this property in the object of the instance, and it stays out");
        }
    }
    return answer;
}

// The objects of the group `statement` as instances. With `order` their names alone go out, as the creation order. The
// answer is REDDO2D_READ, or a refusal
static unsigned int room_instances_put(Room *room, const RoomStatement *statement, int order)
{
    RoomStatement inside;
    unsigned int answer = REDDO2D_READ;
    unsigned int depth = statement->body ? 1u : 0u;
    unsigned int next = statement->next;
    while ((depth != 0u) && (answer == REDDO2D_READ) && (next < room->args->length))
    {
        answer = room_statement(room, next, &inside);
        next = inside.next;
        depth = depth + (inside.body ? 1u : 0u) - (room_is(&inside, "end") ? 1u : 0u);
        if (!room_is(&inside, "object"))
        {
            continue;
        }
        const StatementWord type = room_value(&inside, "type");
        const StatementWord object = (type.length != 0u) ? type : room_value(&inside, "class");
        if (object.length == 0u)
        {
            if (!order)
            {
                room_noted(room, inside.at, "an object with no type stays out, as an instance has an object");
            }
            continue;
        }
        mmgr_line_put(room->out, order ? "  order name " : "    object name ");
        room_name_put(room, &inside);
        if (!order)
        {
            const double turn = room_number(&inside, "rotation", 0.0);
            mmgr_line_put(room->out, " object ");
            room_text_put(room, object);
            if (turn != 0.0)
            {
                // GameMaker turns against the clock, and Tiled turns with it
                room_real_put(room, "rotation", -turn);
            }
            room_real_put(room, "x", room_number(&inside, "x", 0.0));
            room_real_put(room, "y", room_number(&inside, "y", 0.0));
            answer = inside.body ? room_properties_put(room, inside.next) : REDDO2D_READ;
        }
        mmgr_line_ch(room->out, '\n');
    }
    return answer;
}

// Each layer from the top one down. With `order` the names of the instances alone go out. The answer is REDDO2D_READ,
// or a refusal at the place in `at`
static unsigned int room_layers_put(Room *room, int order, unsigned int *at)
{
    const StatementWord none = {"", 0u};
    unsigned int answer = REDDO2D_READ;
    room->named = 0u;
    room->depth = 0u;
    for (unsigned int left = room->layers_count; (answer == REDDO2D_READ) && (left > 0u); left -= 1u)
    {
        RoomStatement statement;
        *at = room->layers[left - 1u];
        answer = room_statement(room, *at, &statement);
        if (answer != REDDO2D_READ)
        {
            break;
        }
        if (room_is(&statement, "objectgroup"))
        {
            if (!order)
            {
                room_layer_begun(room, &statement, "objectgroup", none);
                mmgr_line_put(room->out, statement.body ? " :\n" : "\n");
            }
            answer = room_instances_put(room, &statement, order);
            mmgr_line_put(room->out, (!order && statement.body) ? "  end\n" : "");
        }
        else if (!order)
        {
            answer = room_is(&statement, "layer") ? room_tiles_put(room, &statement) : room_image_put(room, &statement);
        }
    }
    return answer;
}

unsigned int reddo2d_map_room_put(const Reddo2dMapRoomCfg *args)
{
    Room room;
    unsigned int at = 0u;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &room, .val = 0, .bytes = EMBED_SIZEOF(room));
    room.args = args;
    room.out = &args->text_out->line;
    unsigned int answer = room_walked(&room, &at);
    answer = ((answer == REDDO2D_READ) && (room.objects > REDDO2D_MAP_OBJECTS)) ? REDDO2D_TOO_LARGE : answer;
    if (answer == REDDO2D_READ)
    {
        // the count of the objects is at most REDDO2D_MAP_OBJECTS
        room.names = (StatementWord *)g_platform_guard->temporary_buf_alloc(
            ((embed_word)room.objects + 1u) * EMBED_SIZEOF(StatementWord), args->owner);
        answer = (room.names != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
    }
    if (answer == REDDO2D_READ)
    {
        // a name is below REDDO2D_CHAIN_BYTES
        const StatementWord name = {args->name, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->name,
                                                                         .cap = REDDO2D_CHAIN_BYTES)};
        mmgr_line_put(room.out, "format gamemaker2024\nmap name ");
        room_text_put(&room, name);
        mmgr_line_put(room.out, " parent folders/Rooms.yy viewSettings.clearViewBackground false");
        room_number_put(&room, "height", room.height);
        room_number_put(&room, "width", room.width);
        mmgr_line_put(room.out, " :\n");
        answer = room_layers_put(&room, 1, &at);
        answer = (answer == REDDO2D_READ) ? room_layers_put(&room, 0, &at) : answer;
        if (room.color.length != 0u)
        {
            mmgr_line_put(room.out, "  imagelayer name Background depth ");
            mmgr_line_decimal(room.out, room.depth, 1u);
            mmgr_line_put(room.out, " stretch false");
            room_number_put(&room, "colour", room_color(room.color, 4278190080.0));
            mmgr_line_ch(room.out, '\n');
        }
        for (unsigned int view = 0u; view < ROOM_VIEWS; view += 1u)
        {
            mmgr_line_put(room.out, "  view\n");
        }
        mmgr_line_put(room.out, "end\n");
        g_platform_guard->buf_release(room.names, args->owner);
        answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(room.out)) ? REDDO2D_TOO_LARGE : answer;
    }
    const Reddo2dXml text = {.text = args->text, .length = args->length};
    *args->line_out =
        (answer != REDDO2D_READ) ? EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &text, .at = at) : 0u;
    return answer;
}
