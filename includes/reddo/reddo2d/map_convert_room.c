// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_room.c: a room of GameMaker as a map text of Tiled. A room has only the names of its tilesets, its
// sprites and its objects. The size of a tile is in the file of the tileset, and the size of the image in that of the
// sprite. The caller loads these files (map_convert.h).
//
// The bits of a tile are those of the public HTML5 runtime of GameMaker. The runtime flips the picture first and then
// turns it clockwise. Tiled flips it over its diagonal first, then across and then down
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_convert_internal.h"
#include "memoria_operor/memoria_operor.h"

// the bits of a tile of GameMaker: its index, a flip across, one down, a turn, and no tile
#define ROOM_INDEX 0x0007ffffu
#define ROOM_ACROSS 0x10000000u
#define ROOM_DOWN 0x20000000u
#define ROOM_TURN 0x40000000u
#define ROOM_NONE 0x80000000u
// the size of a tile of a room with no layer of tiles and no grid
#define ROOM_GRID 32u
// the layers inside each other at most
#define ROOM_DEPTH 16u

// a file of the project as its tree. Its words lie in `text`, and thus the text stays as long as they do
typedef struct
{
    PlatformText text;
    JsonBuilt built;
    int read;
} RoomFile;

// the size of a sprite, and the path of the image of its first frame
typedef struct
{
    unsigned int width;
    unsigned int height;
    char image[REDDO2D_MAP_PATH_BYTES];
} RoomSprite;

static int room_empty(StatementWord word)
{
    static const char s_no_id[] = "00000000-0000-0000-0000-000000000000";
    return (word.length == 0u) || json_word_is(word, s_no_id);
}

// The path of the file of the thing `word` in the folder `folder` into `path`, and its name into `name`. In a project
// of GameMaker 2.0 the word is an id, and the project file has the path of each. 1, or 0 for an id that is not there
// and for a path past its bound
static int room_path(const Convert *convert, const char *folder, StatementWord word, char *path, char *name)
{
    static const char s_path[] = "\"resourcePath\": \"";
    VerbaLinea line = mmgr_line_over(path, REDDO2D_MAP_PATH_BYTES);
    VerbaLinea own = mmgr_line_over(name, REDDO2D_MAP_PATH_BYTES);
    if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = convert->rules->name, .other = "gamemaker2",
                    .cap = REDDO2D_RULE_BYTES))
    {
        mmgr_line_put(&line, folder);
        (void)mmgr_line_put_n(&line, word.text, word.length);
        mmgr_line_ch(&line, '/');
        (void)mmgr_line_put_n(&line, word.text, word.length);
        mmgr_line_put(&line, ".yy");
        (void)mmgr_line_put_n(&own, word.text, word.length);
        return (mmgr_line_finish(&line) != 0u) && (mmgr_line_finish(&own) != 0u);
    }
    char *bytes = EMBED_NULL;
    embed_word size = 0u;
    const int loaded =
        (convert->args->file != EMBED_NULL) && convert->args->file(convert->args->context, "", &bytes, &size);
    const char *const id = loaded ? EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = bytes, .cap = size,
                                               .other = word.text, .other_len = word.length, .other_cap = word.length)
                                  : EMBED_NULL;
    // each place lies inside the file
    const embed_word left = (id != EMBED_NULL) ? (size - (embed_word)(id - bytes)) : 0u;
    const embed_word key = EMBED_SIZEOF(s_path) - 1u;
    const char *const found = (id != EMBED_NULL) ? EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = id, .cap = left,
                                                              .other = s_path, .other_len = key, .other_cap = key)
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

// the file at `path` of the project as its tree into `file`. 1, or 0 for one that does not read
static int room_loaded(const Convert *convert, const char *path, RoomFile *file)
{
    char *bytes = EMBED_NULL;
    embed_word size = 0u;
    unsigned int root = 0u;
    unsigned int line = 0u;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = file, .val = 0, .bytes = EMBED_SIZEOF(*file));
    platform_text_begun(&file->text, REDDO2D_FILE_BYTES, platform_owner_place(convert->args->owner),
                        PLATFORM_TIER_MOVABLE);
    const int loaded =
        (convert->args->file != EMBED_NULL) && convert->args->file(convert->args->context, path, &bytes, &size);
    // the caller loads a file below REDDO2D_FILE_BYTES, which an unsigned int holds
    Reddo2dJsonTextCfg json = {.text = bytes,
                               .length = (unsigned int)size,
                               .program = REDDO2D_JSON_GAMEMAKER,
                               .text_out = &file->text,
                               .owner = convert->args->owner,
                               .root_out = &root,
                               .line_out = &line};
    int read = loaded && (reddo2d_json_text.imported(&json) == REDDO2D_READ);
    if (bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(bytes, convert->args->owner);
    }
    json.text = read ? platform_text_bytes(&file->text) : EMBED_NULL;
    json.length = (unsigned int)platform_text_size(&file->text);
    read = (json.text != EMBED_NULL) && (json_text_built(&json, &file->built) == REDDO2D_READ);
    file->read = read;
    return read;
}

static void room_file_ended(const Convert *convert, RoomFile *file)
{
    if (file->read)
    {
        json_text_built_ended(&file->built, convert->args->owner);
    }
    platform_text_ended(&file->text);
}

// The conversion that reads the file `file`
static Convert room_of(const Convert *convert, const RoomFile *file)
{
    Convert of = *convert;
    of.tree = &file->built.tree;
    of.rules = &file->built.rules;
    return of;
}

// The sprite `word` into `sprite`. 1, or 0 for one that is not there or has no frame
static int room_sprite(const Convert *convert, StatementWord word, RoomSprite *sprite)
{
    char path[REDDO2D_MAP_PATH_BYTES];
    char name[REDDO2D_MAP_PATH_BYTES];
    RoomFile file;
    if (room_empty(word) || !room_path(convert, "sprites/", word, path, name))
    {
        return 0;
    }
    int read = room_loaded(convert, path, &file);
    if (read)
    {
        const Convert of = room_of(convert, &file);
        const unsigned int frames = convert_member(&of, 0u, "frames");
        const int some = (frames != REDDO2D_NONE) && (of.tree->nodes[frames].kind == JSON_LIST) &&
                         (of.tree->nodes[frames].count != 0u);
        // the image of a frame has the name of the frame, which is its id in GameMaker 2.0
        const StatementWord named = some ? convert_text(&of, frames + 1u, "name") : convert_word("");
        const StatementWord frame = (some && (named.length == 0u)) ? convert_text(&of, frames + 1u, "id") : named;
        VerbaLinea line = mmgr_line_over(sprite->image, REDDO2D_MAP_PATH_BYTES);
        mmgr_line_put(&line, "sprites/");
        mmgr_line_put(&line, name);
        mmgr_line_ch(&line, '/');
        (void)mmgr_line_put_n(&line, frame.text, frame.length);
        mmgr_line_put(&line, ".png");
        sprite->width = convert_count(&of, 0u, "width");
        sprite->height = convert_count(&of, 0u, "height");
        read =
            (mmgr_line_finish(&line) != 0u) && (frame.length != 0u) && (sprite->width != 0u) && (sprite->height != 0u);
    }
    room_file_ended(convert, &file);
    return read;
}

// the image of the sprite `sprite` as the body of a statement at the depth of a layer
static void room_image_put(const Convert *convert, const RoomSprite *sprite)
{
    mmgr_line_put(convert->out, " :\n    image");
    char path[2u * REDDO2D_MAP_PATH_BYTES];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, (convert->args->before != EMBED_NULL) ? convert->args->before : "");
    mmgr_line_put(&line, sprite->image);
    // the count is that of a path in its bound
    const StatementWord source = {path, (unsigned int)mmgr_line_finish(&line)};
    convert_text_put(convert, "source", source);
    convert_number_put(convert, "width", (double)sprite->width);
    convert_number_put(convert, "height", (double)sprite->height);
    mmgr_line_put(convert->out, "\n  end\n");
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
    RoomFile file;
    if (room_empty(word) || !room_path(convert, "tilesets/", word, path, name) || !room_loaded(convert, path, &file))
    {
        convert_noted(convert, word, "a tileset that is not in the project stays out");
        return REDDO2D_READ;
    }
    const Convert of = room_of(convert, &file);
    const unsigned int across = convert_count(&of, 0u, "tilewidth");
    const unsigned int down = convert_count(&of, 0u, "tileheight");
    const unsigned int gap = convert_count(&of, 0u, "tilehsep");
    const unsigned int margin = convert_count(&of, 0u, "tilexoff");
    const int square = (gap == convert_count(&of, 0u, "tilevsep")) && (margin == convert_count(&of, 0u, "tileyoff"));
    RoomSprite sprite;
    const int drawn = room_sprite(&of, convert_text(&of, 0u, "image"), &sprite) && (across != 0u) && (down != 0u) &&
                      (sprite.width >= (margin + across)) && (sprite.height >= (margin + down));
    room_file_ended(convert, &file);
    if (!drawn)
    {
        convert_noted(convert, word, "a tileset with no image stays out");
        return REDDO2D_READ;
    }
    const unsigned int columns = ((sprite.width - margin) + gap) / (across + gap);
    const unsigned int rows = ((sprite.height - margin) + gap) / (down + gap);
    const ConvertTileset *const last =
        (convert->tilesets_count != 0u) ? &convert->tilesets[convert->tilesets_count - 1u] : EMBED_NULL;
    // `uid` has the count of the tiles here
    const double first = (last != EMBED_NULL) ? ((double)last->first + last->uid) : 1.0;
    const double tiles = (double)columns * rows;
    if ((convert->tilesets_count == REDDO2D_MAP_TILESETS) || ((first + tiles) > (double)REDDO2D_MAP_GID))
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
        convert_noted(convert, word, "Tiled has one gap and one margin, and those across go in");
    }
    mmgr_line_put(convert->out, "  tileset");
    convert_number_put(convert, "firstgid", first);
    convert_text_put(convert, "name", convert_word(name));
    convert_number_put(convert, "tilewidth", (double)across);
    convert_number_put(convert, "tileheight", (double)down);
    convert_number_put(convert, "spacing", (double)gap);
    convert_number_put(convert, "margin", (double)margin);
    convert_number_put(convert, "tilecount", tiles);
    convert_number_put(convert, "columns", (double)columns);
    room_image_put(convert, &sprite);
    return REDDO2D_READ;
}

// Whether the object at `at` is of the record `name`
static int room_is(const Convert *convert, unsigned int at, const char *name)
{
    const Reddo2dRuleRecord *const record = convert->tree->nodes[at].record;
    return (record != EMBED_NULL) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = record->name, .other = name, .cap = REDDO2D_RULE_BYTES);
}

// Each tileset of the layers of the room, one time each. The answer is that of room_tileset_put
static unsigned int room_tilesets(Convert *convert, int write)
{
    unsigned int answer = REDDO2D_READ;
    convert->tilesets_count = 0u;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < convert->tree->count); at += 1u)
    {
        const int tiles = room_is(convert, at, "layer") && (convert_member(convert, at, "tileset") != REDDO2D_NONE);
        const StatementWord word = tiles ? convert_text(convert, at, "tileset") : convert_word("");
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

// the keys that each layer of the map has, from the layer at `at`
static void room_head_put(Convert *convert, unsigned int at, const char *word)
{
    mmgr_line_put(convert->out, "  ");
    mmgr_line_put(convert->out, word);
    convert_number_put(convert, "id", (double)convert->layer);
    convert->layer += 1u;
    convert_text_put(convert, "name", convert_text(convert, at, "name"));
    mmgr_line_put(convert->out, json_word_is(convert_text(convert, at, "visible"), "false") ? " visible 0" : "");
    const double x = convert_number(convert, at, "x", 0u, 0.0);
    const double y = convert_number(convert, at, "y", 0u, 0.0);
    if ((x != 0.0) || (y != 0.0))
    {
        convert_number_put(convert, "offsetx", x);
        convert_number_put(convert, "offsety", y);
    }
}

// the layer of tiles at `at` onto the map
static void room_tiles_put(Convert *convert, unsigned int at, unsigned int down)
{
    const ConvertTileset *const tileset = room_tileset(convert, convert_text(convert, at, "tileset"));
    const unsigned int columns = convert_count(convert, at, "width");
    const unsigned int rows = convert_count(convert, at, "height");
    const unsigned int packed = convert_member(convert, at, "data.packed");
    const unsigned int data = (packed != REDDO2D_NONE) ? packed : convert_member(convert, at, "data");
    if ((tileset == EMBED_NULL) || (tileset->size != convert->grid) || (tileset->down != down) || (columns == 0u) ||
        (data == REDDO2D_NONE))
    {
        convert_noted(convert, convert_text(convert, at, "name"),
                      "a layer with another tile size than the map, or with no tileset, stays out");
        return;
    }
    const StatementWord text = convert->tree->nodes[data].text;
    unsigned int place = 0u;
    room_head_put(convert, at, "layer");
    // each layer of a map has the size of the map
    convert_number_put(convert, "width", (double)convert->columns);
    convert_number_put(convert, "height", (double)convert->rows);
    mmgr_line_put(convert->out, " :\n    data encoding csv :\n");
    // the text gives a tile a step, and a layer with fewer tiles than its size has no tile there
    for (unsigned int row = 0u; row < convert->rows; row += 1u)
    {
        mmgr_line_put(convert->out, "     ");
        for (unsigned int column = 0u; column < convert->columns; column += 1u)
        {
            const int own = (row < rows) && (column < columns);
            const StatementWord word = own ? json_number_next(text, &place) : convert_word("");
            double number = 0.0;
            const int read = (word.length != 0u) && (statement_number(word, &number) == REDDO2D_READ) &&
                             (number >= -2147483648.0) && (number <= 4294967295.0);
            // the comparisons come first, and a number below 0 has the bits of its tile
            const embed_u32 tile = read ? (embed_u32)(long long)number : 0u;
            mmgr_line_ch(convert->out, ' ');
            mmgr_line_decimal(convert->out, room_gid(tile, tileset), 1u);
        }
        mmgr_line_ch(convert->out, '\n');
    }
    mmgr_line_put(convert->out, "    end\n  end\n");
}

// The color `color` of GameMaker, which has the red in its low byte, as `#rrggbb`, or as `#aarrggbb` with `alpha`
static void room_color_put(const Convert *convert, const char *key, double color, int alpha)
{
    // the reads give a color between 0 and 4294967295
    const embed_u32 bits = ((color >= 0.0) && (color <= 4294967295.0)) ? (embed_u32)color : 0xffffffffu;
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_put(convert->out, key);
    mmgr_line_put(convert->out, " \"#");
    if (alpha)
    {
        mmgr_line_hex(convert->out, bits >> 24u, 2u);
    }
    mmgr_line_hex(convert->out, bits & 0xffu, 2u);
    mmgr_line_hex(convert->out, (bits >> 8u) & 0xffu, 2u);
    mmgr_line_hex(convert->out, (bits >> 16u) & 0xffu, 2u);
    mmgr_line_ch(convert->out, '"');
}

// a property of the name `name` with the number `number`, where it is not 1
static void room_scale_put(const Convert *convert, const char *name, double number)
{
    if (number != 1.0)
    {
        mmgr_line_put(convert->out, "        property name ");
        mmgr_line_put(convert->out, name);
        mmgr_line_put(convert->out, " type float");
        convert_number_put(convert, "value", number);
        mmgr_line_ch(convert->out, '\n');
    }
}

// The instances of the layer at `at` as an object group. An object has the name of its object as its type
static void room_objects_put(Convert *convert, unsigned int at)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = convert_member(convert, at, "instances");
    room_head_put(convert, at, "objectgroup");
    mmgr_line_put(convert->out, " :\n");
    for (unsigned int each = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
         (list != REDDO2D_NONE) && (each < nodes[list].next); each = nodes[each].next)
    {
        char path[REDDO2D_MAP_PATH_BYTES];
        char name[REDDO2D_MAP_PATH_BYTES];
        const StatementWord word = convert_text(convert, each, "object");
        const int known = !room_empty(word) && room_path(convert, "objects/", word, path, name);
        const double turn = convert_number(convert, each, "rotation", 0u, 0.0);
        const double across = convert_number(convert, each, "scalex", 0u, 1.0);
        const double down = convert_number(convert, each, "scaley", 0u, 1.0);
        const double color = convert_number(convert, each, "colour", 0u, 4294967295.0);
        const int plain = (across == 1.0) && (down == 1.0) && (color == 4294967295.0);
        mmgr_line_put(convert->out, "    object");
        convert_number_put(convert, "id", (double)convert->object);
        convert->object += 1u;
        convert_text_put(convert, "name", convert_text(convert, each, "name"));
        convert_text_put(convert, "type", known ? convert_word(name) : word);
        convert_number_put(convert, "x", convert_number(convert, each, "x", 0u, 0.0));
        convert_number_put(convert, "y", convert_number(convert, each, "y", 0u, 0.0));
        if (turn != 0.0)
        {
            // GameMaker turns against the clock, and Tiled turns with it
            convert_number_put(convert, "rotation", -turn);
        }
        mmgr_line_put(convert->out, plain ? "\n" : " :\n      properties :\n");
        if (!plain)
        {
            room_scale_put(convert, "scalex", across);
            room_scale_put(convert, "scaley", down);
            if (color != 4294967295.0)
            {
                mmgr_line_put(convert->out, "        property name colour type color");
                room_color_put(convert, "value", color, 1);
                mmgr_line_ch(convert->out, '\n');
            }
            mmgr_line_put(convert->out, "      end\n    end\n");
        }
    }
    mmgr_line_put(convert->out, "  end\n");
}

// the background layer at `at` with its sprite as an image layer. One with a color alone is the color of the map
static void room_image_layer_put(Convert *convert, unsigned int at)
{
    const StatementWord word = convert_text(convert, at, "image");
    RoomSprite sprite;
    if (room_empty(word))
    {
        return;
    }
    if (!room_sprite(convert, word, &sprite))
    {
        convert_noted(convert, word, "a sprite that is not in the project stays out");
        return;
    }
    room_head_put(convert, at, "imagelayer");
    mmgr_line_put(convert->out, json_word_is(convert_text(convert, at, "htiled"), "true") ? " repeatx 1" : "");
    mmgr_line_put(convert->out, json_word_is(convert_text(convert, at, "vtiled"), "true") ? " repeaty 1" : "");
    const double color = convert_number(convert, at, "colour", 0u, 4294967295.0);
    if (color != 4294967295.0)
    {
        room_color_put(convert, "tintcolor", color, 1);
    }
    room_image_put(convert, &sprite);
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
        if (room_is(convert, at, "objectgroup"))
        {
            room_objects_put(convert, at);
        }
        else if (room_is(convert, at, "layer"))
        {
            room_tiles_put(convert, at, down);
        }
        else if (room_is(convert, at, "imagelayer"))
        {
            room_image_layer_put(convert, at);
        }
        else
        {
            convert_noted(convert, convert_text(convert, at, "name"), "Tiled has no layer of this kind");
        }
        answer = room_layers_put(convert, convert_member(convert, at, "layers"), down, depth + 1u);
    }
    return answer;
}

// the color of the lowest background layer with no sprite, as the color of the map
static void room_ground_put(const Convert *convert)
{
    unsigned int lowest = REDDO2D_NONE;
    for (unsigned int at = 0u; at < convert->tree->count; at += 1u)
    {
        const int ground = room_is(convert, at, "imagelayer") && room_empty(convert_text(convert, at, "image")) &&
                           !json_word_is(convert_text(convert, at, "visible"), "false");
        lowest = ground ? at : lowest;
    }
    if (lowest != REDDO2D_NONE)
    {
        room_color_put(convert, "backgroundcolor", convert_number(convert, lowest, "colour", 0u, 4294967295.0), 0);
    }
}

unsigned int convert_room_put(Convert *convert)
{
    // the first look gives the size of a tile, which goes into the head of the map
    PlatformText *const notes = convert->notes;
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
    const unsigned int width = convert_count(convert, 0u, "width");
    const unsigned int height = convert_count(convert, 0u, "height");
    convert->grid = across;
    convert->columns = (width + across - 1u) / across;
    convert->rows = (height + down - 1u) / down;
    // a layer can go past the room, and the map then holds it whole
    for (unsigned int at = 0u; at < convert->tree->count; at += 1u)
    {
        const int own = room_is(convert, at, "layer") && (convert_member(convert, at, "tileset") != REDDO2D_NONE);
        const unsigned int layer_columns = own ? convert_count(convert, at, "width") : 0u;
        const unsigned int layer_rows = own ? convert_count(convert, at, "height") : 0u;
        convert->columns = (layer_columns > convert->columns) ? layer_columns : convert->columns;
        convert->rows = (layer_rows > convert->rows) ? layer_rows : convert->rows;
    }
    if (((unsigned long long)convert->columns * convert->rows) > REDDO2D_MAP_PLACES)
    {
        return REDDO2D_TOO_LARGE;
    }
    mmgr_line_put(convert->out, "map version 1.10 orientation orthogonal renderorder right-down");
    convert_number_put(convert, "width", (double)convert->columns);
    convert_number_put(convert, "height", (double)convert->rows);
    convert_number_put(convert, "tilewidth", (double)across);
    convert_number_put(convert, "tileheight", (double)down);
    mmgr_line_put(convert->out, " infinite 0");
    room_ground_put(convert);
    mmgr_line_put(convert->out, " :\n");
    if (((width % across) != 0u) || ((height % down) != 0u))
    {
        convert_noted(convert, convert_text(convert, 0u, "name"), "the size of the room goes up to a whole tile");
    }
    answer = room_tilesets(convert, 1);
    answer =
        (answer == REDDO2D_READ) ? room_layers_put(convert, convert_member(convert, 0u, "layers"), down, 0u) : answer;
    mmgr_line_put(convert->out, "end\n");
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(convert->out)) ? REDDO2D_TOO_LARGE : answer;
}
