// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_merge_tile.c: the tiles and the values of a level of LDtk against its map of Tiled (map_merge.h).
//
// LDtk takes a tile that a person placed from the number of its cell, the first number of `d`. It takes a tile
// of a rule from its place, and it drops one whose rule is not in the project. Thus a new tile of a rule gets the rule
// of another tile of its layer
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_merge_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

// the marks between two numbers of a row
#define MERGE_BETWEEN " ,\t"

// The gids of the layer at `line` of the map `map` into the `count` places at `gids`, by rows of `wide`. A file can
// have its tiles on lines of any length. The answer is REDDO2D_READ, or REDDO2D_NUMBER for a tile that does not read
static unsigned int cells_read(const MergeMap *map, unsigned int line, embed_u32 *gids, unsigned int count)
{
    StatementLine own = statement_line(map->cfg.text, map->cfg.length, line);
    unsigned int filled = 0u;
    int begun = 0;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = gids, .val = 0, .bytes = (embed_word)count * EMBED_SIZEOF(embed_u32));
    while (own.next < map->cfg.length)
    {
        own = statement_line(map->cfg.text, map->cfg.length, own.next);
        const int row =
            (own.length != 0u) && (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = own.text, .at = 0u) != EMBED_FALSE);
        if ((begun && !row) || statement_begins(own, map_word_at(MAP_WORD_LAYER)) ||
            statement_begins(own, map_word_at(MAP_WORD_OBJECTGROUP)))
        {
            break;
        }
        begun = begun || row;
        unsigned int at = 0u;
        // a tile is a step, and a span jumps over the marks between two of them
        while (row && (at < own.length))
        {
            const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = own.text + at,
                                                                 .cap = own.length - at, .other = MERGE_BETWEEN);
            double number = 0.0;
            if ((statement_number((StatementWord){own.text + at, length}, &number) != REDDO2D_READ) || (number < 0.0) ||
                (number > 4294967295.0))
            {
                return REDDO2D_NUMBER;
            }
            if (filled < count)
            {
                // the comparison above holds the gid
                gids[filled] = (embed_u32)number;
            }
            filled += 1u;
            at += length;
            at += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = own.text + at, .cap = own.length - at,
                                           .other = MERGE_BETWEEN);
        }
    }
    return REDDO2D_READ;
}

// The number of LDtk of the tile `gid` of the tileset `tileset`, whose columns Tiled counts in another way
static unsigned int tile_index(const ConvertTileset *tileset, embed_u32 gid)
{
    const unsigned int place = (gid & REDDO2D_MAP_GID) - tileset->first;
    return ((place / tileset->wide) * tileset->columns) + (place % tileset->wide);
}

// Whether the layer of `trace` can have the tile `gid`, with a note where it can not
static int tile_fits(const Merge *merge, const ConvertTrace *trace, embed_u32 gid)
{
    const ConvertTileset *const tileset = (gid != REDDO2D_NONE) ? merge_tileset(merge, gid) : EMBED_NULL;
    const StatementWord name = convert_text(merge->convert, trace->layer, MAP_WORD_NAME);
    if ((tileset == EMBED_NULL) || (tileset != convert_tileset(merge->convert, trace->layer)))
    {
        merge_noted(merge, name, "reddo2d.note.layer-one-tileset");
        return 0;
    }
    if ((gid & REDDO2D_MAP_FLIP_DIAGONAL) != 0u)
    {
        merge_noted(merge, name, "reddo2d.note.tile-turn");
    }
    return 1;
}

// The count of the numbers of the member `key` of the node `node`
static unsigned int tile_numbers(const Merge *merge, unsigned int node, const char *key)
{
    const JsonNode *const nodes = merge->convert->tree->nodes;
    const unsigned int child = (node != REDDO2D_NONE) ? json_child(merge->convert->tree, node, key) : REDDO2D_NONE;
    return ((child != REDDO2D_NONE) && (nodes[child].kind == JSON_NUMBERS)) ? json_numbers_counted(nodes[child].text)
                                                                            : 0u;
}

// The tile `gid` at `x` and `y` as an object of the layer of `trace`. `node` is the tile that it is from, and `like`
// one with the members that it gets. With `fresh` it is a new one, whose rule is that of `like`
static void tile_put(Merge *merge, const ConvertTrace *trace, unsigned int like, int fresh, embed_u32 gid, double x,
                     double y)
{
    const StatementWords *const keys = map_words(MAP_WORDS_TILE_MEMBERS);
    const Convert *const convert = merge->convert;
    const JsonNode *const nodes = convert->tree->nodes;
    const ConvertTileset *const tileset = merge_tileset(merge, gid);
    const unsigned int size = convert_count(convert, trace->layer, MAP_WORD_TILEWIDTH);
    const unsigned int columns = convert_count(convert, trace->layer, MAP_WORD_WIDTH);
    const unsigned int index = tile_index(tileset, gid);
    const unsigned int step = tileset->size + tileset->spacing;
    const unsigned int flips =
        (((gid & REDDO2D_MAP_FLIP_ACROSS) != 0u) ? 1u : 0u) | (((gid & REDDO2D_MAP_FLIP_DOWN) != 0u) ? 2u : 0u);
    const int ruled =
        json_word_is(convert_text(convert, trace->layer, MAP_WORD_TYPE), map_word_at(MAP_WORD_TYPE_TILES)) == 0;
    const double cell =
        (size != 0u) ? (((double)(unsigned int)(y / size) * columns) + (double)(unsigned int)(x / size)) : 0.0;
    const StatementWord none = {"", 0u};
    // a layer with no tile yet has no other one to be like, and the members are then those of the document
    const unsigned int members = (like != REDDO2D_NONE) ? nodes[like].count : keys->count;
    unsigned int child = like + 1u;
    merge_open(merge, JSON_OBJECT, none);
    for (unsigned int at = 0u; at < members; at += 1u)
    {
        const StatementWord key = (like != REDDO2D_NONE) ? nodes[child].key : convert_word(keys->words[at]);
        if (json_word_is(key, map_word_at(MAP_WORD_PX)))
        {
            merge_pair(merge, key, x, y);
        }
        else if (json_word_is(key, map_word_at(MAP_WORD_SRC)))
        {
            // the numbers of a tileset are below 32 bits
            merge_pair(merge, key, (double)(tileset->margin + ((index % tileset->columns) * step)),
                       (double)(tileset->margin + ((index / tileset->columns) * step)));
        }
        else if (json_word_is(key, map_word_at(MAP_WORD_F)) || json_word_is(key, map_word_at(MAP_WORD_T)))
        {
            merge_number(merge, key, json_word_is(key, map_word_at(MAP_WORD_F)) ? (double)flips : (double)index);
        }
        else if (json_word_is(key, map_word_at(MAP_WORD_D)))
        {
            // an early version has the tile there too, after the cell
            const unsigned int count = tile_numbers(merge, like, "d");
            // a tile that stays on its place keeps its cell, as a rule can draw past its own cell
            const int stays = !fresh && merge_near(convert_number(convert, like, MAP_WORD_AT, 0u, 0.0), x) &&
                              merge_near(convert_number(convert, like, MAP_WORD_AT, 1u, 0.0), y);
            const unsigned int which = ruled ? 1u : 0u;
            unsigned int begun = 0u;
            VerbaLinea *const line = merge_words(merge, &begun);
            if (ruled)
            {
                mmgr_line_general(line,
                                  (like != REDDO2D_NONE) ? convert_number(convert, like, MAP_WORD_D, 0u, 0.0) : 0.0,
                                  15u, 0u, EMBED_FALSE);
                mmgr_line_ch(line, ',');
            }
            mmgr_line_general(line, stays ? convert_number(convert, like, MAP_WORD_D, which, cell) : cell, 15u, 0u,
                              EMBED_FALSE);
            if (count > (which + 1u))
            {
                mmgr_line_ch(line, ',');
                mmgr_line_decimal(line, index, 1u);
            }
            merge_words_ended(merge, JSON_NUMBERS, key, begun);
        }
        else if (json_word_is(key, map_word_at(MAP_WORD_A)) && (fresh || (like == REDDO2D_NONE)))
        {
            merge_number(merge, key, 1.0);
        }
        else if (json_word_is(key, map_word_at(MAP_WORD_COORD_ID)) || json_word_is(key, map_word_at(MAP_WORD_TILE_ID)))
        {
            merge_number(merge, key, json_word_is(key, map_word_at(MAP_WORD_COORD_ID)) ? cell : (double)index);
        }
        else
        {
            merge_copy(merge, child);
        }
        child = (like != REDDO2D_NONE) ? nodes[child].next : child;
    }
    merge_close(merge);
}

// the tile `node` of the project gives its place to the tile `gid` at `x` and `y`, and with a gid of 0 it goes
static void tile_changed(Merge *merge, const ConvertTrace *trace, unsigned int node, embed_u32 gid, double x, double y)
{
    merge_edit(merge, node, MERGE_PLACE);
    if (gid != 0u)
    {
        tile_put(merge, trace, node, 0, gid, x, y);
    }
    merge_edit_ended(merge);
}

// The tile `gid` at `x` and `y` as a new one of the layer of `trace`, whose node is the list. It has the members and
// the rule of the last tile
static void tile_added(Merge *merge, const ConvertTrace *trace, embed_u32 gid, double x, double y)
{
    const JsonNode *const nodes = merge->convert->tree->nodes;
    unsigned int last = REDDO2D_NONE;
    for (unsigned int each = trace->node + 1u; each < nodes[trace->node].next; each = nodes[each].next)
    {
        last = each;
    }
    if ((last == REDDO2D_NONE) &&
        !json_word_is(convert_text(merge->convert, trace->layer, MAP_WORD_TYPE), map_word_at(MAP_WORD_TYPE_TILES)))
    {
        merge_noted(merge, convert_text(merge->convert, trace->layer, MAP_WORD_NAME), "reddo2d.note.layer-rules");
        return;
    }
    merge_edit(merge, trace->node, MERGE_NEW);
    tile_put(merge, trace, last, 1, gid, x, y);
    merge_edit_ended(merge);
}

// The value of the tile `gid` of the layer of `trace` into `value`, `0` for no tile. 1, or 0 with a note for a tile of
// another tileset
static int value_of(const Merge *merge, const ConvertTrace *trace, embed_u32 gid, StatementWord *value)
{
    const Convert *const convert = merge->convert;
    const Convert *const defs = (convert->defs != EMBED_NULL) ? convert->defs : convert;
    const ConvertTileset *const tileset = convert_value_tileset(convert, trace->layer);
    *value = (StatementWord){"0", 1u};
    if (gid == 0u)
    {
        return 1;
    }
    if ((gid == REDDO2D_NONE) || (merge_tileset(merge, gid) != tileset))
    {
        merge_noted(merge, convert_text(convert, trace->layer, MAP_WORD_NAME), "reddo2d.note.layer-values");
        return 0;
    }
    unsigned int node = tileset->values + 1u;
    for (unsigned int left = (gid & REDDO2D_MAP_GID) - tileset->first; left != 0u; left -= 1u)
    {
        node = defs->tree->nodes[node].next;
    }
    *value = convert_text(defs, node, MAP_WORD_VALUE);
    return 1;
}

// The values of the layer of `trace` with the new gid of each place whose `changed` is above 0. A place with no change
// keeps its word, as a value with no color has no tile
static void values_put(Merge *merge, const ConvertTrace *trace, const embed_u32 *gids, const embed_u32 *changed)
{
    const JsonNode *const node = &merge->convert->tree->nodes[trace->node];
    unsigned int begun = 0u;
    unsigned int at = 0u;
    unsigned int place = 0u;
    merge_edit(merge, trace->node, MERGE_PLACE);
    VerbaLinea *const line = merge_words(merge, &begun);
    const unsigned int count = convert_count(merge->convert, trace->layer, MAP_WORD_WIDTH) *
                               convert_count(merge->convert, trace->layer, MAP_WORD_HEIGHT);
    for (StatementWord word = json_number_next(node->text, &at); word.length != 0u;
         word = json_number_next(node->text, &at))
    {
        StatementWord value;
        const int other = (place < count) && (changed[place] != 0u) && value_of(merge, trace, gids[place], &value);
        mmgr_line_put(line, (place != 0u) ? "," : "");
        (void)mmgr_line_put_n(line, other ? value.text : word.text, other ? value.length : word.length);
        place += 1u;
    }
    merge_words_ended(merge, JSON_NUMBERS, node->key, begun);
    merge_edit_ended(merge);
}

// The changes of the tiles of the layer of `trace`, whose new gids are in `gids` and whose places with a change are
// above 0 in `changed`. A tile of the list has the count of those below it on its place
static void tiles_changed(Merge *merge, const ConvertTrace *trace, const embed_u32 *gids, embed_u32 *changed,
                          unsigned int columns, unsigned int rows)
{
    const Convert *const convert = merge->convert;
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int size = merge->convert->grid;
    const unsigned int count = columns * rows;
    for (unsigned int tile = trace->node + 1u; tile < nodes[trace->node].next; tile = nodes[tile].next)
    {
        const unsigned int place = convert_place(convert, tile, size, columns, rows);
        if ((place == REDDO2D_NONE) || (changed[place] == 0u))
        {
            continue;
        }
        // the count begins at 1 for the tile below the others
        if (changed[place] == (trace->part + 1u))
        {
            const embed_u32 gid = gids[place];
            if ((gid == 0u) || tile_fits(merge, trace, gid))
            {
                tile_changed(merge, trace, tile, gid, (double)(place % columns) * size,
                             (double)(place / columns) * size);
            }
            changed[place] = 0u;
            continue;
        }
        changed[place] += 1u;
    }
    // a place that no tile took has a new one
    for (unsigned int place = 0u; place < count; place += 1u)
    {
        if ((changed[place] != 0u) && (gids[place] != 0u) && tile_fits(merge, trace, gids[place]))
        {
            tile_added(merge, trace, gids[place], (double)(place % columns) * size, (double)(place / columns) * size);
        }
    }
}

unsigned int merge_cells(Merge *merge, const ConvertTrace *trace, const MergeEntry *own, const MergeEntry *given)
{
    RoomStatement one;
    RoomStatement other;
    const CellOwner *const owner = merge->args->owner;
    unsigned int answer = room_statement(&merge->own.room, own->at, &one);
    answer = (answer == REDDO2D_READ) ? room_statement(&merge->given.room, given->at, &other) : answer;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // the sizes of the first map are those of the conversion, and those of the other one have their bound here
    const unsigned int columns = (unsigned int)room_number(&one, MAP_WORD_WIDTH, 0.0);
    const unsigned int rows = (unsigned int)room_number(&one, MAP_WORD_HEIGHT, 0.0);
    const double wide = room_number(&other, MAP_WORD_WIDTH, 0.0);
    const double high = room_number(&other, MAP_WORD_HEIGHT, 0.0);
    if ((wide < 1.0) || (high < 1.0) || ((wide * high) > (double)REDDO2D_MAP_PLACES))
    {
        return REDDO2D_TOO_LARGE;
    }
    const unsigned int across = (unsigned int)wide;
    const unsigned int count = columns * rows;
    const unsigned int others = across * (unsigned int)high;
    const embed_word places = ((embed_word)count * 3u) + others + 1u;
    embed_u32 *const cell = (embed_u32 *)g_platform_guard->temporary_buf_alloc(places * EMBED_SIZEOF(embed_u32), owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    embed_u32 *const changed = &cell[count];
    embed_u32 *const gids = &cell[2u * count];
    embed_u32 *const back = &cell[3u * count];
    answer = cells_read(&merge->own, own->at, cell, count);
    answer = (answer == REDDO2D_READ) ? cells_read(&merge->given, given->at, back, others) : answer;
    unsigned int some = 0u;
    for (unsigned int place = 0u; (answer == REDDO2D_READ) && (place < count); place += 1u)
    {
        const unsigned int column = place % columns;
        const unsigned int row = place / columns;
        const int there = (column < across) && (row < (others / across));
        // a map that is smaller in Tiled leaves the other tiles as they are
        const embed_u32 gid = there ? merge_gid(merge, back[(row * across) + column]) : cell[place];
        gids[place] = gid;
        changed[place] = (gid != cell[place]) ? 1u : 0u;
        some += changed[place];
    }
    if ((answer == REDDO2D_READ) && (some != 0u) && (trace->kind == CONVERT_TILES))
    {
        tiles_changed(merge, trace, gids, changed, columns, rows);
    }
    if ((answer == REDDO2D_READ) && (some != 0u) && (trace->kind == CONVERT_VALUES))
    {
        values_put(merge, trace, gids, changed);
    }
    g_platform_guard->buf_release(cell, owner);
    return answer;
}

// The gid and the top left of the object at `entry` of the map `map`. 1, or 0 for one that does not read
static int tile_object(const MergeMap *map, const MergeEntry *entry, double *gid, double *x, double *y)
{
    RoomStatement statement;
    if (room_statement(&map->room, entry->at, &statement) != REDDO2D_READ)
    {
        return 0;
    }
    *gid = room_number(&statement, MAP_WORD_GID, 0.0);
    *x = room_number(&statement, MAP_WORD_X, 0.0);
    // an object of a tile has its place at its bottom left
    *y = room_number(&statement, MAP_WORD_Y, 0.0) - room_number(&statement, MAP_WORD_HEIGHT, 0.0);
    return (*gid >= 0.0) && (*gid <= 4294967295.0);
}

// the place of the value at `x` and `y` in the layer of `trace`, REDDO2D_NONE for one past the layer
static unsigned int value_place(const Merge *merge, const ConvertTrace *trace, double x, double y)
{
    const Convert *const convert = merge->convert;
    const double size = (double)convert_count(convert, trace->layer, MAP_WORD_TILEWIDTH);
    const unsigned int columns = convert_count(convert, trace->layer, MAP_WORD_WIDTH);
    const unsigned int rows = convert_count(convert, trace->layer, MAP_WORD_HEIGHT);
    // the middle of the tile is in its cell, also after a move that is not on the grid
    const double across = (size > 0.0) ? ((x + (0.5 * size)) / size) : -1.0;
    const double down = (size > 0.0) ? ((y + (0.5 * size)) / size) : -1.0;
    const int there = (across >= 0.0) && (down >= 0.0) && (across < (double)columns) && (down < (double)rows);
    // the comparisons come first, and thus each cast holds the place
    return there ? (((unsigned int)down * columns) + (unsigned int)across) : REDDO2D_NONE;
}

void merge_tile_object(Merge *merge, const ConvertTrace *trace, const MergeEntry *own, const MergeEntry *given)
{
    double numbers[2][3] = {{0.0}};
    if (!tile_object(&merge->own, own, &numbers[0][0], &numbers[0][1], &numbers[0][2]) ||
        ((given != EMBED_NULL) && !tile_object(&merge->given, given, &numbers[1][0], &numbers[1][1], &numbers[1][2])))
    {
        return;
    }
    // the numbers above are below 32 bits
    const embed_u32 before = (embed_u32)numbers[0][0];
    const embed_u32 gid = (given != EMBED_NULL) ? merge_gid(merge, (embed_u32)numbers[1][0]) : 0u;
    const int stays = (given != EMBED_NULL) && (gid == before) && merge_near(numbers[0][1], numbers[1][1]) &&
                      merge_near(numbers[0][2], numbers[1][2]);
    if (stays)
    {
        return;
    }
    if ((gid == 0u) || tile_fits(merge, trace, gid))
    {
        tile_changed(merge, trace, trace->node, gid, numbers[1][1], numbers[1][2]);
    }
}

unsigned int merge_value_objects(Merge *merge, const ConvertTrace *trace, const MergeEntry *given)
{
    const Convert *const convert = merge->convert;
    const CellOwner *const owner = merge->args->owner;
    const unsigned int count =
        convert_count(convert, trace->layer, MAP_WORD_WIDTH) * convert_count(convert, trace->layer, MAP_WORD_HEIGHT);
    embed_u32 *const gids = (embed_u32 *)g_platform_guard->temporary_buf_alloc(
        (((embed_word)count * 3u) + 1u) * EMBED_SIZEOF(embed_u32), owner);
    if (gids == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    embed_u32 *const changed = &gids[count];
    embed_u32 *const before = &gids[2u * count];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = gids, .val = 0,
               .bytes = ((embed_word)count * 3u) * EMBED_SIZEOF(embed_u32));
    double gid = 0.0;
    double x = 0.0;
    double y = 0.0;
    // the places of the first map are in the trace
    for (unsigned int at = 0u; at < merge->trace_count; at += 1u)
    {
        const ConvertTrace *const each = &merge->trace[at];
        const MergeEntry *const own = ((each->kind == CONVERT_VALUE) && (each->layer == trace->layer))
                                          ? merge_entry(merge->own.objects, merge->own.objects_count, each->id)
                                          : EMBED_NULL;
        if ((own != EMBED_NULL) && (each->part < count) && tile_object(&merge->own, own, &gid, &x, &y))
        {
            // the read of an object holds its gid
            before[each->part] = (embed_u32)gid;
        }
    }
    for (unsigned int at = 0u; at < merge->given.objects_count; at += 1u)
    {
        const MergeEntry *const entry = &merge->given.objects[at];
        if ((entry->holder != given->id) || !tile_object(&merge->given, entry, &gid, &x, &y))
        {
            continue;
        }
        const unsigned int place = value_place(merge, trace, x, y);
        if ((gid >= 1.0) && (place != REDDO2D_NONE))
        {
            gids[place] = merge_gid(merge, (embed_u32)gid);
        }
    }
    unsigned int some = 0u;
    for (unsigned int place = 0u; place < count; place += 1u)
    {
        changed[place] = (gids[place] != before[place]) ? 1u : 0u;
        some += changed[place];
    }
    if (some != 0u)
    {
        values_put(merge, trace, gids, changed);
    }
    g_platform_guard->buf_release(gids, owner);
    return REDDO2D_READ;
}

void merge_tile_new(Merge *merge, const ConvertTrace *trace, const MergeEntry *given)
{
    double gid = 0.0;
    double x = 0.0;
    double y = 0.0;
    if (!tile_object(&merge->given, given, &gid, &x, &y) || (gid < 1.0))
    {
        merge_noted(merge, convert_text(merge->convert, trace->layer, MAP_WORD_NAME), "reddo2d.note.layer-objects");
        return;
    }
    // the read of the object holds the gid
    const embed_u32 own = merge_gid(merge, (embed_u32)gid);
    if (tile_fits(merge, trace, own))
    {
        tile_added(merge, trace, own, x, y);
    }
}
