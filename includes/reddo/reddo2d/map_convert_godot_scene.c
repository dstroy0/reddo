// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_godot_scene.c: the layers of tiles of a scene of Godot, and their cells (map_convert_godot_internal.h).
// The source is `tile_map.cpp` and `tile_map_layer.cpp` of Godot.
//
// Godot 4 has a node `TileMapLayer` for each layer, and its older `TileMap` has the layers inside it. Godot 3 has a
// `TileMap` for each layer. The data of a layer are bytes, in base64 or as numbers, or whole numbers of 32 bits. The
// bytes of those numbers are the same bytes.
//
// A cell takes 12 bytes: its column and its row, its source, the column and the row of its tile there, and its
// alternative tile. Godot 3 has the source and the turns in one number of 32 bits
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/base64/base64.h"
#include "map_convert_godot_internal.h"
#include "text/messages/messages.h"

// The forms of the data: 8 bytes for a cell of Godot 3, 12 bytes for one with a place in its source, and 12 bytes of
// Godot 4. GRID_DATA_LAYER is the last one after two bytes for its version
#define GRID_DATA_SHORT 1u
#define GRID_DATA_LONG 2u
#define GRID_DATA_NEW 3u
#define GRID_DATA_LAYER 4u
// the numbers of the member `format` of a `TileMap` from which a cell has 12 bytes, and from which it is that of Godot
// 4
#define GRID_FORMAT_LONG 1u
#define GRID_FORMAT_NEW 2u
// the half offset of a grid of Godot 3 that has none, and its isometric mode
#define GRID_OLD_NO_OFFSET 2u
#define GRID_OLD_ISOMETRIC 1u
// what `old` of a layer is for a scene of Godot 2
#define GRID_EARLY 2u
// the side of a cell of Godot 3 with no size of its own
#define GRID_OLD_CELL 64.0

void grid_noted(const GridMap *map, StatementWord name, const char *text)
{
    if (map->args->notes_out != EMBED_NULL)
    {
        VerbaLinea *const out = &map->args->notes_out->line;
        mmgr_line_put(out, "0: ");
        command_line_message_put(&(MessageCfg){.id = text,
                                               .out = out,
                                               .names = (const char *const[]){"name"},
                                               .values = (const char *const[]){name.text},
                                               .sizes = (const unsigned long long[]){name.length},
                                               .count = 1u});
        mmgr_line_ch(out, '\n');
    }
}

double grid_number(const AtlasWalk *walk, unsigned int at)
{
    double number = 0.0;
    const int is = (at < walk->count) && (statement_number(walk->words[at], &number) == REDDO2D_READ);
    return is ? number : 0.0;
}

int grid_member(const AtlasWalk *walk, const char *member)
{
    return (walk->count > 1u) && statement_word_is(walk->words[0], member);
}

StatementWord grid_key(const AtlasWalk *walk, const char *key)
{
    for (unsigned int at = 1u; (at + 1u) < walk->count; at += 1u)
    {
        if ((walk->words[at].text[-1] != '"') && statement_word_is(walk->words[at], key))
        {
            return walk->words[at + 1u];
        }
    }
    return (StatementWord){"", 0u};
}

int grid_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

// ---- the places ----

static GridPlace scene_place(void)
{
    return (GridPlace){.scale = {1.0, 1.0}, .color = {1.0, 1.0, 1.0, 1.0}, .shows = 1u};
}

// the numbers of the value of the walk into the `count` numbers at `numbers`
static void scene_numbers(const AtlasWalk *walk, double *numbers, unsigned int count)
{
    for (unsigned int at = 0u; (at < count) && ((at + 2u) < walk->count); at += 1u)
    {
        numbers[at] = grid_number(walk, at + 2u);
    }
}

// the statement of the walk, a member of a node, into the place of that node
static void scene_place_read(const AtlasWalk *walk, GridPlace *place)
{
    static const char *const s_turns[] = {"rotation", "rotation_degrees", "skew", "transform"};
    if (grid_member(walk, "position"))
    {
        scene_numbers(walk, place->at, 2u);
    }
    if (grid_member(walk, "scale"))
    {
        scene_numbers(walk, place->scale, 2u);
    }
    if (grid_member(walk, "modulate"))
    {
        scene_numbers(walk, place->color, 4u);
    }
    place->height = grid_member(walk, "z_index") ? grid_number(walk, 1u) : place->height;
    const int hidden = grid_member(walk, "visible") && statement_word_is(walk->words[1], "false");
    place->shows = hidden ? 0u : place->shows;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_turns) / EMBED_SIZEOF(s_turns[0])); at += 1u)
    {
        place->turned |= grid_member(walk, s_turns[at]) ? 1u : 0u;
    }
}

// the place `inner` inside the place `outer`, into `outer`
static void scene_place_joined(GridPlace *outer, const GridPlace *inner)
{
    for (unsigned int axis = 0u; axis < 2u; axis += 1u)
    {
        outer->at[axis] += outer->scale[axis] * inner->at[axis];
        outer->scale[axis] *= inner->scale[axis];
    }
    for (unsigned int channel = 0u; channel < 4u; channel += 1u)
    {
        outer->color[channel] *= inner->color[channel];
    }
    outer->height += inner->height;
    outer->shows &= inner->shows;
    outer->turned |= inner->turned;
}

// the bytes of `path` that `part` begins, and 0 where it does not begin it as whole names
static unsigned int scene_path_begins(StatementWord path, StatementWord part)
{
    const int inside = part.length <= path.length;
    const int is = inside && grid_same((StatementWord){path.text, part.length}, part) &&
                   ((part.length == path.length) || (path.text[part.length] == '/'));
    return is ? part.length : 0u;
}

// Whether the node `name` with the parent `parent` is the node `path` or holds it. The root has no parent
static int scene_holds(StatementWord path, StatementWord parent, StatementWord name)
{
    if (parent.length == 0u)
    {
        return 1;
    }
    unsigned int from = 0u;
    if (!statement_word_is(parent, "."))
    {
        const unsigned int begun = scene_path_begins(path, parent);
        if ((begun == 0u) || (begun >= path.length))
        {
            return 0;
        }
        from = begun + 1u;
    }
    return scene_path_begins((StatementWord){path.text + from, path.length - from}, name) != 0u;
}

// The place of the node with the path `path` in the scene, from the places of each node that holds it
static GridPlace scene_parents(const GridMap *map, StatementWord path)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    GridPlace place = scene_place();
    GridPlace own = scene_place();
    int holds = 0;
    const int root = statement_word_is(path, ".") || (path.length == 0u);
    while (atlas_walk_next(&walk))
    {
        if ((walk.depth == 0u) && !walk.ends)
        {
            scene_place_joined(&place, &own);
            own = scene_place();
            const StatementWord parent = grid_key(&walk, "parent");
            holds = statement_word_is(walk.words[0], "node") &&
                    (root ? (parent.length == 0u) : scene_holds(path, parent, grid_key(&walk, "name")));
        }
        else if (holds && (walk.depth == 1u))
        {
            scene_place_read(&walk, &own);
        }
    }
    scene_place_joined(&place, &own);
    return place;
}

// ---- the data ----

// `number` as `size` bytes onto the bytes of the map, the lowest first
static void scene_bytes_put(const GridMap *map, double number, unsigned int size)
{
    const int fits = (number >= -2147483648.0) && (number <= 4294967295.0);
    // a number below 0 keeps its bits, as Godot has them
    const embed_u32 bits = !fits ? 0u : ((number < 0.0) ? (embed_u32)(embed_i32)number : (embed_u32)number);
    char bytes[4];
    for (unsigned int at = 0u; at < size; at += 1u)
    {
        // the mask keeps one byte
        bytes[at] = (char)((bits >> (at * 8u)) & 0xffu);
    }
    (void)mmgr_line_put_n(&map->bytes->line, bytes, size);
}

// The base64 of `text` as bytes onto those of the map. 1, or 0 with no cell
static int scene_base64_put(const GridMap *map, PlatformText *text)
{
    const embed_word size = (embed_word)platform_text_size(text);
    // each four characters give three bytes at most
    const embed_word room = ((size / 4u) + 1u) * 3u;
    const char *const from = platform_text_bytes(text);
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(room, map->args->owner);
    if ((from == EMBED_NULL) || (cell == EMBED_NULL))
    {
        if (cell != EMBED_NULL)
        {
            g_platform_guard->buf_release(cell, map->args->owner);
        }
        return size == 0u;
    }
    const long long made =
        base64_decode(&(EngineBytesRequest){// Explicit cast reads the characters as the bytes that they are
                                            .in = (const unsigned char *)from,
                                            .in_bytes = size,
                                            .out = cell,
                                            .out_capacity = room});
    if (made > 0)
    {
        // the cell holds the bytes of the answer
        (void)mmgr_line_put_n(&map->bytes->line, (const char *)cell, (embed_word)made);
    }
    g_platform_guard->buf_release(cell, map->args->owner);
    return 1;
}

// The data of the statement of the walk, with its body, as bytes onto those of the map. A call of Godot stands before
// the data, as in `PackedByteArray`. 1, or 0 with no cell
static int scene_data_put(const GridMap *map, AtlasWalk *walk)
{
    const unsigned int own = walk->inside;
    const int body = walk->body;
    const unsigned int size =
        statement_word_is(walk->words[1], "PackedByteArray") || statement_word_is(walk->words[1], "PoolByteArray") ? 1u
                                                                                                                   : 4u;
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(map->args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int from = 2u;
    int more = 1;
    while (more)
    {
        const unsigned int end = walk->body ? (walk->count - 1u) : walk->count;
        for (unsigned int at = from; (at < end) && !walk->ends; at += 1u)
        {
            const StatementWord word = walk->words[at];
            if (word.text[-1] == '"')
            {
                (void)mmgr_line_put_n(&text.line, word.text, word.length);
            }
            else if (!statement_word_is(word, "string"))
            {
                scene_bytes_put(map, grid_number(walk, at), size);
            }
        }
        from = 1u;
        more = body && atlas_walk_next(walk) && (walk->inside >= own);
    }
    const int put = (platform_text_size(&text) == 0ULL) || scene_base64_put(map, &text);
    platform_text_ended(&text);
    return put;
}

// ---- the layers ----

// The node of tiles on its way: what its layers share, and its grid of Godot 3. `inner` counts the layers inside it
typedef struct
{
    StatementWord name;
    StatementWord parent;
    StatementWord set;
    unsigned int external;
    GridPlace place;
    double self[4];
    double size[2];
    unsigned int mode;
    unsigned int offset;
    unsigned int strange;
    unsigned int centered;
    unsigned int format;
    unsigned int first;
    unsigned int inner;
} SceneNode;

// The place of the tile set of `node` at the scale `scale` in the table of the sets, REDDO2D_NONE past its bound
static unsigned int scene_set(GridMap *map, const SceneNode *node, const double *scale)
{
    unsigned int at = 0u;
    while ((at < map->sets_count) &&
           !((map->sets[at].external == node->external) && grid_same(map->sets[at].id, node->set) &&
             (map->sets[at].centered == node->centered) && (map->sets[at].scale[0] == scale[0]) &&
             (map->sets[at].scale[1] == scale[1])))
    {
        at += 1u;
    }
    if ((at == map->sets_count) && (at < GRID_SETS))
    {
        map->sets[at] = (GridSet){
            .id = node->set, .external = node->external, .scale = {scale[0], scale[1]}, .centered = node->centered};
        map->sets_count += 1u;
    }
    return (at < GRID_SETS) ? at : REDDO2D_NONE;
}

// The layer of the map with the number `number` of `node`, the last one of the table: 1, or 0 past its bound
static GridLayer *scene_layer(GridMap *map, SceneNode *node, unsigned int number)
{
    while ((node->inner <= number) && ((node->first + node->inner) < GRID_LAYERS))
    {
        map->layers[node->first + node->inner] = (GridLayer){.name = node->name, .place = scene_place()};
        node->inner += 1u;
    }
    return (number < node->inner) ? &map->layers[node->first + number] : EMBED_NULL;
}

// The statement of the walk, `layer_<n>/<member>`, into that layer of the node. 1, or 0 with no cell
static int scene_inner_read(GridMap *map, SceneNode *node, AtlasWalk *walk)
{
    const StatementWord word = walk->words[0];
    const char *const slash =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = word.text, .cap = word.length, .byte = '/');
    // the slash is inside the word, whose length is an unsigned int
    const unsigned int cut = (slash != EMBED_NULL) ? (unsigned int)(slash - word.text) : word.length;
    double number = 0.0;
    const int numbered = (cut > 6u) && (cut < word.length) &&
                         (statement_number((StatementWord){word.text + 6u, cut - 6u}, &number) == REDDO2D_READ) &&
                         (number >= 0.0) && (number < (double)GRID_LAYERS);
    // the comparisons come first, and thus the cast holds its number
    GridLayer *const layer = numbered ? scene_layer(map, node, (unsigned int)number) : EMBED_NULL;
    if (layer == EMBED_NULL)
    {
        return 1;
    }
    // the member of the layer stands in the place of the first word for the calls that read one
    walk->words[0] = (StatementWord){word.text + cut + 1u, word.length - cut - 1u};
    scene_place_read(walk, &layer->place);
    const int hidden = grid_member(walk, "enabled") && statement_word_is(walk->words[1], "false");
    layer->place.shows = hidden ? 0u : layer->place.shows;
    layer->name = (grid_member(walk, "name") && (walk->words[1].length != 0u)) ? walk->words[1] : layer->name;
    if (grid_member(walk, "tile_data"))
    {
        // the bytes are below REDDO2D_FILE_BYTES, the bound of their text
        layer->first = (unsigned int)platform_text_size(map->bytes);
        const int put = scene_data_put(map, walk);
        layer->count = (unsigned int)platform_text_size(map->bytes) - layer->first;
        layer->format = GRID_DATA_LONG;
        return put;
    }
    return 1;
}

// a statement of the node `node` at the walk: 1, or 0 with no cell
static int scene_node_read(GridMap *map, SceneNode *node, AtlasWalk *walk)
{
    scene_place_read(walk, &node->place);
    const int hidden = grid_member(walk, "enabled") && statement_word_is(walk->words[1], "false");
    node->place.shows = hidden ? 0u : node->place.shows;
    if (grid_member(walk, "self_modulate"))
    {
        scene_numbers(walk, node->self, 4u);
    }
    if (grid_member(walk, "tile_set") && (walk->count > 2u))
    {
        node->external = statement_word_is(walk->words[1], "ExtResource") ? 1u : 0u;
        node->set = walk->words[2];
    }
    if (grid_member(walk, "cell_size"))
    {
        scene_numbers(walk, node->size, 2u);
    }
    const double value = grid_number(walk, 1u);
    // each of these numbers is a small one of Godot, and another number is none of them
    const unsigned int whole = ((value >= 0.0) && (value < 16.0)) ? (unsigned int)value : 15u;
    node->mode = grid_member(walk, "mode") ? whole : node->mode;
    node->offset = grid_member(walk, "cell_half_offset") ? whole : node->offset;
    node->format = grid_member(walk, "format") ? whole : node->format;
    const int is = statement_word_is(walk->words[1], "true");
    node->strange |= (is && grid_member(walk, "compatibility_mode")) ? 1u : 0u;
    node->centered |= (is && grid_member(walk, "centered_textures")) ? 1u : 0u;
    if (grid_member(walk, "tile_data") || grid_member(walk, "tile_map_data"))
    {
        const int fresh = grid_member(walk, "tile_map_data");
        GridLayer *const layer = scene_layer(map, node, 0u);
        if (layer != EMBED_NULL)
        {
            // the bytes are below REDDO2D_FILE_BYTES, the bound of their text
            layer->first = (unsigned int)platform_text_size(map->bytes);
            const int put = scene_data_put(map, walk);
            layer->count = (unsigned int)platform_text_size(map->bytes) - layer->first;
            layer->format = fresh ? GRID_DATA_LAYER : 0u;
            return put;
        }
    }
    const int inner = (walk->words[0].length > 6u) &&
                      grid_same((StatementWord){walk->words[0].text, 6u}, (StatementWord){"layer_", 6u});
    return !inner || scene_inner_read(map, node, walk);
}

// The reason that the layer `layer` of `node` stays out of the map, EMBED_NULL for none
static const char *scene_refused(const SceneNode *node, const GridLayer *layer)
{
    const int old = layer->old != 0u;
    const int custom = old && ((node->mode > GRID_OLD_ISOMETRIC) ||
                               ((node->mode == GRID_OLD_ISOMETRIC) && (node->offset != GRID_OLD_NO_OFFSET)));
    const int turned = (layer->place.turned != 0u) || !(layer->place.scale[0] > 0.0) || !(layer->place.scale[1] > 0.0);
    return (layer->old == GRID_EARLY)       ? "reddo2d.note.layer-godot-2"
           : (node->set.length == 0u)       ? "reddo2d.note.layer-set-scene"
           : turned                         ? "reddo2d.note.layer-turned"
           : custom                         ? "reddo2d.note.layer-grid-form"
           : (old && (node->strange != 0u)) ? "reddo2d.note.layer-textures-old"
           : (!old && (layer->format == GRID_DATA_LONG) && (node->format < GRID_FORMAT_NEW))
               ? "reddo2d.note.layer-cells-early"
               : EMBED_NULL;
}

// The layers of `node` get what they share, and those with no cell go. A layer that a map cannot hold gives a note. 1,
// or 0 past the bound of the tile sets
static int scene_node_ended(GridMap *map, SceneNode *node, unsigned int old)
{
    unsigned int kept = node->first;
    int fits = 1;
    const GridPlace parents = (node->inner != 0u) ? scene_parents(map, node->parent) : scene_place();
    for (unsigned int at = 0u; at < node->inner; at += 1u)
    {
        GridLayer layer = map->layers[node->first + at];
        if (layer.count == 0u)
        {
            continue;
        }
        GridPlace place = parents;
        scene_place_joined(&place, &node->place);
        scene_place_joined(&place, &layer.place);
        for (unsigned int channel = 0u; channel < 4u; channel += 1u)
        {
            place.color[channel] *= node->self[channel];
        }
        layer.place = place;
        layer.old = old;
        layer.order = kept;
        const unsigned int format =
            (old != 0u) ? ((node->format >= GRID_FORMAT_LONG) ? GRID_DATA_LONG : GRID_DATA_SHORT) : layer.format;
        const char *const refused = scene_refused(node, &layer);
        layer.format = ((old == 0u) && (format == GRID_DATA_LONG)) ? GRID_DATA_NEW : format;
        const int square = node->mode != GRID_OLD_ISOMETRIC;
        const int shifted = square && (node->offset != GRID_OLD_NO_OFFSET);
        // the half offsets of Godot 3 are 0 and 1, and 3 and 4 for the other way
        layer.form = (GridForm){.form = !square ? GRID_ISOMETRIC : (shifted ? GRID_HALF_OFFSET : GRID_SQUARE),
                                .layout = !square ? 5u : ((node->offset > GRID_OLD_NO_OFFSET) ? 1u : 0u),
                                .axis = (shifted && ((node->offset % 3u) == 1u)) ? 1u : 0u,
                                .cell = {node->size[0], node->size[1]}};
        if (refused != EMBED_NULL)
        {
            grid_noted(map, layer.name, refused);
            continue;
        }
        layer.centered = node->centered;
        layer.set = scene_set(map, node, place.scale);
        fits = fits && (layer.set != REDDO2D_NONE);
        map->layers[kept] = layer;
        kept += 1u;
    }
    map->layers_count = kept;
    return fits;
}

// A member with the name of a statement of the text comes after the word `set`. That word goes from the walk
static void scene_member_bared(AtlasWalk *walk)
{
    if ((walk->count > 2u) && statement_word_is(walk->words[0], "set"))
    {
        walk->count -= 1u;
        for (unsigned int at = 0u; at < walk->count; at += 1u)
        {
            walk->words[at] = walk->words[at + 1u];
        }
    }
}

unsigned int grid_scene_read(GridMap *map)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    SceneNode node = {.first = 0u};
    unsigned int old = 0u;
    int tiles = 0;
    int fits = 1;
    int cells = 1;
    while (cells && atlas_walk_next(&walk))
    {
        if ((walk.depth == 0u) && !walk.ends)
        {
            fits = (!tiles || scene_node_ended(map, &node, old)) && fits;
            const StatementWord format = grid_key(&walk, "format");
            // the scenes of Godot 2 have the format 1, and those of Godot 3 the format 2
            old = !statement_word_is(walk.words[0], "gd_scene") ? old
                  : statement_word_is(format, "1")              ? GRID_EARLY
                  : statement_word_is(format, "2")              ? 1u
                                                                : 0u;
            tiles = statement_word_is(walk.words[0], "node") && walk.body;
            node = (SceneNode){.name = grid_key(&walk, "name"),
                               .parent = grid_key(&walk, "parent"),
                               .place = scene_place(),
                               .self = {1.0, 1.0, 1.0, 1.0},
                               .size = {GRID_OLD_CELL, GRID_OLD_CELL},
                               .offset = GRID_OLD_NO_OFFSET,
                               .first = map->layers_count};
        }
        else if (tiles && (walk.depth == 1u) && !walk.ends)
        {
            scene_member_bared(&walk);
            cells = scene_node_read(map, &node, &walk);
        }
    }
    fits = (!tiles || scene_node_ended(map, &node, old)) && fits;
    return !cells ? REDDO2D_NO_CELL : (fits ? REDDO2D_READ : REDDO2D_TABLE_FULL);
}

// ---- the cells ----

// the number of `size` bytes at `bytes`, the lowest first
static embed_u32 scene_whole(const unsigned char *bytes, unsigned int size)
{
    embed_u32 number = 0u;
    for (unsigned int at = 0u; at < size; at += 1u)
    {
        number |= (embed_u32)bytes[at] << (at * 8u);
    }
    return number;
}

// `number`, 16 bits, as a number with a sign
static int scene_signed(embed_u32 number)
{
    // the difference is from -32768 to 32767
    return (int)(number ^ 0x8000u) - 0x8000;
}

int grid_cells_read(GridMap *map)
{
    const unsigned char *const bytes = (const unsigned char *)platform_text_bytes(map->bytes);
    map->cells_count = 0u;
    if (bytes == EMBED_NULL)
    {
        return 0;
    }
    for (unsigned int at = 0u; at < map->layers_count; at += 1u)
    {
        GridLayer *const layer = &map->layers[at];
        const unsigned int size = (layer->format == GRID_DATA_SHORT) ? 8u : 12u;
        const unsigned int past = layer->first + layer->count;
        unsigned int from = layer->first + ((layer->format == GRID_DATA_LAYER) ? 2u : 0u);
        layer->first = map->cells_count;
        for (; (from + size) <= past; from += size)
        {
            const unsigned char *const cell = bytes + from;
            const int fresh = layer->format >= GRID_DATA_NEW;
            const embed_u32 mixed = scene_whole(cell + 4u, 4u);
            // Godot 3 has the turns in the bits 29 to 31, which come to the bits 12 to 14
            const GridKey key = {.set = layer->set,
                                 .source = fresh ? (mixed & 0xffffu) : (mixed & 536870911u),
                                 .x = fresh ? (mixed >> 16u) : ((size > 8u) ? scene_whole(cell + 8u, 2u) : 0u),
                                 .y = (size > 8u) ? scene_whole(cell + (fresh ? 8u : 10u), 2u) : 0u,
                                 .other = fresh ? scene_whole(cell + 10u, 2u) : ((mixed >> 29u) << 12u)};
            map->keys[map->cells_count] = key;
            map->cells[map->cells_count] =
                (GridCell){.x = scene_signed(scene_whole(cell, 2u)), .y = scene_signed(scene_whole(cell + 2u, 2u))};
            map->cells_count += 1u;
        }
        layer->count = map->cells_count - layer->first;
    }
    return 1;
}
