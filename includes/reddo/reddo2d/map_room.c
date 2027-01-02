// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_room.c: a map text of Tiled as the text of a room of GameMaker. A first walk over the lines finds the tilesets,
// the layers and the count of the objects. The first layer of a room is its top one, and thus the second walk goes from
// the last layer to the first.
//
// A map that comes from a room has the other members of that room as properties (map_carry.h). They go back word for
// word, and thus the room has each byte that it had. What changed in Tiled goes out as it is there
#include "map_room.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_room_internal.h"
#include "map_text_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"
#include "text/messages/messages.h"
#include "xml.h"

// The views that each room has
#define ROOM_VIEWS 8u

// The statement at `at` into `statement`. An empty line and a comment have no words. A line of tiles has `row` 1. The
// answer is REDDO2D_READ, or a refusal of the split
unsigned int room_statement(const Room *room, unsigned int at, RoomStatement *statement)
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

int room_is(const RoomStatement *statement, unsigned int word)
{
    return (statement->count != 0u) && statement_word_is(statement->words[0], map_word_at(word));
}

// the value of the key `key` of `statement`, empty for none
StatementWord room_value(const RoomStatement *statement, unsigned int key)
{
    const char *const word = map_word_at(key);
    StatementWord value = {"", 0u};
    for (unsigned int at = 1u; (at + 1u) < statement->count; at += 2u)
    {
        value = statement_word_is(statement->words[at], word) ? statement->words[at + 1u] : value;
    }
    return value;
}

// the number of the key `key` of `statement`, `other` for none
double room_number(const RoomStatement *statement, unsigned int key, double other)
{
    const StatementWord value = room_value(statement, key);
    double number = other;
    return ((value.length != 0u) && (statement_number(value, &number) == REDDO2D_READ)) ? number : other;
}

// a note of the line at `at` onto the notes
void room_noted(const Room *room, unsigned int at, const char *text)
{
    if (room->args->notes_out != EMBED_NULL)
    {
        const Reddo2dXml file = {.text = room->args->text, .length = room->args->length};
        VerbaLinea *const line = &room->args->notes_out->line;
        mmgr_line_decimal(line, EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &file, .at = at), 1u);
        mmgr_line_put(line, ": ");
        mmgr_line_put(line, command_line_message(text));
        mmgr_line_ch(line, '\n');
    }
}

// The text `text` of the map in quotes, with `_` and the text `part` after it where that is not empty. The text of a
// room has two entities, and each other one of XML goes out as its byte. A backslash goes out as its escape in JSON
void room_part_put(const Room *room, StatementWord text, StatementWord part)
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

void room_text_put(const Room *room, StatementWord text)
{
    const StatementWord none = {"", 0u};
    room_part_put(room, text, none);
}

void room_word_put(const Room *room, unsigned int word)
{
    mmgr_line_ch(room->out, ' ');
    mmgr_line_put(room->out, map_word_at(word));
}

void room_truth_put(const Room *room, unsigned int key, int truth)
{
    room_word_put(room, key);
    mmgr_line_ch(room->out, ' ');
    mmgr_line_put(room->out, statement_truth_word(truth));
}

void room_begun(const Room *room, unsigned int depth, unsigned int word)
{
    mmgr_line_put_columns(room->out, "", 2u * depth);
    mmgr_line_put(room->out, map_word_at(word));
}

void room_end_put(const Room *room, unsigned int depth)
{
    room_begun(room, depth, MAP_WORD_END);
    mmgr_line_ch(room->out, '\n');
}

void room_number_put(const Room *room, unsigned int key, double number)
{
    room_word_put(room, key);
    mmgr_line_ch(room->out, ' ');
    mmgr_line_general(room->out, number, 17u, 0u, EMBED_FALSE);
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
StatementWord room_sprite(StatementWord path)
{
    const char *const sprites = map_word_at(MAP_WORD_SPRITES);
    const embed_word key = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = sprites, .cap = REDDO2D_CHAIN_BYTES);
    const char *const found = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = path.text, .cap = path.length,
                                         .other = sprites, .other_len = key, .other_cap = key);
    const char *const name = (found != EMBED_NULL) ? (found + key) : path.text;
    // the name lies inside the path
    const unsigned int left = path.length - (unsigned int)(name - path.text);
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = name, .cap = left, .other = "/");
    return ((found != EMBED_NULL) && (length < left)) ? (StatementWord){name, length} : room_base(path);
}

// The color `text` as `#rrggbb` or `#aarrggbb` in the number of GameMaker, whose low byte is the red, `other` for a
// text that is no color
double room_color(StatementWord text, double other)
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

unsigned int room_properties(const Room *room, const RoomStatement *statement)
{
    // Tiled has the properties of a thing before its other elements
    StatementLine line = {.next = statement->next};
    int blank = statement->body;
    while (blank && (line.next < room->args->length))
    {
        line = statement_line(room->args->text, room->args->length, line.next);
        blank = line.length == 0u;
    }
    return (statement->body && (line.length != 0u) && statement_begins(line, map_word_at(MAP_WORD_PROPERTIES)))
               ? line.next
               : REDDO2D_NONE;
}

int room_property_next(const Room *room, unsigned int *next, RoomStatement *statement, StatementWord *key)
{
    unsigned int depth = 0u;
    while ((*next != REDDO2D_NONE) && (*next < room->args->length))
    {
        if (room_statement(room, *next, statement) != REDDO2D_READ)
        {
            break;
        }
        *next = statement->next;
        if (room_is(statement, MAP_WORD_END))
        {
            if (depth == 0u)
            {
                break;
            }
            depth -= 1u;
            continue;
        }
        const int own = (depth == 0u) && room_is(statement, MAP_WORD_PROPERTY);
        // a property of a class has a body
        depth += statement->body ? 1u : 0u;
        if (own)
        {
            (void)map_carry_key(room_value(statement, MAP_WORD_NAME), key);
            return 1;
        }
    }
    *next = REDDO2D_NONE;
    return 0;
}

StatementWord room_carried(const Room *room, unsigned int from, unsigned int key)
{
    RoomStatement inside;
    StatementWord own;
    StatementWord found = {EMBED_NULL, 0u};
    unsigned int next = from;
    while ((found.text == EMBED_NULL) && room_property_next(room, &next, &inside, &own))
    {
        found = statement_word_is(own, map_word_at(key)) ? room_value(&inside, MAP_WORD_VALUE) : found;
    }
    return found;
}

double room_carried_number(const Room *room, unsigned int from, unsigned int key, double other)
{
    const StatementWord word = room_carried(room, from, key);
    double number = other;
    return ((word.text != EMBED_NULL) && (statement_number(word, &number) == REDDO2D_READ)) ? number : other;
}

// whether the key `key` begins with the word of the code `start`, and has more after it
static int room_begins(StatementWord key, unsigned int start)
{
    const char *const part = map_word_at(start);
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = REDDO2D_CHAIN_BYTES);
    return (length != 0u) && (key.length > length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = key.text, .other = part, .bytes = length) == 0);
}

void room_words_put(const Room *room, unsigned int from, unsigned int skip, const char *note)
{
    RoomStatement inside;
    StatementWord own;
    unsigned int next = from;
    while (room_property_next(room, &next, &inside, &own))
    {
        const StatementWord name = room_value(&inside, MAP_WORD_NAME);
        const int known = statement_word_is(name, map_word_at(MAP_WORD_SCALEX)) ||
                          statement_word_is(name, map_word_at(MAP_WORD_SCALEY)) ||
                          statement_word_is(name, map_word_at(MAP_WORD_COLOUR));
        if ((own.length == 0u) && !known && (note != EMBED_NULL))
        {
            room_noted(room, inside.at, note);
        }
        if ((own.length != 0u) && !room_begins(own, MAP_WORD_BODY) && !map_carry_listed(own, skip))
        {
            mmgr_line_ch(room->out, ' ');
            map_carry_back(room->out, own);
            mmgr_line_ch(room->out, ' ');
            map_carry_back(room->out, room_value(&inside, MAP_WORD_VALUE));
        }
    }
}

unsigned int room_body_put(const Room *room, unsigned int from, int write)
{
    RoomStatement inside;
    StatementWord own;
    unsigned int next = from;
    unsigned int count = 0u;
    while (room_property_next(room, &next, &inside, &own))
    {
        const int line = room_begins(own, MAP_WORD_BODY);
        count += line ? 1u : 0u;
        if (line && write)
        {
            mmgr_line_put(room->out, "      ");
            map_carry_back(room->out, room_value(&inside, MAP_WORD_VALUE));
            mmgr_line_ch(room->out, '\n');
        }
    }
    return count;
}

// The next number for the key `key` of an object, by what Tiled has now. 1, or 0 for a key with no number there
static int room_seen_number(const RoomSeen *seen, StatementWord key, double *number, double *size)
{
    const MapPlace *const place = seen->place;
    const struct
    {
        unsigned int key;
        double number;
        double size;
    } numbers[] = {{MAP_WORD_X, (place != EMBED_NULL) ? place->x : 0.0, seen->far},
                   {MAP_WORD_Y, (place != EMBED_NULL) ? place->y : 0.0, seen->far},
                   {MAP_WORD_ROTATION, (place != EMBED_NULL) ? place->turn : 0.0, 360.0},
                   {MAP_WORD_SCALE_X, (place != EMBED_NULL) ? place->across : 0.0, 10.0},
                   {MAP_WORD_SCALE_Y, (place != EMBED_NULL) ? place->down : 0.0, 10.0}};
    int found = 0;
    for (unsigned int at = 0u; (place != EMBED_NULL) && (at < (EMBED_SIZEOF(numbers) / EMBED_SIZEOF(numbers[0])));
         at += 1u)
    {
        const int is = statement_word_is(key, map_word_at(numbers[at].key));
        *number = is ? numbers[at].number : *number;
        *size = is ? numbers[at].size : *size;
        found = found || is;
    }
    return found;
}

// The words of `value` from the word `first` on as names and values onto the room, each as it is or as Tiled has it now
static unsigned int room_pairs_put(const Room *room, StatementWord value, unsigned int first, const RoomSeen *seen)
{
    PlatformText text;
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    platform_text_begun(&text, (embed_word)value.length + 2u, platform_owner_place(room->args->owner),
                        PLATFORM_TIER_MOVABLE);
    map_carry_back(&text.line, value);
    const char *const bytes = platform_text_bytes(&text);
    // the text is not longer than the value, whose length an unsigned int holds
    const unsigned int length = (unsigned int)platform_text_size(&text);
    const int read = (bytes != EMBED_NULL) && (statement_words_split(bytes, length, words, &count) == REDDO2D_READ);
    unsigned int from = 0u;
    for (unsigned int at = first; read && ((at + 1u) < count); at += 2u)
    {
        const StatementWord word = words[at + 1u];
        const char *const begin = statement_word_from(bytes, word);
        const char *const end = statement_word_end(bytes + length, word);
        double number = 0.0;
        double size = 0.0;
        double own = 0.0;
        const int numbered =
            room_seen_number(seen, words[at], &number, &size) && (statement_number(word, &own) == REDDO2D_READ);
        const double apart = (own > number) ? (own - number) : (number - own);
        const int named =
            (statement_word_is(words[at], map_word_at(MAP_WORD_NAME)) ||
             statement_word_is(words[at], map_word_at(MAP_WORD_SHOWN_NAME))) &&
            (word.length != 0u) &&
            !((word.length == seen->name.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = word.text,
                                                                .other = seen->name.text, .bytes = word.length) == 0));
        const int shown = (seen->place == EMBED_NULL) && statement_word_is(words[at], map_word_at(MAP_WORD_VISIBLE)) &&
                          !statement_word_is(word, statement_truth_word(seen->visible));
        if (!(numbered && (apart > (0.00001 * size))) && !named && !shown)
        {
            continue;
        }
        // the bytes up to the word go as they are, and each place lies inside the text
        (void)mmgr_line_put_n(room->out, bytes + from, (embed_word)(begin - (bytes + from)));
        from = (unsigned int)(end - bytes);
        if (named)
        {
            room_text_put(room, seen->name);
        }
        else if (shown)
        {
            mmgr_line_put(room->out, statement_truth_word(seen->visible));
        }
        else
        {
            map_carry_real_put(room->out, number);
        }
    }
    if (bytes != EMBED_NULL)
    {
        (void)mmgr_line_put_n(room->out, bytes + from, length - from);
    }
    platform_text_ended(&text);
    return (bytes != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
}

unsigned int room_plain_put(const Room *room, StatementWord word, unsigned int from, const RoomSeen *seen)
{
    RoomStatement inside;
    StatementWord own;
    unsigned int next = from;
    unsigned int depth = 0u;
    mmgr_line_put(room->out, "    ");
    map_carry_back(room->out, word);
    mmgr_line_ch(room->out, ' ');
    unsigned int answer = room_pairs_put(room, room_carried(room, from, MAP_WORD_LINE), 1u, seen);
    const int body = room_body_put(room, from, 0) != 0u;
    mmgr_line_put(room->out, body ? " :\n" : "\n");
    while ((answer == REDDO2D_READ) && room_property_next(room, &next, &inside, &own))
    {
        const StatementWord value = room_value(&inside, MAP_WORD_VALUE);
        const StatementLine line = {value.text, value.length, 0u, 0u};
        if (!room_begins(own, MAP_WORD_BODY))
        {
            continue;
        }
        mmgr_line_put(room->out, "      ");
        // the keys after the first body of the object are in a `set`
        if ((depth == 0u) && statement_begins(line, JSON_SET))
        {
            answer = room_pairs_put(room, value, 1u, seen);
        }
        else
        {
            map_carry_back(room->out, value);
        }
        mmgr_line_ch(room->out, '\n');
        const int opens =
            (value.length > 1u) && (value.text[value.length - 1u] == ':') && (value.text[value.length - 2u] == ' ');
        depth = depth + (opens ? 1u : 0u) - ((statement_begins(line, JSON_END) && (depth != 0u)) ? 1u : 0u);
    }
    if (body)
    {
        room_end_put(room, 2u);
    }
    return answer;
}

void room_kept_put(const Room *room, unsigned int from, unsigned int key, double number, double size, int real)
{
    const StatementWord word = room_carried(room, from, key);
    double kept = 0.0;
    const int read = (word.text != EMBED_NULL) && (statement_number(word, &kept) == REDDO2D_READ);
    const double apart = (kept > number) ? (kept - number) : (number - kept);
    room_word_put(room, key);
    mmgr_line_ch(room->out, ' ');
    if (read && (apart <= (0.00001 * size)))
    {
        map_carry_back(room->out, word);
    }
    else if (real)
    {
        map_carry_real_put(room->out, number);
    }
    else
    {
        mmgr_line_general(room->out, number, 17u, 0u, EMBED_FALSE);
    }
}

// The map of the first statement of `statement` into the room. The answer is REDDO2D_READ, or a refusal
static unsigned int room_head(Room *room, const RoomStatement *statement)
{
    const StatementWord infinite = room_value(statement, MAP_WORD_INFINITE);
    const StatementWord orientation = room_value(statement, MAP_WORD_ORIENTATION);
    const int flat = (orientation.length == 0u) || statement_word_is(orientation, map_word_at(MAP_WORD_ORTHOGONAL));
    if (!flat || statement_word_is(infinite, "1"))
    {
        room_noted(room, statement->at, flat ? "reddo2d.note.room-infinite" : "reddo2d.note.room-square");
        return REDDO2D_UNKNOWN;
    }
    room->columns = room_number(statement, MAP_WORD_WIDTH, 0.0);
    room->rows = room_number(statement, MAP_WORD_HEIGHT, 0.0);
    room->width = room->columns * room_number(statement, MAP_WORD_TILEWIDTH, 0.0);
    room->height = room->rows * room_number(statement, MAP_WORD_TILEHEIGHT, 0.0);
    room->properties = room_properties(room, statement);
    room->format = room_carried(room, room->properties, MAP_WORD_FORMAT);
    room->carried = room->format.text != EMBED_NULL;
    // the first word of the format is its ruleset, and the rest has the lines of the file
    const StatementWord ruleset = {room->carried ? room->format.text : "",
                                   (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg,
                                                            .src = room->carried ? room->format.text : "",
                                                            .cap = room->format.length, .other = " ")};
    room->old = statement_word_is(ruleset, map_word_at(MAP_WORD_GAMEMAKER2));
    room->packed = !room->old && !statement_word_is(ruleset, map_word_at(MAP_WORD_GAMEMAKER2_3));
    room->color = room_value(statement, MAP_WORD_BACKGROUNDCOLOR);
    return ((room->width > 0.0) && (room->height > 0.0)) ? REDDO2D_READ : REDDO2D_NUMBER;
}

// the number of the property with the name of the code `name` among those at `from`, `other` for none
static double room_property_number(const Room *room, unsigned int from, unsigned int name, double other)
{
    RoomStatement inside;
    StatementWord own;
    double number = other;
    unsigned int next = from;
    while (room_property_next(room, &next, &inside, &own))
    {
        number = statement_word_is(room_value(&inside, MAP_WORD_NAME), map_word_at(name))
                     ? room_number(&inside, MAP_WORD_VALUE, other)
                     : number;
    }
    return number;
}

// The walk that finds the tilesets, the layers and the objects of the map. The first walk counts the tiles with an
// image of their own, and with `write` they go into the images. The answer is REDDO2D_READ, or a refusal at the place
// in `at`
static unsigned int room_walked(Room *room, int write, unsigned int *at)
{
    RoomStatement statement;
    unsigned int answer = REDDO2D_READ;
    int root = 0;
    unsigned int next = 0u;
    // the group that holds the place, and the count of the bodies that are open in it
    unsigned int holder = REDDO2D_NONE;
    unsigned int depth = 0u;
    unsigned int depths[ROOM_LAYERS];
    // the last tile of the last tileset, and the origin of its sprite with the name of that
    double first = 0.0;
    double tile = -1.0;
    double origin_x = 0.0;
    double origin_y = 0.0;
    StatementWord image_id = {EMBED_NULL, 0u};
    room->tilesets_count = 0u;
    room->layers_count = 0u;
    room->images_count = 0u;
    room->objects = 0u;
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
        if (!root && room_is(&statement, MAP_WORD_DOCTYPE))
        {
            continue;
        }
        if (!root)
        {
            answer = room_is(&statement, MAP_WORD_MAP) ? room_head(room, &statement) : REDDO2D_NO_HEAD;
            root = 1;
            continue;
        }
        const int closes = room_is(&statement, MAP_WORD_END);
        if (closes && (holder != REDDO2D_NONE) && (depth == depths[holder]))
        {
            holder = room->holders[holder];
        }
        else if (room_is(&statement, MAP_WORD_TILESET))
        {
            const StatementWord name = room_value(&statement, MAP_WORD_NAME);
            first = room_number(&statement, MAP_WORD_FIRSTGID, 0.0);
            tile = -1.0;
            const int held = (first >= 1.0) && (first <= (double)REDDO2D_MAP_GID);
            if (!held || (room->tilesets_count == MAP_CARRY_TILESETS))
            {
                return held ? REDDO2D_TOO_LARGE : REDDO2D_NUMBER;
            }
            // the comparison above holds the gid
            room->tilesets[room->tilesets_count] = (RoomTileset){
                (unsigned int)first, (name.length != 0u) ? name : room_base(room_value(&statement, MAP_WORD_SOURCE))};
            room->tilesets_count += 1u;
        }
        else if (room_is(&statement, MAP_WORD_TILE) && (room->layers_count == 0u))
        {
            const unsigned int properties = room_properties(room, &statement);
            tile = room_number(&statement, MAP_WORD_ID, -1.0);
            origin_x = room_property_number(room, properties, MAP_WORD_ORIGIN_X, 0.0);
            origin_y = room_property_number(room, properties, MAP_WORD_ORIGIN_Y, 0.0);
            image_id = room_carried(room, properties, MAP_WORD_IMAGE);
        }
        else if (room_is(&statement, MAP_WORD_IMAGE) && (tile >= 0.0) && (room->layers_count == 0u) &&
                 ((first + tile) <= (double)REDDO2D_MAP_GID))
        {
            if (write)
            {
                // the comparison above holds the gid
                room->images[room->images_count] = (RoomImage){
                    .gid = (unsigned int)(first + tile),
                    .name =
                        (image_id.text != EMBED_NULL) ? image_id : room_sprite(room_value(&statement, MAP_WORD_SOURCE)),
                    .sprite = {room_number(&statement, MAP_WORD_WIDTH, 0.0),
                               room_number(&statement, MAP_WORD_HEIGHT, 0.0), origin_x, origin_y}};
            }
            room->images_count += 1u;
            tile = -1.0;
        }
        else if (room_is(&statement, MAP_WORD_LAYER) || room_is(&statement, MAP_WORD_OBJECTGROUP) ||
                 room_is(&statement, MAP_WORD_IMAGELAYER) || room_is(&statement, MAP_WORD_GROUP))
        {
            // the object group of a tile lies in a tileset, and a tileset comes before each layer
            const int collision = room_is(&statement, MAP_WORD_OBJECTGROUP) &&
                                  (room_value(&statement, MAP_WORD_NAME).length == 0u) && (room->layers_count == 0u) &&
                                  (depth != 0u);
            if (room->layers_count == ROOM_LAYERS)
            {
                return REDDO2D_TOO_LARGE;
            }
            room->layers[room->layers_count] = statement.at;
            room->holders[room->layers_count] = holder;
            const int group = room_is(&statement, MAP_WORD_GROUP) && statement.body;
            depths[room->layers_count] = depth + 1u;
            holder = group ? room->layers_count : holder;
            room->layers_count += collision ? 0u : 1u;
        }
        depth = depth + (statement.body ? 1u : 0u) - ((closes && (depth != 0u)) ? 1u : 0u);
        room->objects += room_is(&statement, MAP_WORD_OBJECT) ? 1u : 0u;
        room->orders_room += (!write && room_is(&statement, MAP_WORD_PROPERTY)) ? 1u : 0u;
    }
    return ((answer == REDDO2D_READ) && !root) ? REDDO2D_NO_HEAD : answer;
}

void room_layer_begun(Room *room, const RoomStatement *statement, unsigned int word, StatementWord part)
{
    const StatementWord name = room_value(statement, MAP_WORD_NAME);
    const unsigned int properties = room_properties(room, statement);
    const StatementWord own = room_carried(room, properties, MAP_WORD_LAYER);
    const StatementWord depth = room_carried(room, properties, MAP_WORD_DEPTH);
    const int hidden = statement_word_is(room_value(statement, MAP_WORD_VISIBLE), "0");
    if (word != MAP_WORD_NULL)
    {
        room_begun(room, 1u, word);
    }
    else
    {
        mmgr_line_put(room->out, "  ");
        map_carry_back(room->out, own);
    }
    room_word_put(room, MAP_WORD_NAME);
    mmgr_line_ch(room->out, ' ');
    // a layer with more than one tileset has the name of the tileset after its own
    room_part_put(room, name, part);
    room_word_put(room, MAP_WORD_DEPTH);
    mmgr_line_ch(room->out, ' ');
    if (depth.text != EMBED_NULL)
    {
        map_carry_back(room->out, depth);
        room->depth = room_carried_number(room, properties, MAP_WORD_DEPTH, room->depth);
    }
    else
    {
        mmgr_line_general(room->out, room->depth, 17u, 0u, EMBED_FALSE);
    }
    room->depth += ROOM_DEPTH_STEP;
    // a layer of a room has the words of its own, and its ruleset has a default for the others
    const int carried = own.text != EMBED_NULL;
    if (!carried)
    {
        room_truth_put(room, MAP_WORD_USERDEFINED_DEPTH, 0);
    }
    if (carried || hidden)
    {
        room_truth_put(room, MAP_WORD_VISIBLE, !hidden);
    }
}

void room_offset_put(const Room *room, const RoomStatement *statement)
{
    const unsigned int properties = room_properties(room, statement);
    const double x = room->shift_x + room_number(statement, MAP_WORD_OFFSETX, 0.0);
    const double y = room->shift_y + room_number(statement, MAP_WORD_OFFSETY, 0.0);
    const double size = ((x < 0.0) ? -x : x) + ((y < 0.0) ? -y : y);
    if ((x != 0.0) || (y != 0.0) || (room_carried(room, properties, MAP_WORD_X).text != EMBED_NULL) ||
        (room_carried(room, properties, MAP_WORD_Y).text != EMBED_NULL))
    {
        room_kept_put(room, properties, MAP_WORD_X, x, size, 0);
        room_kept_put(room, properties, MAP_WORD_Y, y, size, 0);
    }
}

void room_layer_words_put(const Room *room, const RoomStatement *statement, unsigned int skip)
{
    const unsigned int properties = room_properties(room, statement);
    room_words_put(room, properties, skip, EMBED_NULL);
    mmgr_line_put(room->out, (room_body_put(room, properties, 0) != 0u) ? " :\n" : "\n");
    (void)room_body_put(room, properties, 1);
}

// The layers of the group at the place `holder` of the table from the top one down, REDDO2D_NONE for those in no group.
// With `order` the instances alone go into the creation order. The answer is REDDO2D_READ, or a refusal at the place in
// `at`
static unsigned int room_layers_put(Room *room, unsigned int holder, int order, unsigned int *at)
{
    const StatementWord none = {"", 0u};
    unsigned int answer = REDDO2D_READ;
    for (unsigned int left = room->layers_count; (answer == REDDO2D_READ) && (left > 0u); left -= 1u)
    {
        RoomStatement statement;
        if (room->holders[left - 1u] != holder)
        {
            continue;
        }
        *at = room->layers[left - 1u];
        answer = room_statement(room, *at, &statement);
        if (answer != REDDO2D_READ)
        {
            break;
        }
        if (room_is(&statement, MAP_WORD_OBJECTGROUP))
        {
            answer = room_group_put(room, &statement, order);
        }
        else if (room_is(&statement, MAP_WORD_GROUP))
        {
            if (!order)
            {
                const unsigned int properties = room_properties(room, &statement);
                const int folder = room_carried(room, properties, MAP_WORD_LAYER).text != EMBED_NULL;
                room_layer_begun(room, &statement, folder ? MAP_WORD_NULL : MAP_WORD_LAYERFOLDER, none);
                room_words_put(room, room_properties(room, &statement), MAP_WORDS_BACK_FOLDER, EMBED_NULL);
                // a folder of GameMaker does not show where nothing says that it does
                if (!room->carried && !statement_word_is(room_value(&statement, MAP_WORD_VISIBLE), "0"))
                {
                    room_truth_put(room, MAP_WORD_VISIBLE, 1);
                }
                mmgr_line_put(room->out, " :\n");
                (void)room_body_put(room, room_properties(room, &statement), 1);
            }
            const double shift_x = room_number(&statement, MAP_WORD_OFFSETX, 0.0);
            const double shift_y = room_number(&statement, MAP_WORD_OFFSETY, 0.0);
            room->shift_x += shift_x;
            room->shift_y += shift_y;
            answer = room_layers_put(room, left - 1u, order, at);
            room->shift_x -= shift_x;
            room->shift_y -= shift_y;
            if (!order)
            {
                room_end_put(room, 1u);
            }
        }
        else if (!order)
        {
            answer = room_is(&statement, MAP_WORD_LAYER) ? room_tiles_put(room, &statement)
                                                         : room_image_put(room, &statement);
        }
    }
    return answer;
}

static int room_order_order(const void *left, const void *right)
{
    const RoomOrder *const one = (const RoomOrder *)left;
    const RoomOrder *const other = (const RoomOrder *)right;
    const int place = (one->place > other->place) - (one->place < other->place);
    return (place != 0) ? place : ((one->each > other->each) - (one->each < other->each));
}

// The creation order of the room: the places that the map has, and then the other instances in the order of the layers.
// The answer is REDDO2D_READ, or a refusal at the place in `at`
static unsigned int room_orders_put(Room *room, unsigned int *at)
{
    const unsigned int part = (unsigned int)EMBED_CALL(
        cellul.len, CatenaFinitaCfg, .src = map_word_at(MAP_WORD_ORDER_PLACE), .cap = REDDO2D_CHAIN_BYTES);
    const StatementWord none = {"", 0u};
    // a room of GameMaker 2.0 has its order as ids, which are lines of its body
    if (room->old || (room_carried(room, room->properties, MAP_WORD_ORDER).text != EMBED_NULL))
    {
        return REDDO2D_READ;
    }
    room->named = 0u;
    unsigned int answer = room_layers_put(room, REDDO2D_NONE, 1, at);
    RoomStatement inside;
    StatementWord own;
    unsigned int next = room->properties;
    while (room_property_next(room, &next, &inside, &own))
    {
        double place = 0.0;
        if (room_begins(own, MAP_WORD_ORDER_PLACE) &&
            (statement_number((StatementWord){own.text + part, own.length - part}, &place) == REDDO2D_READ) &&
            (place >= 1.0) && (place <= 2147483647.0))
        {
            // the comparison above holds the place
            room->orders[room->orders_count] = (RoomOrder){.place = (unsigned int)place,
                                                           .each = room->orders_count,
                                                           .name = none,
                                                           .path = none,
                                                           .line = room_value(&inside, MAP_WORD_VALUE)};
            room->orders_count += 1u;
        }
    }
    void *const scratch = g_platform_guard->temporary_buf_alloc(
        ((embed_word)room->orders_count + 1u) * EMBED_SIZEOF(RoomOrder), room->args->owner);
    if (scratch == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = room->orders, .bytes = EMBED_SIZEOF(RoomOrder), .scratch = scratch,
                     .count = room->orders_count, .order = room_order_order);
    g_platform_guard->buf_release(scratch, room->args->owner);
    for (unsigned int each = 0u; (answer == REDDO2D_READ) && (each < room->orders_count); each += 1u)
    {
        const RoomOrder *const order = &room->orders[each];
        if (order->line.length != 0u)
        {
            mmgr_line_put(room->out, "  ");
            map_carry_back(room->out, order->line);
            mmgr_line_ch(room->out, '\n');
            continue;
        }
        room_begun(room, 1u, MAP_WORD_ORDER);
        room_word_put(room, MAP_WORD_NAME);
        mmgr_line_ch(room->out, ' ');
        if (order->name.length != 0u)
        {
            room_text_put(room, order->name);
        }
        else
        {
            mmgr_line_put(room->out, map_word_at(MAP_WORD_INSTANCE_START));
            mmgr_line_hex(room->out, order->id, 8u);
        }
        if ((order->path.text != EMBED_NULL) && (order->path.length != 0u))
        {
            room_word_put(room, MAP_WORD_PATH);
            mmgr_line_ch(room->out, ' ');
            room_text_put(room, order->path);
        }
        mmgr_line_ch(room->out, '\n');
    }
    return answer;
}

// The first two statements of the room: the ruleset and the map with its size. A map that still has the count of tiles
// that it came with has the size of its room
static void room_head_put(Room *room)
{
    const StatementWord size = room_carried(room, room->properties, MAP_WORD_SIZE);
    double numbers[4] = {0.0, 0.0, 0.0, 0.0};
    unsigned int place = 0u;
    for (unsigned int at = 0u; (size.text != EMBED_NULL) && (at < 4u); at += 1u)
    {
        (void)statement_number(json_number_next(size, &place), &numbers[at]);
    }
    const int same = (numbers[2] == room->columns) && (numbers[3] == room->rows) && (numbers[0] > 0.0);
    // a name is below REDDO2D_CHAIN_BYTES
    const StatementWord name = {
        room->args->name,
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = room->args->name, .cap = REDDO2D_CHAIN_BYTES)};
    room_begun(room, 0u, MAP_WORD_FORMAT);
    mmgr_line_ch(room->out, ' ');
    if (room->carried)
    {
        map_carry_back(room->out, room->format);
    }
    else
    {
        mmgr_line_put(room->out, map_word_at(MAP_WORD_GAMEMAKER2024));
    }
    mmgr_line_ch(room->out, '\n');
    RoomStatement inside;
    StatementWord own;
    unsigned int next = room->properties;
    while (room_property_next(room, &next, &inside, &own))
    {
        if (room_begins(own, MAP_WORD_BLANK))
        {
            map_carry_back(room->out, room_value(&inside, MAP_WORD_VALUE));
            mmgr_line_ch(room->out, '\n');
        }
    }
    room_begun(room, 0u, MAP_WORD_MAP);
    room_word_put(room, MAP_WORD_NAME);
    mmgr_line_ch(room->out, ' ');
    // the file of a room can have its name in other letters, and the name in the room then stays
    const StatementWord own_name = room_carried(room, room->properties, MAP_WORD_NAME);
    const int renamed = (own_name.text == EMBED_NULL) || (own_name.length != name.length) ||
                        !EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = own_name.text, .cap = own_name.length,
                                    .other = name.text, .other_len = name.length, .other_cap = name.length, .ci = 1);
    room_text_put(room, renamed ? name : own_name);
    if (!room->carried)
    {
        room_word_put(room, MAP_WORD_PARENT);
        room_word_put(room, MAP_WORD_NULL);
        room_truth_put(room, MAP_WORD_CLEAR_VIEW, 0);
    }
    room_number_put(room, MAP_WORD_HEIGHT, same ? numbers[1] : room->height);
    room_number_put(room, MAP_WORD_WIDTH, same ? numbers[0] : room->width);
    // a place of the creation order goes out with that order
    next = room->properties;
    while (room_property_next(room, &next, &inside, &own))
    {
        if ((own.length != 0u) && !room_begins(own, MAP_WORD_BODY) && !room_begins(own, MAP_WORD_ORDER_PLACE) &&
            !room_begins(own, MAP_WORD_BLANK) && !map_carry_listed(own, MAP_WORDS_BACK_ROOM))
        {
            mmgr_line_ch(room->out, ' ');
            map_carry_back(room->out, own);
            mmgr_line_ch(room->out, ' ');
            map_carry_back(room->out, room_value(&inside, MAP_WORD_VALUE));
        }
    }
    mmgr_line_put(room->out, " :\n");
}

// The cells of the room at the counts of the first walk. The answer is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int room_cells_taken(Room *room)
{
    const CellOwner *const owner = room->args->owner;
    // the count of the objects is at most REDDO2D_MAP_OBJECTS
    room->names = (StatementWord *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)room->objects + 1u) * EMBED_SIZEOF(StatementWord), owner);
    room->images = (RoomImage *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)room->images_count + 1u) * EMBED_SIZEOF(RoomImage), owner);
    // a place with a line of its own is a property of the map
    room->orders = (RoomOrder *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)room->objects + room->orders_room + 1u) * EMBED_SIZEOF(RoomOrder), owner);
    const int taken = (room->names != EMBED_NULL) && (room->images != EMBED_NULL) && (room->orders != EMBED_NULL);
    return taken ? REDDO2D_READ : REDDO2D_NO_CELL;
}

static void room_cells_ended(Room *room)
{
    void *const cells[] = {room->orders, room->images, room->names};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(cells) / EMBED_SIZEOF(cells[0])); at += 1u)
    {
        if (cells[at] != EMBED_NULL)
        {
            g_platform_guard->buf_release(cells[at], room->args->owner);
        }
    }
}

unsigned int reddo2d_map_room_put(const Reddo2dMapRoomCfg *args)
{
    Room room;
    unsigned int at = 0u;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &room, .val = 0, .bytes = EMBED_SIZEOF(room));
    room.args = args;
    room.out = &args->text_out->line;
    // a program with no words can not read a map
    unsigned int answer = map_words_ready() ? room_walked(&room, 0, &at) : REDDO2D_UNKNOWN;
    answer = ((answer == REDDO2D_READ) && (room.objects > REDDO2D_MAP_OBJECTS)) ? REDDO2D_TOO_LARGE : answer;
    answer = (answer == REDDO2D_READ) ? room_cells_taken(&room) : answer;
    answer = (answer == REDDO2D_READ) ? room_walked(&room, 1, &at) : answer;
    if (answer == REDDO2D_READ)
    {
        room_head_put(&room);
        answer = room_orders_put(&room, &at);
        room.named = 0u;
        answer = (answer == REDDO2D_READ) ? room_layers_put(&room, REDDO2D_NONE, 0, &at) : answer;
        if ((room.color.length != 0u) && !room.grounded)
        {
            room_begun(&room, 1u, MAP_WORD_IMAGELAYER);
            room_word_put(&room, MAP_WORD_NAME);
            room_word_put(&room, MAP_WORD_BACKGROUND);
            room_number_put(&room, MAP_WORD_DEPTH, room.depth);
            room_truth_put(&room, MAP_WORD_STRETCH, 0);
            room_number_put(&room, MAP_WORD_COLOUR, room_color(room.color, 4278190080.0));
            mmgr_line_ch(room.out, '\n');
        }
        (void)room_body_put(&room, room.properties, 1);
        for (unsigned int view = 0u; !room.carried && (view < ROOM_VIEWS); view += 1u)
        {
            room_begun(&room, 1u, MAP_WORD_VIEW);
            mmgr_line_ch(room.out, '\n');
        }
        room_end_put(&room, 0u);
        answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(room.out)) ? REDDO2D_TOO_LARGE : answer;
    }
    room_cells_ended(&room);
    const Reddo2dXml text = {.text = args->text, .length = args->length};
    *args->line_out =
        (answer != REDDO2D_READ) ? EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &text, .at = at) : 0u;
    if (answer == REDDO2D_READ)
    {
        map_past_noted(&(Reddo2dMapTextCfg){.text = args->text, .length = args->length, .notes_out = args->notes_out});
    }
    return answer;
}
