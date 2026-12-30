// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_room_tiles.c: the layers of tiles and the image layers of Tiled as those of a room of GameMaker.
//
// The bits of a tile are those of the public HTML5 runtime of GameMaker, as in map_convert_room.c. The first tile of a
// tileset is always the empty one there
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_room_internal.h"
#include "memoria_operor/memoria_operor.h"

// the bits of a tile of GameMaker: a flip across, one down, and a turn. The highest index has the bits below them
#define ROOM_ACROSS 0x10000000u
#define ROOM_DOWN 0x20000000u
#define ROOM_TURN 0x40000000u
#define ROOM_INDEX 0x0007ffffu
// the words between two numbers of a row
#define ROOM_BETWEEN " ,\t"

// The tiles of a layer that one tileset has. `from` is the place after the line of the layer, and `columns` and `rows`
// are the size of the layer of the room. `wide` is the width of the layer of the map. It tells the rows apart, as a
// file can have its tiles on lines of any length. With `write` the tiles go out as rows, and else the walk counts them.
//
// `empties` is the property with the two numbers of the empty places (map_convert_room.c), EMBED_NULL for its text
// where all of them are 0. `count` has the tiles, `lost` the first tiles of the tileset, and `outside` the tiles past
// the size
typedef struct
{
    unsigned int from;
    unsigned int tileset;
    double wide;
    double columns;
    double rows;
    int write;
    StatementWord empties;
    unsigned int count;
    unsigned int lost;
    unsigned int outside;
} RoomRows;

// The next empty place of the property `empties`: whether it has the number of no tile
typedef struct
{
    StatementWord none;
    unsigned int at;
    double left;
    int absent;
} RoomEmpties;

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

// the next count of the places of the property `text` into `empties`
static void room_run_next(StatementWord text, RoomEmpties *empties)
{
    const StatementWord word = json_number_next(text, &empties->at);
    double number = 0.0;
    // after the last count the other places have the same number as those of the last one
    const int read = (word.length != 0u) && (statement_number(word, &number) == REDDO2D_READ);
    empties->left = read ? number : 4294967296.0;
    empties->absent = read ? !empties->absent : empties->absent;
}

// the tile `gid` at the next place onto the row
static void room_place_put(const Room *room, const RoomRows *rows, embed_u32 gid, int own, RoomEmpties *empties)
{
    const unsigned int first = (room->tilesets_count != 0u) ? room->tilesets[rows->tileset].first : 1u;
    // a run can have no place, as the first one of a layer that begins with no tile
    while ((rows->empties.text != EMBED_NULL) && (empties->left < 1.0))
    {
        room_run_next(rows->empties, empties);
    }
    empties->left -= 1.0;
    const int tile = own && ((gid & REDDO2D_MAP_GID) != first);
    mmgr_line_ch(room->out, ' ');
    if (!tile && empties->absent)
    {
        (void)mmgr_line_put_n(room->out, empties->none.text, empties->none.length);
    }
    else
    {
        mmgr_line_decimal(room->out, tile ? room_tile(gid, first) : 0u, 1u);
    }
}

// The tiles of the layer of `rows`. The answer is REDDO2D_READ, or REDDO2D_NUMBER for a tile that does not read
static unsigned int room_rows(const Room *room, RoomRows *rows)
{
    const int some = room->tilesets_count != 0u;
    const unsigned int first = some ? room->tilesets[rows->tileset].first : 1u;
    // the tilesets have their gids in order
    const unsigned int end = (some && ((rows->tileset + 1u) < room->tilesets_count))
                                 ? room->tilesets[rows->tileset + 1u].first
                                 : (REDDO2D_MAP_GID + 1u);
    RoomEmpties empties = {.absent = 1};
    if (rows->empties.text != EMBED_NULL)
    {
        empties.none = json_number_next(rows->empties, &empties.at);
        room_run_next(rows->empties, &empties);
    }
    empties.absent = (rows->empties.text != EMBED_NULL) && empties.absent;
    unsigned int next = rows->from;
    double across = 0.0;
    double down = 0.0;
    int begun = 0;
    rows->count = 0u;
    rows->lost = 0u;
    rows->outside = 0u;
    while (next < room->args->length)
    {
        const StatementLine line = statement_line(room->args->text, room->args->length, next);
        const int row = (line.length != 0u) &&
                        (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = line.text, .at = 0u) != EMBED_FALSE);
        // a layer with no body has no rows, and the next layer is not its own
        if ((begun && !row) || statement_begins(line, "layer") || statement_begins(line, "objectgroup"))
        {
            break;
        }
        next = line.next;
        begun = begun || row;
        unsigned int at = 0u;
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
            const int own = some && (bare >= first) && (bare < end) && ((bare - first) <= ROOM_INDEX);
            const int inside = (across < rows->columns) && (down < rows->rows);
            rows->count += own ? 1u : 0u;
            rows->lost += (own && (bare == first)) ? 1u : 0u;
            rows->outside += (own && !inside) ? 1u : 0u;
            if (rows->write && inside)
            {
                mmgr_line_put(room->out, (across == 0.0) ? "     " : "");
                room_place_put(room, rows, gid, own, &empties);
                mmgr_line_put(room->out, ((across + 1.0) == rows->columns) ? "\n" : "");
            }
            const int last = (across + 1.0) >= rows->wide;
            across = last ? 0.0 : (across + 1.0);
            down += last ? 1.0 : 0.0;
            at += length;
            at += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = line.text + at, .cap = line.length - at,
                                           .other = ROOM_BETWEEN);
        }
    }
    return REDDO2D_READ;
}

unsigned int room_tiles_put(Room *room, const RoomStatement *statement)
{
    static const char *const s_tiles_keys[] = {MAP_CARRY_LAYER,
                                               MAP_CARRY_DEPTH,
                                               MAP_CARRY_EMPTY,
                                               MAP_CARRY_TILESET,
                                               MAP_CARRY_WIDTH,
                                               MAP_CARRY_HEIGHT,
                                               "x",
                                               "y",
                                               EMBED_NULL};
    const StatementWord none = {"", 0u};
    const unsigned int properties = room_properties(room, statement);
    const StatementWord bare = room_carried(room, properties, MAP_CARRY_TILESET);
    // a second layout of a layer has a plain list of its tiles
    const StatementWord own = room_carried(room, properties, MAP_CARRY_LAYER);
    const int packed = room->packed && ((own.text == EMBED_NULL) || statement_word_is(own, "layer"));
    const double columns = room_number(statement, "width", 0.0);
    const double rows = room_number(statement, "height", 0.0);
    RoomRows walk = {.from = statement->next,
                     .wide = columns,
                     .columns = room_carried_number(room, properties, MAP_CARRY_WIDTH, columns),
                     .rows = room_carried_number(room, properties, MAP_CARRY_HEIGHT, rows),
                     .empties = room_carried(room, properties, MAP_CARRY_EMPTY)};
    // a layer that is smaller in Tiled now has the size there
    walk.columns = (walk.columns < columns) ? walk.columns : columns;
    walk.rows = (walk.rows < rows) ? walk.rows : rows;
    unsigned int used = 0u;
    unsigned int outside = 0u;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < room->tilesets_count); at += 1u)
    {
        walk.tileset = at;
        answer = room_rows(room, &walk);
        used += (walk.count != 0u) ? 1u : 0u;
        outside += walk.outside;
    }
    if (outside != 0u)
    {
        // a tile past the size that the layer had gives it the size of the map
        walk.columns = columns;
        walk.rows = rows;
        walk.empties = (StatementWord){EMBED_NULL, 0u};
    }
    // a layer with no tile has the name of its tileset as a property
    const int empty = (used == 0u) && (bare.text != EMBED_NULL);
    if ((answer == REDDO2D_READ) && (used == 0u) && !empty)
    {
        room_noted(room, statement->at, "a layer with no tile stays out, as a layer of a room has a tileset");
    }
    const unsigned int turns = empty ? 1u : room->tilesets_count;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < turns); at += 1u)
    {
        walk.tileset = at;
        walk.write = 0;
        answer = room_rows(room, &walk);
        if ((answer != REDDO2D_READ) || ((walk.count == 0u) && !empty))
        {
            continue;
        }
        const StatementWord name = empty ? bare : room->tilesets[at].name;
        room_layer_begun(room, statement, (own.text != EMBED_NULL) ? EMBED_NULL : "layer", (used > 1u) ? name : none);
        room_offset_put(room, statement);
        room_number_put(room, "height", walk.rows);
        room_number_put(room, "width", walk.columns);
        mmgr_line_put(room->out, " tileset ");
        room_text_put(room, name);
        room_words_put(room, properties, s_tiles_keys, EMBED_NULL);
        // the tiles are the last member of a layer, and the lines of its body come before them
        mmgr_line_put(room->out, " :\n");
        (void)room_body_put(room, properties, 1);
        mmgr_line_put(room->out, packed ? "    data.packed :\n" : "    data :\n");
        walk.write = 1;
        answer = room_rows(room, &walk);
        mmgr_line_put(room->out, "    end\n  end\n");
        if (walk.lost != 0u)
        {
            room_noted(room, statement->at, "the first tile of a tileset is empty in GameMaker, and the layer has it");
        }
    }
    return answer;
}

// the image of the background is the statement `image` of its body
unsigned int room_image_put(Room *room, const RoomStatement *statement)
{
    static const char *const s_image_keys[] = {
        MAP_CARRY_LAYER, MAP_CARRY_DEPTH, MAP_CARRY_GROUND, MAP_CARRY_IMAGE, MAP_CARRY_IMAGE_NAME, "x", "y",
        EMBED_NULL};
    // a background with no picture has its sprite as a word, where it has one
    static const char *const s_bare_keys[] = {MAP_CARRY_LAYER, MAP_CARRY_DEPTH, MAP_CARRY_GROUND, "x", "y", EMBED_NULL};
    RoomStatement inside = *statement;
    StatementWord source = {"", 0u};
    unsigned int answer = REDDO2D_READ;
    unsigned int next = statement->next;
    unsigned int depth = statement->body ? 1u : 0u;
    while ((depth != 0u) && (source.length == 0u) && (answer == REDDO2D_READ) && (next < room->args->length))
    {
        answer = room_statement(room, next, &inside);
        next = inside.next;
        source = room_is(&inside, "image") ? room_value(&inside, "source") : source;
        depth = depth + (inside.body ? 1u : 0u) - (room_is(&inside, "end") ? 1u : 0u);
    }
    const unsigned int properties = room_properties(room, statement);
    const int carried = room_carried(room, properties, MAP_CARRY_LAYER).text != EMBED_NULL;
    if ((answer != REDDO2D_READ) || ((source.length == 0u) && !carried))
    {
        return answer;
    }
    const StatementWord none = {"", 0u};
    room_layer_begun(room, statement, carried ? EMBED_NULL : "imagelayer", none);
    room_offset_put(room, statement);
    mmgr_line_put(room->out, statement_word_is(room_value(statement, "repeatx"), "1") ? " htiled true" : "");
    mmgr_line_put(room->out, statement_word_is(room_value(statement, "repeaty"), "1") ? " vtiled true" : "");
    mmgr_line_put(room->out, carried ? "" : " stretch false");
    if (source.length != 0u)
    {
        // the id of a room of GameMaker 2.0 goes with the sprite that it came with
        const StatementWord name = room_sprite(source);
        const StatementWord own = room_carried(room, properties, MAP_CARRY_IMAGE_NAME);
        const int same =
            (own.text != EMBED_NULL) && (own.length == name.length) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text, .other = name.text, .bytes = own.length) == 0);
        mmgr_line_put(room->out, " image ");
        room_text_put(room, same ? room_carried(room, properties, MAP_CARRY_IMAGE) : name);
        const double color = room_color(room_value(statement, "tintcolor"), 4294967295.0);
        if (carried || (color != 4294967295.0))
        {
            room_number_put(room, "colour", color);
        }
    }
    const int ground = room_carried(room, properties, MAP_CARRY_GROUND).text != EMBED_NULL;
    if (ground && (room->color.length != 0u))
    {
        room_number_put(room, "colour", room_color(room->color, 4278190080.0));
    }
    room->grounded = room->grounded || ground;
    room_words_put(room, properties, (source.length != 0u) ? s_image_keys : s_bare_keys, EMBED_NULL);
    const int body = room_body_put(room, properties, 0) != 0u;
    mmgr_line_put(room->out, body ? " :\n" : "\n");
    (void)room_body_put(room, properties, 1);
    mmgr_line_put(room->out, body ? "  end\n" : "");
    return REDDO2D_READ;
}
