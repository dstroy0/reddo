// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_room.c: a room of GameMaker as a map text of Tiled. A room has only the names of its tilesets, its
// sprites and its objects. The size of a tile is in the file of the tileset, and the size of the image in that of the
// sprite. The caller loads these files (map_convert.h).
//
// What Tiled has no word for goes along as a property (map_carry.h), and thus the way back gives the whole room
// (map_room.c). A room of GameMaker 2.0 has ids and no names. Its ids go along with the names that they belong to
//
// The bits of a tile are those of the public HTML5 runtime of GameMaker. The runtime flips the picture first and then
// turns it clockwise. Tiled flips it over its diagonal first, then across and then down
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_carry.h"
#include "map_convert_internal.h"
#include "memoria_operor/memoria_operor.h"

// the bits of a tile of GameMaker: its index, a flip across, one down, a turn, and no tile
#define ROOM_INDEX 0x0007ffffu
#define ROOM_ACROSS 0x10000000u
#define ROOM_DOWN 0x20000000u
#define ROOM_TURN 0x40000000u
#define ROOM_NONE 0x80000000u
// the bits that the public runtime does not use
#define ROOM_OTHER 0x0ff80000u
// the size of a tile of a room with no layer of tiles and no grid
#define ROOM_GRID 32u
// the keys that one kind of layer has for itself at most
#define ROOM_KEYS 3u
// the layers inside each other at most
#define ROOM_DEPTH 16u

static int room_empty(StatementWord word)
{
    return (word.length == 0u) || json_word_is(word, map_word_at(MAP_WORD_NO_ID));
}

// The path of the file of the thing `word` in the folder of the code `folder` into `path`, and its name into `name`. In
// a project of GameMaker 2.0 the word is an id, and the project file has the path of each. 1, or 0 for an id that is
// not there and for a path past its bound
static int room_path(const Convert *convert, unsigned int folder, StatementWord word, char *path, char *name)
{
    VerbaLinea line = mmgr_line_over(path, REDDO2D_MAP_PATH_BYTES);
    VerbaLinea own = mmgr_line_over(name, REDDO2D_MAP_PATH_BYTES);
    if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = convert->rules->name, .other = map_word_at(MAP_WORD_GAMEMAKER2),
                    .cap = REDDO2D_RULE_BYTES))
    {
        mmgr_line_put(&line, map_word_at(folder));
        (void)mmgr_line_put_n(&line, word.text, word.length);
        mmgr_line_ch(&line, '/');
        (void)mmgr_line_put_n(&line, word.text, word.length);
        mmgr_line_put(&line, map_word_at(MAP_WORD_YY));
        (void)mmgr_line_put_n(&own, word.text, word.length);
        return (mmgr_line_finish(&line) != 0u) && (mmgr_line_finish(&own) != 0u);
    }
    // the key with its quotes, up to the first byte of its value
    char start[REDDO2D_RULE_BYTES + 8u];
    VerbaLinea quoted = mmgr_line_over(start, EMBED_SIZEOF(start));
    mmgr_line_ch(&quoted, '"');
    mmgr_line_put(&quoted, map_word_at(MAP_WORD_RESOURCE_PATH));
    mmgr_line_put(&quoted, "\": \"");
    const embed_word key = mmgr_line_finish(&quoted);
    char *bytes = EMBED_NULL;
    embed_word size = 0u;
    const int loaded =
        (convert->args->file != EMBED_NULL) && convert->args->file(convert->args->context, "", &bytes, &size);
    const char *const id = loaded ? EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = bytes, .cap = size,
                                               .other = word.text, .other_len = word.length, .other_cap = word.length)
                                  : EMBED_NULL;
    // each place lies inside the file
    const embed_word left = (id != EMBED_NULL) ? (size - (embed_word)(id - bytes)) : 0u;
    const char *const found = (id != EMBED_NULL) ? EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = id, .cap = left,
                                                              .other = start, .other_len = key, .other_cap = key)
                                                 : EMBED_NULL;
    unsigned int at = 0u;
    unsigned int last = 0u;
    if (found != EMBED_NULL)
    {
        const char *const value = found + key;
        // the span lies inside the file, and a path past the bound does not finish its line
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = value,
                                                             .cap = left - (embed_word)(value - id), .other = "\"");
        while (at < length)
        {
            const unsigned int part = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = value + at,
                                                               .cap = length - at, .other = "\\/");
            (void)mmgr_line_put_n(&line, value + at, part);
            last = at;
            at += part;
            // the file has each mark of a folder as an escape
            const unsigned int marks = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = value + at,
                                                                .cap = length - at, .other = "\\/");
            mmgr_line_put(&line, (marks != 0u) ? "/" : "");
            at += marks;
        }
        // the last part of the path without its end is the name
        const unsigned int end = ((length - last) > 3u) ? (length - 3u) : length;
        (void)mmgr_line_put_n(&own, value + last, end - last);
    }
    if (bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(bytes, convert->args->owner);
    }
    return (found != EMBED_NULL) && (mmgr_line_finish(&line) != 0u) && (mmgr_line_finish(&own) != 0u);
}

// The conversion that reads the file `file`
static Convert room_of(const Convert *convert, const ConvertFile *file)
{
    Convert of = *convert;
    of.tree = &file->built.tree;
    of.rules = &file->built.rules;
    return of;
}

int convert_room_sprite(const Convert *convert, StatementWord word, ConvertSprite *sprite)
{
    char path[REDDO2D_MAP_PATH_BYTES];
    char name[REDDO2D_MAP_PATH_BYTES];
    ConvertFile file;
    if (room_empty(word) || !room_path(convert, MAP_WORD_SPRITES, word, path, name))
    {
        return 0;
    }
    int read = convert_file_loaded(convert, path, REDDO2D_JSON_GAMEMAKER, &file);
    if (read)
    {
        const Convert of = room_of(convert, &file);
        const unsigned int frames = convert_member(&of, 0u, MAP_WORD_FRAMES);
        const int some = (frames != REDDO2D_NONE) && (of.tree->nodes[frames].kind == JSON_LIST) &&
                         (of.tree->nodes[frames].count != 0u);
        // the image of a frame has the name of the frame, which is its id in GameMaker 2.0
        const StatementWord named = some ? convert_text(&of, frames + 1u, MAP_WORD_NAME) : convert_word("");
        const StatementWord frame =
            (some && (named.length == 0u)) ? convert_text(&of, frames + 1u, MAP_WORD_ID) : named;
        VerbaLinea line = mmgr_line_over(sprite->image, REDDO2D_MAP_PATH_BYTES);
        mmgr_line_put(&line, map_word_at(MAP_WORD_SPRITES));
        mmgr_line_put(&line, name);
        mmgr_line_ch(&line, '/');
        (void)mmgr_line_put_n(&line, frame.text, frame.length);
        mmgr_line_put(&line, map_word_at(MAP_WORD_PNG));
        sprite->width = convert_count(&of, 0u, MAP_WORD_WIDTH);
        sprite->height = convert_count(&of, 0u, MAP_WORD_HEIGHT);
        // GameMaker 2.0 has the origin in the sprite, and a later one in its sequence
        sprite->origin_x =
            convert_number(&of, 0u, MAP_WORD_SEQUENCE_X, 0u, convert_number(&of, 0u, MAP_WORD_XORIG, 0u, 0.0));
        sprite->origin_y =
            convert_number(&of, 0u, MAP_WORD_SEQUENCE_Y, 0u, convert_number(&of, 0u, MAP_WORD_YORIG, 0u, 0.0));
        read =
            (mmgr_line_finish(&line) != 0u) && (frame.length != 0u) && (sprite->width != 0u) && (sprite->height != 0u);
    }
    convert_file_ended(convert, &file);
    return read;
}

void convert_room_image_put(const Convert *convert, const ConvertSprite *sprite, unsigned int depth)
{
    char path[2u * REDDO2D_MAP_PATH_BYTES];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, (convert->args->before != EMBED_NULL) ? convert->args->before : "");
    mmgr_line_put(&line, sprite->image);
    // the count is that of a path in its bound
    const StatementWord source = {path, (unsigned int)mmgr_line_finish(&line)};
    convert_image_put(convert, depth, source, (double)sprite->width, (double)sprite->height);
}

int convert_given(const Convert *convert, StatementWord word)
{
    const char *const text = convert->args->text;
    return (word.text >= text) && (word.text < (text + convert->args->length));
}

// The first byte of the text of the room that the members of the object at `at` have, EMBED_NULL for none. The keys of
// a statement come before its body, and thus the byte lies on its line
static const char *room_first(const Convert *convert, unsigned int at)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const char *first = EMBED_NULL;
    // a node with no key in the text has only its value there
    for (unsigned int child = at + 1u; child < nodes[at].next; child = nodes[child].next)
    {
        const int flat = (nodes[child].kind == JSON_OBJECT) || (nodes[child].kind == JSON_LIST);
        const char *const inside = flat ? room_first(convert, child) : nodes[child].text.text;
        const int given = (inside != EMBED_NULL) && convert_given(convert, (StatementWord){inside, 0u});
        first = (given && ((first == EMBED_NULL) || (inside < first))) ? inside : first;
    }
    return first;
}

// An object with other members than its record can have no word on its line, and that line is then above its first word
unsigned int convert_line(const Convert *convert, unsigned int at)
{
    const char *const text = convert->args->text;
    const Reddo2dRuleRecord *const record = convert->tree->nodes[at].record;
    const char *first = convert->carried ? room_first(convert, at) : EMBED_NULL;
    if (first == EMBED_NULL)
    {
        return REDDO2D_NONE;
    }
    unsigned int nearest = REDDO2D_NONE;
    while (first != EMBED_NULL)
    {
        // the byte lies inside the text
        const char *const before =
            EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = text, .cap = (embed_word)(first - text), .byte = '\n');
        const unsigned int place = (before != EMBED_NULL) ? (unsigned int)((before - text) + 1) : 0u;
        nearest = (nearest == REDDO2D_NONE) ? place : nearest;
        const StatementLine line = statement_line(text, convert->args->length, place);
        const int own = (record == EMBED_NULL) || (convert->tree->nodes[at].fits != 0u) ||
                        (statement_begins(line, record->name) && map_carry_plain(line));
        if (own)
        {
            return place;
        }
        first = before;
    }
    return nearest;
}

unsigned int convert_carry_put(const Convert *convert, unsigned int at, unsigned int blanks, unsigned int skip,
                               unsigned int things)
{
    const unsigned int line = convert_line(convert, at);
    return (line == REDDO2D_NONE) ? 0u
                                  : map_carry_put(&(MapCarryCfg){.out = (blanks != 0u) ? convert->out : EMBED_NULL,
                                                                 .text = convert->args->text,
                                                                 .length = convert->args->length,
                                                                 .at = line,
                                                                 .blanks = blanks,
                                                                 .skip = skip,
                                                                 .things = things});
}

int convert_plain(const Convert *convert, unsigned int at)
{
    const unsigned int place = convert_line(convert, at);
    return (place != REDDO2D_NONE) &&
           map_carry_plain(statement_line(convert->args->text, convert->args->length, place));
}

StatementWord convert_first_word(const Convert *convert, unsigned int at)
{
    const unsigned int place = convert_line(convert, at);
    if (place == REDDO2D_NONE)
    {
        const Reddo2dRuleRecord *const record = convert->tree->nodes[at].record;
        return convert_word((record != EMBED_NULL) ? record->name : "");
    }
    const StatementLine line = statement_line(convert->args->text, convert->args->length, place);
    // the span lies inside the line
    return (StatementWord){line.text, (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text,
                                                               .cap = line.length, .other = " \t")};
}

int convert_same(const Convert *convert, unsigned int at, unsigned int key, double back, int real)
{
    char digits[64];
    const StatementWord word = convert_text(convert, at, key);
    VerbaLinea line = mmgr_line_over(digits, EMBED_SIZEOF(digits));
    if (real)
    {
        map_carry_real_put(&line, back);
    }
    else
    {
        mmgr_line_general(&line, back, 17u, 0u, EMBED_FALSE);
    }
    const embed_word length = mmgr_line_finish(&line);
    return (word.length == 0u) || ((length == word.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = digits,
                                                                          .other = word.text, .bytes = length) == 0));
}

void convert_kept_put(const Convert *convert, unsigned int at, unsigned int blanks, unsigned int key, double back,
                      int real)
{
    if (convert->carried && !convert_plain(convert, at) && !convert_same(convert, at, key, back, real))
    {
        map_carry_word_put(convert->out, blanks, key, convert_text(convert, at, key));
    }
}

double convert_six(double number)
{
    return convert_digits(number, 6u);
}

double convert_digits(double number, unsigned int digits_count)
{
    char digits[48];
    double six = number;
    VerbaLinea line = mmgr_line_over(digits, EMBED_SIZEOF(digits));
    mmgr_line_general(&line, number, digits_count, 0u, EMBED_FALSE);
    // the digits are below their 48 bytes
    (void)statement_number((StatementWord){digits, (unsigned int)mmgr_line_finish(&line)}, &six);
    return six;
}

// the tileset of the name `word`, EMBED_NULL for none
static const ConvertTileset *room_tileset(const Convert *convert, StatementWord word)
{
    const ConvertTileset *found = EMBED_NULL;
    for (unsigned int at = 0u; at < convert->tilesets_count; at += 1u)
    {
        const StatementWord name = convert->tilesets[at].name;
        const int is = (name.length == word.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = name.text,
                                                                   .other = word.text, .bytes = word.length) == 0);
        found = is ? &convert->tilesets[at] : found;
    }
    return found;
}

// The tileset `word` onto the map as the next of its tilesets. With no `write` it goes into the table alone, with the
// size of its tiles. The answer is REDDO2D_READ, or REDDO2D_TOO_LARGE for more than a map holds
static unsigned int room_tileset_put(Convert *convert, StatementWord word, int write)
{
    char path[REDDO2D_MAP_PATH_BYTES];
    char name[REDDO2D_MAP_PATH_BYTES];
    ConvertFile file;
    if (room_empty(word) || !room_path(convert, MAP_WORD_TILESETS_FOLDER, word, path, name) ||
        !convert_file_loaded(convert, path, REDDO2D_JSON_GAMEMAKER, &file))
    {
        convert_noted(convert, word, "reddo2d.note.tileset-missing");
        return REDDO2D_READ;
    }
    const Convert of = room_of(convert, &file);
    const unsigned int across = convert_count(&of, 0u, MAP_WORD_TILEWIDTH);
    const unsigned int down = convert_count(&of, 0u, MAP_WORD_TILEHEIGHT);
    const unsigned int gap = convert_count(&of, 0u, MAP_WORD_TILEHSEP);
    const unsigned int margin = convert_count(&of, 0u, MAP_WORD_TILEXOFF);
    const int square =
        (gap == convert_count(&of, 0u, MAP_WORD_TILEVSEP)) && (margin == convert_count(&of, 0u, MAP_WORD_TILEYOFF));
    ConvertSprite sprite;
    const int drawn = convert_room_sprite(&of, convert_text(&of, 0u, MAP_WORD_IMAGE), &sprite) && (across != 0u) &&
                      (down != 0u) && (sprite.width >= (margin + across)) && (sprite.height >= (margin + down));
    convert_file_ended(convert, &file);
    if (!drawn)
    {
        convert_noted(convert, word, "reddo2d.note.tileset-no-image");
        return REDDO2D_READ;
    }
    const unsigned int columns = ((sprite.width - margin) + gap) / (across + gap);
    const unsigned int rows = ((sprite.height - margin) + gap) / (down + gap);
    const ConvertTileset *const last =
        (convert->tilesets_count != 0u) ? &convert->tilesets[convert->tilesets_count - 1u] : EMBED_NULL;
    // `uid` has the count of the tiles here
    const double first = (last != EMBED_NULL) ? ((double)last->first + last->uid) : 1.0;
    const double tiles = (double)columns * rows;
    if ((convert->tilesets_count == MAP_CARRY_TILESETS) || ((first + tiles) > (double)REDDO2D_MAP_GID))
    {
        return REDDO2D_TOO_LARGE;
    }
    // the comparison above holds the gid
    convert->tilesets[convert->tilesets_count] = (ConvertTileset){tiles, word, (unsigned int)first, across, down};
    convert->tilesets_count += 1u;
    if (!write)
    {
        return REDDO2D_READ;
    }
    if (!square)
    {
        convert_noted(convert, word, "reddo2d.note.tileset-gap");
    }
    const ConvertGiven given[] = {convert_counted(MAP_WORD_FIRSTGID, first),
                                  convert_texted(MAP_WORD_NAME, CONVERT_TEXT, convert_word(name)),
                                  convert_counted(MAP_WORD_TILEWIDTH, (double)across),
                                  convert_counted(MAP_WORD_TILEHEIGHT, (double)down),
                                  convert_counted(MAP_WORD_SPACING, (double)gap),
                                  convert_counted(MAP_WORD_MARGIN, (double)margin),
                                  convert_counted(MAP_WORD_TILECOUNT, tiles),
                                  convert_counted(MAP_WORD_COLUMNS, (double)columns)};
    convert_statement_put(convert, 1u, MAP_WORD_TILESET, REDDO2D_NONE, given,
                          EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
    convert_body_put(convert);
    convert_room_image_put(convert, &sprite, 2u);
    convert_end_put(convert, 1u);
    return REDDO2D_READ;
}

int convert_room_is(const Convert *convert, unsigned int at, unsigned int name)
{
    const Reddo2dRuleRecord *const record = convert->tree->nodes[at].record;
    return (record != EMBED_NULL) && statement_word_is(map_carry_kind(convert_word(record->name)), map_word_at(name));
}

// Each tileset of the layers of the room, one time each. The answer is that of room_tileset_put
static unsigned int room_tilesets(Convert *convert, int write)
{
    unsigned int answer = REDDO2D_READ;
    convert->tilesets_count = 0u;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < convert->tree->count); at += 1u)
    {
        const int tiles = convert_room_is(convert, at, MAP_WORD_LAYER) &&
                          (convert_member(convert, at, MAP_WORD_TILESET) != REDDO2D_NONE);
        const StatementWord word = tiles ? convert_text(convert, at, MAP_WORD_TILESET) : convert_word("");
        answer =
            (tiles && (room_tileset(convert, word) == EMBED_NULL)) ? room_tileset_put(convert, word, write) : answer;
    }
    return answer;
}

// The gid of the tile `tile` of GameMaker in the tileset `tileset`, 0 for no tile. The tile 0 is the empty one
static embed_u32 room_gid(embed_u32 tile, const ConvertTileset *tileset)
{
    const embed_u32 index = tile & ROOM_INDEX;
    const int turn = (tile & ROOM_TURN) != 0u;
    const int across = (tile & ROOM_ACROSS) != 0u;
    const int down = (tile & ROOM_DOWN) != 0u;
    // a turn clockwise is a flip over the diagonal and then one across, and the diagonal changes the two flips
    const int own_across = turn ? !down : across;
    const int own_down = turn ? across : down;
    const embed_u32 gid = (tileset->first + index) | (turn ? REDDO2D_MAP_FLIP_DIAGONAL : 0u) |
                          (own_across ? REDDO2D_MAP_FLIP_ACROSS : 0u) | (own_down ? REDDO2D_MAP_FLIP_DOWN : 0u);
    return (((tile & ROOM_NONE) != 0u) || (index == 0u)) ? 0u : gid;
}

// The head of the layer at `at` as the statement `statement` with its body. Then come the `count` keys at `own` of its
// kind alone
static void room_head_put(Convert *convert, unsigned int at, unsigned int statement, const ConvertGiven *own,
                          unsigned int count)
{
    const double x = convert_number(convert, at, MAP_WORD_X, 0u, 0.0);
    const double y = convert_number(convert, at, MAP_WORD_Y, 0u, 0.0);
    ConvertGiven given[5u + ROOM_KEYS] = {
        convert_counted(MAP_WORD_ID, (double)convert->layer),
        convert_texted(MAP_WORD_NAME, CONVERT_TEXT, convert_text(convert, at, MAP_WORD_NAME))};
    unsigned int filled = 2u;
    convert->layer += 1u;
    if (json_word_is(convert_text(convert, at, MAP_WORD_VISIBLE), statement_truth_word(0)))
    {
        given[filled++] = convert_counted(MAP_WORD_VISIBLE, 0.0);
    }
    if ((x != 0.0) || (y != 0.0))
    {
        given[filled++] = convert_counted(MAP_WORD_OFFSETX, x);
        given[filled++] = convert_counted(MAP_WORD_OFFSETY, y);
    }
    for (unsigned int each = 0u; each < count; each += 1u)
    {
        given[filled++] = own[each];
    }
    convert_statement_put(convert, 1u, statement, REDDO2D_NONE, given, filled);
    convert_body_put(convert);
}

// The number of the next tile of the numbers `text`, 0 for none
static embed_u32 room_tile_next(StatementWord text, unsigned int *place)
{
    const StatementWord word = json_number_next(text, place);
    double number = 0.0;
    const int read = (word.length != 0u) && (statement_number(word, &number) == REDDO2D_READ) &&
                     (number >= -2147483648.0) && (number <= 4294967295.0);
    // the comparisons come first, and a number below 0 has the bits of its tile
    return read ? (embed_u32)(long long)number : 0u;
}

// The tiles of the layer whose number Tiled has no place for, each with its place in the layer. `none` is the number of
// no tile, which the property of the empty places has (map_carry.h)
static void room_turned_put(const Convert *convert, StatementWord text, unsigned int count, StatementWord none)
{
    unsigned int place = 0u;
    int begun = 0;
    for (unsigned int each = 0u; each < count; each += 1u)
    {
        unsigned int before = place;
        const StatementWord word = json_number_next(text, &before);
        const embed_u32 tile = room_tile_next(text, &place);
        const int empty = ((tile & ROOM_NONE) != 0u) || ((tile & ROOM_INDEX) == 0u);
        const int absent =
            (word.length == none.length) && (word.length != 0u) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = word.text, .other = none.text, .bytes = none.length) == 0);
        if (empty ? ((tile == 0u) || absent) : ((tile & ROOM_OTHER) == 0u))
        {
            continue;
        }
        if (!begun)
        {
            map_carry_begun(convert->out, 6u, MAP_WORD_TURNED, 0u);
        }
        else
        {
            mmgr_line_ch(convert->out, ' ');
        }
        begun = 1;
        mmgr_line_decimal(convert->out, each, 1u);
        mmgr_line_ch(convert->out, ' ');
        (void)mmgr_line_put_n(convert->out, word.text, word.length);
    }
    if (begun)
    {
        map_carry_ended(convert->out);
    }
}

// The properties of the layer at `at`, whose record is the way back to its kind. `skip` is the table of the keys that
// Tiled has
static void room_layer_begun(const Convert *convert, unsigned int at, unsigned int skip, unsigned int things)
{
    convert_properties_begun(convert, 2u);
    map_carry_word_put(convert->out, 6u, MAP_WORD_LAYER, convert_first_word(convert, at));
    map_carry_word_put(convert->out, 6u, MAP_WORD_DEPTH, convert_text(convert, at, MAP_WORD_DEPTH));
    if (skip != MAP_WORDS_LAYER_WHOLE)
    {
        convert_kept_put(convert, at, 6u, MAP_WORD_X, convert_six(convert_number(convert, at, MAP_WORD_X, 0u, 0.0)), 0);
        convert_kept_put(convert, at, 6u, MAP_WORD_Y, convert_six(convert_number(convert, at, MAP_WORD_Y, 0u, 0.0)), 0);
    }
    (void)convert_carry_put(convert, at, 6u, skip, things);
}

// The layer at `at`, which Tiled does not have, as an object group with no object. Its members go along as properties
static void room_whole_put(Convert *convert, unsigned int at)
{
    room_head_put(convert, at, MAP_WORD_OBJECTGROUP, EMBED_NULL, 0u);
    room_layer_begun(convert, at, MAP_WORDS_LAYER_WHOLE, MAP_WORDS_TABLES);
    convert_end_put(convert, 2u);
    convert_end_put(convert, 1u);
}

// GameMaker has two numbers for an empty place, 0 and that of no tile. The property has the second one, and then the
// counts of the places in turn. The first count goes up to a place of no tile, and the next one up to a 0. A tile goes
// with the places before it. A layer with no tile at all keeps the name of its tileset
static void room_empties_put(const Convert *convert, unsigned int at, StatementWord text, unsigned int count)
{
    StatementWord none = {"", 0u};
    unsigned int place = 0u;
    int some = 0;
    for (unsigned int each = 0u; each < count; each += 1u)
    {
        unsigned int before = place;
        const StatementWord word = json_number_next(text, &before);
        const embed_u32 tile = room_tile_next(text, &place);
        none = (((tile & ROOM_NONE) != 0u) && (none.length == 0u)) ? word : none;
        some = some || (((tile & ROOM_NONE) == 0u) && ((tile & ROOM_INDEX) != 0u));
    }
    if (!some)
    {
        map_carry_word_put(convert->out, 6u, MAP_WORD_TILESET, convert_text(convert, at, MAP_WORD_TILESET));
    }
    room_turned_put(convert, text, count, none);
    if (none.length == 0u)
    {
        return;
    }
    map_carry_begun(convert->out, 6u, MAP_WORD_EMPTY, 0u);
    (void)mmgr_line_put_n(convert->out, none.text, none.length);
    unsigned int run = 0u;
    int absent = 0;
    place = 0u;
    for (unsigned int each = 0u; each < count; each += 1u)
    {
        const embed_u32 tile = room_tile_next(text, &place);
        const int is = (tile & ROOM_NONE) != 0u;
        const int turns = (is && !absent) || ((tile == 0u) && absent);
        if (turns)
        {
            mmgr_line_ch(convert->out, ' ');
            mmgr_line_decimal(convert->out, run, 1u);
            run = 0u;
            absent = is;
        }
        run += 1u;
    }
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_decimal(convert->out, run, 1u);
    map_carry_ended(convert->out);
}

// the layer of tiles at `at` onto the map
static void room_tiles_put(Convert *convert, unsigned int at, unsigned int down)
{
    const ConvertTileset *const tileset = room_tileset(convert, convert_text(convert, at, MAP_WORD_TILESET));
    const unsigned int columns = convert_count(convert, at, MAP_WORD_WIDTH);
    const unsigned int rows = convert_count(convert, at, MAP_WORD_HEIGHT);
    const unsigned int packed = convert_member(convert, at, MAP_WORD_DATA_PACKED);
    const unsigned int data = (packed != REDDO2D_NONE) ? packed : convert_member(convert, at, MAP_WORD_DATA);
    if ((tileset == EMBED_NULL) || (tileset->size != convert->grid) || (tileset->down != down) || (columns == 0u) ||
        (data == REDDO2D_NONE))
    {
        convert_noted(convert, convert_text(convert, at, MAP_WORD_NAME), "reddo2d.note.layer-tile-size");
        room_whole_put(convert, at);
        return;
    }
    const StatementWord text = convert->tree->nodes[data].text;
    unsigned int place = 0u;
    // each layer of a map has the size of the map
    const ConvertGiven size[] = {convert_counted(MAP_WORD_WIDTH, (double)convert->columns),
                                 convert_counted(MAP_WORD_HEIGHT, (double)convert->rows)};
    room_head_put(convert, at, MAP_WORD_LAYER, size, 2u);
    if (convert->carried)
    {
        room_layer_begun(convert, at, MAP_WORDS_LAYER_TILES, MAP_WORDS_THINGS);
        if ((columns != convert->columns) || (rows != convert->rows))
        {
            map_carry_number_put(convert->out, 6u, MAP_WORD_WIDTH, (double)columns);
            map_carry_number_put(convert->out, 6u, MAP_WORD_HEIGHT, (double)rows);
        }
        room_empties_put(convert, at, text, columns * rows);
        convert_end_put(convert, 2u);
    }
    convert_data_begun(convert);
    // the text gives a tile a step, and a layer with fewer tiles than its size has no tile there
    for (unsigned int row = 0u; row < convert->rows; row += 1u)
    {
        mmgr_line_put(convert->out, "     ");
        for (unsigned int column = 0u; column < convert->columns; column += 1u)
        {
            const int own = (row < rows) && (column < columns);
            const embed_u32 tile = own ? room_tile_next(text, &place) : 0u;
            mmgr_line_ch(convert->out, ' ');
            mmgr_line_decimal(convert->out, room_gid(tile, tileset), 1u);
        }
        mmgr_line_ch(convert->out, '\n');
    }
    convert_end_put(convert, 2u);
    convert_end_put(convert, 1u);
}

StatementWord convert_room_color(char *text, double color, int alpha)
{
    // the reads give a color between 0 and 4294967295
    const embed_u32 bits = ((color >= 0.0) && (color <= 4294967295.0)) ? (embed_u32)color : 0xffffffffu;
    VerbaLinea line = mmgr_line_over(text, CONVERT_COLOR_BYTES);
    mmgr_line_ch(&line, '#');
    if (alpha)
    {
        mmgr_line_hex(&line, bits >> 24u, 2u);
    }
    mmgr_line_hex(&line, bits & 0xffu, 2u);
    mmgr_line_hex(&line, (bits >> 8u) & 0xffu, 2u);
    mmgr_line_hex(&line, (bits >> 16u) & 0xffu, 2u);
    // the color has nine bytes at most
    return (StatementWord){text, (unsigned int)mmgr_line_finish(&line)};
}

void convert_room_color_put(const Convert *convert, double color)
{
    char text[CONVERT_COLOR_BYTES];
    if (color != 4294967295.0)
    {
        convert_property_put(convert, 4u, MAP_WORD_COLOUR, CONVERT_TYPE_COLOR,
                             convert_texted(MAP_WORD_VALUE, CONVERT_TEXT, convert_room_color(text, color, 1)));
    }
}

void convert_room_scale_put(const Convert *convert, unsigned int name, double number)
{
    if (number != 1.0)
    {
        convert_property_put(convert, 4u, name, CONVERT_TYPE_FLOAT, convert_counted(MAP_WORD_VALUE, number));
    }
}

// The instances of the layer at `at` as an object group. An object has the name of its object as its type
static void room_objects_put(Convert *convert, unsigned int at)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = convert_member(convert, at, MAP_WORD_INSTANCES);
    room_head_put(convert, at, MAP_WORD_OBJECTGROUP, EMBED_NULL, 0u);
    if (convert->carried)
    {
        room_layer_begun(convert, at, MAP_WORDS_LAYER_THINGS, MAP_WORDS_THINGS);
        convert_end_put(convert, 2u);
    }
    for (unsigned int each = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
         (list != REDDO2D_NONE) && (each < nodes[list].next); each = nodes[each].next)
    {
        char path[REDDO2D_MAP_PATH_BYTES];
        char name[REDDO2D_MAP_PATH_BYTES];
        const StatementWord word = convert_text(convert, each, MAP_WORD_OBJECT);
        const int known = !room_empty(word) && room_path(convert, MAP_WORD_OBJECTS_FOLDER, word, path, name);
        const double turn = convert_number(convert, each, MAP_WORD_ROTATION, 0u, 0.0);
        const double across = convert_number(convert, each, MAP_WORD_SCALEX, 0u, 1.0);
        const double down = convert_number(convert, each, MAP_WORD_SCALEY, 0u, 1.0);
        const double color = convert_number(convert, each, MAP_WORD_COLOUR, 0u, 4294967295.0);
        const ConvertOrder *const order = convert_order(convert, convert_text(convert, each, MAP_WORD_NAME));
        // an instance with no object, or with a second layout, has its record as a property
        const StatementWord record = convert_first_word(convert, each);
        const int bare =
            convert->carried && ((word.length == 0u) || !statement_word_is(record, map_word_at(MAP_WORD_OBJECT)));
        // the names of the numbers that the map has with six digits at least
        const struct
        {
            unsigned int key;
            double number;
        } numbers[] = {{MAP_WORD_X, convert_number(convert, each, MAP_WORD_X, 0u, 0.0)},
                       {MAP_WORD_Y, convert_number(convert, each, MAP_WORD_Y, 0u, 0.0)},
                       {MAP_WORD_ROTATION, turn},
                       {MAP_WORD_SCALEX, across},
                       {MAP_WORD_SCALEY, down}};
        const unsigned int numbers_count = EMBED_SIZEOF(numbers) / EMBED_SIZEOF(numbers[0]);
        int same = convert_same(convert, each, MAP_WORD_COLOUR, color, 0);
        for (unsigned int which = 0u; which < numbers_count; which += 1u)
        {
            same = same && convert_same(convert, each, numbers[which].key, convert_six(numbers[which].number), 1);
        }
        const int named =
            !known || ((convert_word(name).length == word.length) &&
                       (EMBED_CALL(memor.cmp, MemoriaCfg, .src = name, .other = word.text, .bytes = word.length) == 0));
        const int plain = (across == 1.0) && (down == 1.0) && (color == 4294967295.0) && (order == EMBED_NULL) &&
                          !bare && same && named &&
                          (convert_carry_put(convert, each, 0u, MAP_WORDS_INSTANCE, MAP_WORDS_TABLES) == 0u);
        // GameMaker turns against the clock, and Tiled turns with it
        const ConvertGiven given[] = {
            convert_counted(MAP_WORD_ID, (double)convert->object),
            convert_texted(MAP_WORD_NAME, CONVERT_TEXT, convert_text(convert, each, MAP_WORD_NAME)),
            convert_texted(MAP_WORD_TYPE, CONVERT_TEXT, known ? convert_word(name) : word),
            convert_counted(MAP_WORD_X, convert_number(convert, each, MAP_WORD_X, 0u, 0.0)),
            convert_counted(MAP_WORD_Y, convert_number(convert, each, MAP_WORD_Y, 0u, 0.0)),
            (turn != 0.0) ? convert_counted(MAP_WORD_ROTATION, -turn) : convert_away(MAP_WORD_ROTATION)};
        convert->object += 1u;
        convert_statement_put(convert, 2u, MAP_WORD_OBJECT, REDDO2D_NONE, given,
                              EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
        if (plain)
        {
            mmgr_line_ch(convert->out, '\n');
        }
        else
        {
            convert_body_put(convert);
            convert_properties_begun(convert, 3u);
            convert_room_scale_put(convert, MAP_WORD_SCALEX, across);
            convert_room_scale_put(convert, MAP_WORD_SCALEY, down);
            convert_room_color_put(convert, color);
            if (bare)
            {
                map_carry_word_put(convert->out, 8u, MAP_WORD_ASSET, record);
            }
            if (!named)
            {
                map_carry_word_put(convert->out, 8u, MAP_WORD_OBJECT, word);
                map_carry_word_put(convert->out, 8u, MAP_WORD_OBJECT_TYPE, convert_word(name));
            }
            for (unsigned int which = 0u; which < numbers_count; which += 1u)
            {
                convert_kept_put(convert, each, 8u, numbers[which].key, convert_six(numbers[which].number), 1);
            }
            convert_kept_put(convert, each, 8u, MAP_WORD_COLOUR, color, 0);
            if (order != EMBED_NULL)
            {
                const StatementWord way = convert_text(convert, order->at, MAP_WORD_PATH);
                map_carry_number_put(convert->out, 8u, MAP_WORD_ORDER, (double)order->place);
                if (convert_given(convert, way))
                {
                    map_carry_word_put(convert->out, 8u, MAP_WORD_ORDER_PATH, way);
                }
            }
            (void)convert_carry_put(convert, each, 8u, MAP_WORDS_INSTANCE, MAP_WORDS_TABLES);
            convert_end_put(convert, 3u);
            convert_end_put(convert, 2u);
        }
    }
    convert_assets_put(convert, at);
    convert_end_put(convert, 1u);
}

void convert_image_id_put(const Convert *convert, StatementWord word, const ConvertSprite *sprite, unsigned int blanks)
{
    // the path of an image is `sprites/<name>/<frame>.png`
    const unsigned int folder = convert_word(map_word_at(MAP_WORD_SPRITES)).length;
    const char *const name = sprite->image + folder;
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = name,
                                                         .cap = REDDO2D_MAP_PATH_BYTES - folder - 1u, .other = "/");
    const int same = (length == word.length) &&
                     (EMBED_CALL(memor.cmp, MemoriaCfg, .src = name, .other = word.text, .bytes = length) == 0);
    if (!same)
    {
        map_carry_word_put(convert->out, blanks, MAP_WORD_IMAGE, word);
        map_carry_word_put(convert->out, blanks, MAP_WORD_IMAGE_NAME, (StatementWord){name, length});
    }
}

// The lowest background layer with no sprite that shows, whose color is that of the map, REDDO2D_NONE for none
static unsigned int room_ground(const Convert *convert)
{
    unsigned int lowest = REDDO2D_NONE;
    for (unsigned int at = 0u; at < convert->tree->count; at += 1u)
    {
        const int ground = convert_room_is(convert, at, MAP_WORD_IMAGELAYER) &&
                           room_empty(convert_text(convert, at, MAP_WORD_IMAGE)) &&
                           !json_word_is(convert_text(convert, at, MAP_WORD_VISIBLE), statement_truth_word(0));
        lowest = ground ? at : lowest;
    }
    return lowest;
}

// The background layer at `at` as an image layer. One with a color alone has no image, and the lowest one of them gives
// its color to the map
static void room_image_layer_put(Convert *convert, unsigned int at)
{
    const StatementWord word = convert_text(convert, at, MAP_WORD_IMAGE);
    const int bare = room_empty(word);
    ConvertSprite sprite;
    const int drawn = !bare && convert_room_sprite(convert, word, &sprite);
    if (!bare && !drawn)
    {
        convert_noted(convert, word, "reddo2d.note.sprite-missing");
    }
    const int ground = bare && (room_ground(convert) == at);
    const double color = convert_number(convert, at, MAP_WORD_COLOUR, 0u, 4294967295.0);
    char text[CONVERT_COLOR_BYTES];
    ConvertGiven own[ROOM_KEYS];
    unsigned int count = 0u;
    static const unsigned int s_repeats[][2] = {{MAP_WORD_HTILED, MAP_WORD_REPEATX},
                                                {MAP_WORD_VTILED, MAP_WORD_REPEATY}};
    for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_repeats) / EMBED_SIZEOF(s_repeats[0])); each += 1u)
    {
        if (json_word_is(convert_text(convert, at, s_repeats[each][0]), statement_truth_word(1)))
        {
            own[count++] = convert_counted(s_repeats[each][1], 1.0);
        }
    }
    if (drawn && (color != 4294967295.0))
    {
        own[count++] = convert_texted(MAP_WORD_TINTCOLOR, CONVERT_TEXT, convert_room_color(text, color, 1));
    }
    room_head_put(convert, at, MAP_WORD_IMAGELAYER, own, count);
    if (convert->carried)
    {
        room_layer_begun(convert, at,
                         drawn ? MAP_WORDS_LAYER_IMAGE : (ground ? MAP_WORDS_LAYER_GROUND : MAP_WORDS_LAYER_BARE),
                         MAP_WORDS_THINGS);
        if (ground)
        {
            map_carry_number_put(convert->out, 6u, MAP_WORD_GROUND, 1.0);
        }
        if (drawn)
        {
            convert_image_id_put(convert, word, &sprite, 6u);
        }
        convert_end_put(convert, 2u);
    }
    if (drawn)
    {
        convert_room_image_put(convert, &sprite, 2u);
    }
    convert_end_put(convert, 1u);
}

// The layers of the list at `list` onto the map, the last one first, as it is the bottom one. The answer is
// REDDO2D_READ, or REDDO2D_RANGE for layers deeper than ROOM_DEPTH
static unsigned int room_layers_put(Convert *convert, unsigned int list, unsigned int down, unsigned int depth)
{
    const JsonNode *const nodes = convert->tree->nodes;
    if ((list == REDDO2D_NONE) || (nodes[list].kind != JSON_LIST))
    {
        return REDDO2D_READ;
    }
    unsigned int answer = (depth < ROOM_DEPTH) ? REDDO2D_READ : REDDO2D_RANGE;
    for (unsigned int left = nodes[list].count; (answer == REDDO2D_READ) && (left > 0u); left -= 1u)
    {
        unsigned int at = list + 1u;
        for (unsigned int each = 1u; each < left; each += 1u)
        {
            at = nodes[at].next;
        }
        // a layer with other members than its record has its things in its own words
        const int plain = convert_plain(convert, at);
        const int folder = !plain && convert_room_is(convert, at, MAP_WORD_LAYERFOLDER);
        if (plain)
        {
            convert_noted(convert, convert_text(convert, at, MAP_WORD_NAME), "reddo2d.note.layer-members");
            room_whole_put(convert, at);
            continue;
        }
        if (folder)
        {
            room_head_put(convert, at, MAP_WORD_GROUP, EMBED_NULL, 0u);
            room_layer_begun(convert, at, MAP_WORDS_LAYER_WHOLE, MAP_WORDS_THINGS);
            convert_end_put(convert, 2u);
        }
        else if (convert_room_is(convert, at, MAP_WORD_OBJECTGROUP) ||
                 convert_room_is(convert, at, MAP_WORD_ASSETLAYER))
        {
            room_objects_put(convert, at);
        }
        else if (convert_room_is(convert, at, MAP_WORD_LAYER))
        {
            room_tiles_put(convert, at, down);
        }
        else if (convert_room_is(convert, at, MAP_WORD_IMAGELAYER))
        {
            room_image_layer_put(convert, at);
        }
        else
        {
            room_whole_put(convert, at);
        }
        answer = room_layers_put(convert, convert_member(convert, at, MAP_WORD_LAYERS), down, depth + 1u);
        if (folder)
        {
            convert_end_put(convert, 1u);
        }
    }
    return answer;
}

// The color of the lowest background layer with no sprite, as the color of the map. It goes into `text`
static ConvertGiven room_ground_color(const Convert *convert, char *text)
{
    const unsigned int lowest = room_ground(convert);
    if (lowest == REDDO2D_NONE)
    {
        return convert_away(MAP_WORD_BACKGROUNDCOLOR);
    }
    const double color = convert_number(convert, lowest, MAP_WORD_COLOUR, 0u, 4294967295.0);
    return convert_texted(MAP_WORD_BACKGROUNDCOLOR, CONVERT_TEXT,
                          convert_room_color(text, color, convert->carried && (color < 4278190080.0)));
}

// The members of the room that Tiled has no word for as the properties of the map. `width` and `height` are the size of
// the room, which the way back takes where the map still has its count of tiles
static void room_properties_put(const Convert *convert, unsigned int width, unsigned int height)
{
    convert_properties_begun(convert, 1u);
    // the first statement has the ruleset and the lines of the file
    StatementLine line = statement_line(convert->args->text, convert->args->length, 0u);
    while (!statement_begins(line, JSON_FORMAT) && (line.next < convert->args->length))
    {
        line = statement_line(convert->args->text, convert->args->length, line.next);
    }
    const unsigned int head = EMBED_SIZEOF(JSON_FORMAT " ") - 1u;
    map_carry_word_put(convert->out, 4u, MAP_WORD_FORMAT,
                       (StatementWord){line.text + head, (line.length > head) ? (line.length - head) : 0u});
    line = statement_line(convert->args->text, convert->args->length, line.next);
    for (unsigned int number = 1u; statement_begins(line, JSON_BLANK); number += 1u)
    {
        map_carry_begun(convert->out, 4u, MAP_WORD_BLANK, number);
        map_carry_escaped_put(convert->out, (StatementWord){line.text, line.length});
        map_carry_ended(convert->out);
        line = statement_line(convert->args->text, convert->args->length, line.next);
    }
    map_carry_word_put(convert->out, 4u, MAP_WORD_NAME, convert_text(convert, 0u, MAP_WORD_NAME));
    map_carry_begun(convert->out, 4u, MAP_WORD_SIZE, 0u);
    mmgr_line_decimal(convert->out, width, 1u);
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_decimal(convert->out, height, 1u);
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_decimal(convert->out, convert->columns, 1u);
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_decimal(convert->out, convert->rows, 1u);
    map_carry_ended(convert->out);
    if (convert->unordered)
    {
        map_carry_number_put(convert->out, 4u, MAP_WORD_ORDER, 0.0);
    }
    // a place of the order whose instance is on no layer
    for (unsigned int at = 0u; at < convert->orders_count; at += 1u)
    {
        const ConvertOrder *const order = &convert->orders[at];
        if (order->found != 0u)
        {
            continue;
        }
        // the line of the statement goes whole
        const StatementLine own =
            statement_line(convert->args->text, convert->args->length, convert_line(convert, order->at));
        map_carry_begun(convert->out, 4u, MAP_WORD_ORDER_PLACE, order->place);
        map_carry_escaped_put(convert->out, (StatementWord){own.text, own.length});
        map_carry_ended(convert->out);
    }
    (void)convert_carry_put(convert, 0u, 4u, MAP_WORDS_ROOM, MAP_WORDS_THINGS);
    convert_end_put(convert, 1u);
}

unsigned int convert_room_put(Convert *convert)
{
    convert->carried = 1;
    // the first look gives the size of a tile, which goes into the head of the map
    Reddo2dShadow *const notes = convert->notes;
    convert->notes = EMBED_NULL;
    unsigned int answer = room_tilesets(convert, 0);
    convert->notes = notes;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const int tiled = convert->tilesets_count != 0u;
    const unsigned int across = tiled ? convert->tilesets[0].size : ROOM_GRID;
    const unsigned int down = tiled ? convert->tilesets[0].down : ROOM_GRID;
    const unsigned int width = convert_count(convert, 0u, MAP_WORD_WIDTH);
    const unsigned int height = convert_count(convert, 0u, MAP_WORD_HEIGHT);
    convert->grid = across;
    convert->columns = (width + across - 1u) / across;
    convert->rows = (height + down - 1u) / down;
    // a layer can go past the room, and the map then holds it whole
    for (unsigned int at = 0u; at < convert->tree->count; at += 1u)
    {
        const int own = convert_room_is(convert, at, MAP_WORD_LAYER) &&
                        (convert_member(convert, at, MAP_WORD_TILESET) != REDDO2D_NONE);
        const unsigned int layer_columns = own ? convert_count(convert, at, MAP_WORD_WIDTH) : 0u;
        const unsigned int layer_rows = own ? convert_count(convert, at, MAP_WORD_HEIGHT) : 0u;
        convert->columns = (layer_columns > convert->columns) ? layer_columns : convert->columns;
        convert->rows = (layer_rows > convert->rows) ? layer_rows : convert->rows;
    }
    if (((unsigned long long)convert->columns * convert->rows) > REDDO2D_MAP_PLACES)
    {
        return REDDO2D_TOO_LARGE;
    }
    // the first orientation is the orthogonal one
    char color[CONVERT_COLOR_BYTES];
    const ConvertGiven given[] = {convert_worded(MAP_WORD_VERSION, MAP_WORD_MAP_VERSION),
                                  convert_coded(MAP_WORD_ORIENTATION, 0u),
                                  convert_worded(MAP_WORD_RENDERORDER, MAP_WORD_RIGHT_DOWN),
                                  convert_counted(MAP_WORD_WIDTH, (double)convert->columns),
                                  convert_counted(MAP_WORD_HEIGHT, (double)convert->rows),
                                  convert_counted(MAP_WORD_TILEWIDTH, (double)across),
                                  convert_counted(MAP_WORD_TILEHEIGHT, (double)down),
                                  convert_counted(MAP_WORD_INFINITE, 0.0),
                                  room_ground_color(convert, color)};
    convert_statement_put(convert, 0u, MAP_WORD_MAP, REDDO2D_NONE, given, EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
    convert_body_put(convert);
    if (((width % across) != 0u) || ((height % down) != 0u))
    {
        convert_noted(convert, convert_text(convert, 0u, MAP_WORD_NAME), "reddo2d.note.room-size");
    }
    answer = convert_orders_begun(convert);
    if ((answer == REDDO2D_READ) && convert->carried)
    {
        room_properties_put(convert, width, height);
    }
    answer = (answer == REDDO2D_READ) ? convert_sprites_begun(convert) : answer;
    answer = (answer == REDDO2D_READ) ? room_tilesets(convert, 1) : answer;
    answer = (answer == REDDO2D_READ) ? convert_sprites_put(convert) : answer;
    answer = (answer == REDDO2D_READ) ? room_layers_put(convert, convert_member(convert, 0u, MAP_WORD_LAYERS), down, 0u)
                                      : answer;
    convert_assets_ended(convert);
    convert_end_put(convert, 0u);
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(convert->out)) ? REDDO2D_TOO_LARGE : answer;
}
