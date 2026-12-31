// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_godot_set.c: the tiles of the tile sets of Godot that a map shows (map_convert_godot_internal.h). The
// source is `tile_set.cpp` of Godot 3 and of Godot 4.
//
// A tile set of Godot 4 has sources. A source has an image with a grid of tiles in it, and the statements of a tile
// begin with its place, as `3:1/0/texture_origin`. The number after the place is the alternative tile. A tile set of
// Godot 3 has a number for each tile, as `8/region`, and a tile with the mode 1 or 2 has a grid of its own.
//
// Each tile of the table comes out whole. It has the part of its image, its place from the top left of its cell, and
// its turns. Then it has its color, its pictures and its flags
#include "cellularum_laboro/cellularum_laboro.h"
#include "godot_text.h"
#include "godot_text_internal.h"
#include "map_convert_godot_internal.h"

// the side of a tile of Godot 4 with no size of its own
#define SET_SIDE 16.0
// the tile of Godot 3 that is a part of an image alone, and the bit of a custom data that is true
#define SET_SINGLE 0u

// A source on its way: its number, the name of its resource, and what it gives each of its tiles
typedef struct
{
    unsigned int number;
    StatementWord id;
} SetSource;

// The tile set on its way: its text, its place in the table, its sources, and the tiles of the table that are of it
typedef struct
{
    GridMap *map;
    GridSet *set;
    unsigned int at;
    unsigned int old;
    StatementWord text;
    SetSource *sources;
    unsigned int sources_count;
    unsigned int answer;
} SetRead;

// A name of a statement as it comes apart, with the rest of it
typedef struct
{
    StatementWord rest;
} SetName;

// The next part of the name `name`, up to `mark`, as a whole number into `number`. 1, or 0 where it is none
static int set_name_number(SetName *name, char mark, unsigned int *number)
{
    const char *const end =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = name->rest.text, .cap = name->rest.length, .byte = mark);
    // the mark is inside the name, whose length is an unsigned int
    const unsigned int cut = (end != EMBED_NULL) ? (unsigned int)(end - name->rest.text) : name->rest.length;
    double value = 0.0;
    const int is = (cut != 0u) && (statement_number((StatementWord){name->rest.text, cut}, &value) == REDDO2D_READ) &&
                   (value >= 0.0) && (value < 536870912.0);
    if (is)
    {
        // the comparisons come first, and thus the cast holds its number
        *number = (unsigned int)value;
        const unsigned int past = (end != EMBED_NULL) ? (cut + 1u) : cut;
        name->rest = (StatementWord){name->rest.text + past, name->rest.length - past};
    }
    return is;
}

// whether the name `word` begins with `start`: the rest goes into `name`
static int set_name_begins(StatementWord word, const char *start, SetName *name)
{
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = start, .cap = REDDO2D_CHAIN_BYTES);
    const int is =
        (word.length > length) && grid_same((StatementWord){word.text, length}, (StatementWord){start, length});
    name->rest = is ? (StatementWord){word.text + length, word.length - length} : (StatementWord){"", 0u};
    return is;
}

// ---- the tiles of the table ----

// the order of a tile and a key up to the number of the source, and with `placed` up to the place in it
static int set_order(const GridKey *one, const GridKey *other, int placed)
{
    const unsigned int first[4] = {one->set, one->source, one->x, one->y};
    const unsigned int second[4] = {other->set, other->source, other->x, other->y};
    int order = 0;
    for (unsigned int at = 0u; (order == 0) && (at < (placed ? 4u : 2u)); at += 1u)
    {
        order = (first[at] > second[at]) - (first[at] < second[at]);
    }
    return order;
}

// The first tile of the table with the key `key`, by a binary search. The tiles with that key follow it in line
static unsigned int set_first(const GridMap *map, const GridKey *key, int placed)
{
    unsigned int low = 0u;
    unsigned int high = map->tiles_count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = set_order(&map->tiles[middle].key, key, placed) < 0;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    return low;
}

// The place of the image of the resource `id` in the table of the images, REDDO2D_NONE for a resource that is no file.
// A table that is full, and a path past its bound, are refusals of the set
static unsigned int set_image(SetRead *read, StatementWord id)
{
    GridMap *const map = read->map;
    AtlasWalk walk = {.text = read->text};
    StatementWord path = {"", 0u};
    int more = 1;
    while (more && (path.length == 0u) && atlas_walk_next(&walk))
    {
        const int external = (walk.depth == 0u) && statement_word_is(walk.words[0], "ext_resource");
        // the files of a text come before its other sections
        more = !statement_word_is(walk.words[0], "sub_resource") && !statement_word_is(walk.words[0], "resource") &&
               !statement_word_is(walk.words[0], "node");
        path = (external && grid_same(grid_key(&walk, "id"), id)) ? grid_key(&walk, "path") : path;
    }
    if (path.length == 0u)
    {
        return REDDO2D_NONE;
    }
    char whole[GRID_PATH];
    VerbaLinea line = mmgr_line_over(whole, EMBED_SIZEOF(whole));
    godot_plain_put(&line, path);
    if (mmgr_line_finish(&line) == 0u)
    {
        read->answer = REDDO2D_TEXT_LONG;
        return REDDO2D_NONE;
    }
    unsigned int at = 0u;
    while ((at < map->images_count) &&
           (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = map->images[at], .other = whole, .cap = GRID_PATH) == 0))
    {
        at += 1u;
    }
    if (at == GRID_IMAGES)
    {
        read->answer = REDDO2D_TABLE_FULL;
        return REDDO2D_NONE;
    }
    if (at == map->images_count)
    {
        (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = map->images[at], .src = whole, .cap = GRID_PATH);
        map->images_count += 1u;
    }
    return at;
}

// the numbers of the value of the walk into the two numbers at `pair`
static void set_pair(const AtlasWalk *walk, double *pair)
{
    pair[0] = grid_number(walk, 2u);
    pair[1] = grid_number(walk, 3u);
}

// Whether the shape of the numbers of the walk from the word `from` to `end` is a box with four corners. The least and
// the most of it go into `box`: left, top, right and bottom
static int set_box(const AtlasWalk *walk, unsigned int from, unsigned int end, double *box)
{
    if ((end < from) || ((end - from) != 8u))
    {
        return 0;
    }
    for (unsigned int at = 0u; at < 8u; at += 1u)
    {
        const double number = grid_number(walk, from + at);
        const unsigned int axis = at % 2u;
        box[axis] = ((at < 2u) || (number < box[axis])) ? number : box[axis];
        box[axis + 2u] = ((at < 2u) || (number > box[axis + 2u])) ? number : box[axis + 2u];
    }
    unsigned int corners = 0u;
    for (unsigned int at = 0u; at < 8u; at += 2u)
    {
        const double x = grid_number(walk, from + at);
        const double y = grid_number(walk, from + at + 1u);
        const int side = ((x == box[0]) || (x == box[2])) && ((y == box[1]) || (y == box[3]));
        corners |= side ? (1u << (((x == box[2]) ? 1u : 0u) + ((y == box[3]) ? 2u : 0u))) : 0u;
    }
    return corners == 0x0fu;
}

// ---- Godot 4 ----

// the statement of the walk, with the rest `name` of its name, into the alternative tile `tile`
static void set_other_read(const SetRead *read, const AtlasWalk *walk, SetName name, GridTile *tile)
{
    static const struct
    {
        const char *member;
        unsigned int turn;
    } s_turns[] = {{"flip_h", GRID_FLIP_ACROSS}, {"flip_v", GRID_FLIP_DOWN}, {"transpose", GRID_TRANSPOSE}};
    const int is = statement_word_is(walk->words[1], "true");
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_turns) / EMBED_SIZEOF(s_turns[0])); at += 1u)
    {
        tile->turns |= (is && statement_word_is(name.rest, s_turns[at].member)) ? s_turns[at].turn : 0u;
    }
    if (statement_word_is(name.rest, "texture_origin"))
    {
        set_pair(walk, tile->origin);
    }
    for (unsigned int at = 0u; statement_word_is(name.rest, "modulate") && (at < 4u); at += 1u)
    {
        tile->color[at] = grid_number(walk, at + 2u);
    }
    SetName inner = name;
    unsigned int number = 0u;
    if (is && set_name_begins(name.rest, "custom_data_", &inner) && set_name_number(&inner, '/', &number) &&
        (number < GRID_NAMES))
    {
        tile->flags |= 1u << number;
    }
    if (set_name_begins(name.rest, "physics_layer_", &inner) && set_name_number(&inner, '/', &number) &&
        set_name_begins(inner.rest, "polygon_", &inner) && set_name_number(&inner, '/', &number))
    {
        double box[4];
        const double *const cell = read->set->form.cell;
        const int whole = statement_word_is(inner.rest, "points") && set_box(walk, 2u, walk->count, box) &&
                          (box[0] <= (cell[0] * -0.5)) && (box[1] <= (cell[1] * -0.5)) && (box[2] >= (cell[0] * 0.5)) &&
                          (box[3] >= (cell[1] * 0.5));
        tile->flags |= GRID_FLAG_SHAPE | (whole ? GRID_FLAG_WHOLE : 0u);
        tile->flags |= (is && statement_word_is(inner.rest, "one_way")) ? GRID_FLAG_ONE_WAY : 0u;
    }
}

// the statement of the walk, with the rest `name` of its name, into the pictures of the tile `tile`. 1, or 0 past the
// bound of the frames
static int set_pictures_read(const AtlasWalk *walk, SetName name, GridTile *tile)
{
    const double value = grid_number(walk, 1u);
    const unsigned int whole = ((value >= 0.0) && (value < 65536.0)) ? (unsigned int)value : 0u;
    SetName inner = name;
    unsigned int number = 0u;
    if (statement_word_is(name.rest, "size_in_atlas"))
    {
        set_pair(walk, tile->span);
    }
    if (statement_word_is(name.rest, "animation_separation"))
    {
        set_pair(walk, tile->apart);
    }
    tile->across = statement_word_is(name.rest, "animation_columns") ? whole : tile->across;
    tile->speed = statement_word_is(name.rest, "animation_speed") ? value : tile->speed;
    tile->frames =
        (statement_word_is(name.rest, "animation_frames_count") && (whole > tile->frames)) ? whole : tile->frames;
    if (set_name_begins(name.rest, "animation_frame_", &inner) && set_name_number(&inner, '/', &number))
    {
        tile->frames = (number >= tile->frames) ? (number + 1u) : tile->frames;
        if (number < GRID_FRAMES)
        {
            tile->durations[number] = value;
        }
    }
    return tile->frames <= GRID_FRAMES;
}

// a statement of a tile of the source `source`, `<x>:<y>/…`, into each tile of the table with that place
static void set_tile_read(SetRead *read, const AtlasWalk *walk, unsigned int source)
{
    SetName name = {walk->words[0]};
    GridKey key = {.set = read->at, .source = source};
    if (!set_name_number(&name, ':', &key.x) || !set_name_number(&name, '/', &key.y))
    {
        return;
    }
    unsigned int other = 0u;
    const int numbered = set_name_number(&name, '/', &other);
    GridMap *const map = read->map;
    for (unsigned int at = set_first(map, &key, 1);
         (at < map->tiles_count) && (set_order(&map->tiles[at].key, &key, 1) == 0); at += 1u)
    {
        GridTile *const tile = &map->tiles[at];
        if (!numbered)
        {
            read->answer = set_pictures_read(walk, name, tile) ? read->answer : REDDO2D_TABLE_FULL;
        }
        else if ((tile->key.other & ~GRID_TURNS) == other)
        {
            tile->found = 1u;
            set_other_read(read, walk, name, tile);
        }
    }
}

// The tiles of the source `source` at the end of its section, with what the source gives them. A tile whose source has
// no image file does not draw
static void set_source_ended(SetRead *read, unsigned int source, const GridTile *given)
{
    GridMap *const map = read->map;
    const GridKey key = {.set = read->at, .source = source};
    const double *const cell = read->set->form.cell;
    for (unsigned int at = set_first(map, &key, 0);
         (at < map->tiles_count) && (set_order(&map->tiles[at].key, &key, 0) == 0); at += 1u)
    {
        GridTile *const tile = &map->tiles[at];
        const double place[2] = {(double)tile->key.x, (double)tile->key.y};
        tile->found = (given->image != REDDO2D_NONE) ? tile->found : 0u;
        tile->image = given->image;
        tile->turns ^= tile->key.other & GRID_TURNS;
        const int turned = (tile->turns & GRID_TRANSPOSE) != 0u;
        for (unsigned int axis = 0u; axis < 2u; axis += 1u)
        {
            tile->region[axis] = given->region[axis];
            tile->gap[axis] = given->gap[axis];
            tile->margin[axis] = given->margin[axis];
            tile->corner[axis] = given->margin[axis] + (place[axis] * (given->region[axis] + given->gap[axis]));
            // the way from a picture to the next counts in tiles of the source
            tile->apart[axis] = (tile->apart[axis] + tile->span[axis]) * (given->region[axis] + given->gap[axis]);
            tile->span[axis] = (given->region[axis] * tile->span[axis]) + (given->gap[axis] * (tile->span[axis] - 1.0));
        }
        for (unsigned int axis = 0u; axis < 2u; axis += 1u)
        {
            const double size = tile->span[turned ? (1u - axis) : axis];
            tile->origin[axis] = (cell[axis] * 0.5) - (size * 0.5) - tile->origin[axis];
        }
    }
}

// the sources of the tile set in their sections, with the statements of their tiles
static void set_sources_read(SetRead *read)
{
    AtlasWalk walk = {.text = read->text};
    GridTile given = {.found = 0u};
    unsigned int source = REDDO2D_NONE;
    while ((read->answer == REDDO2D_READ) && atlas_walk_next(&walk))
    {
        if ((walk.depth == 0u) && !walk.ends)
        {
            if (source != REDDO2D_NONE)
            {
                set_source_ended(read, source, &given);
            }
            source = REDDO2D_NONE;
            const int is = statement_word_is(walk.words[0], "sub_resource") && walk.body &&
                           statement_word_is(grid_key(&walk, "type"), "TileSetAtlasSource");
            for (unsigned int at = 0u; is && (at < read->sources_count); at += 1u)
            {
                source = grid_same(read->sources[at].id, grid_key(&walk, "id")) ? read->sources[at].number : source;
            }
            given = (GridTile){.image = REDDO2D_NONE, .region = {SET_SIDE, SET_SIDE}};
        }
        else if ((source != REDDO2D_NONE) && (walk.depth == 1u) && (walk.count > 1u))
        {
            if (grid_member(&walk, "texture") && statement_word_is(walk.words[1], "ExtResource"))
            {
                given.image = set_image(read, walk.words[2]);
            }
            else if (grid_member(&walk, "texture_region_size"))
            {
                set_pair(&walk, given.region);
            }
            else if (grid_member(&walk, "margins"))
            {
                set_pair(&walk, given.margin);
            }
            else if (grid_member(&walk, "separation"))
            {
                set_pair(&walk, given.gap);
            }
            else
            {
                set_tile_read(read, &walk, source);
            }
        }
    }
    if (source != REDDO2D_NONE)
    {
        set_source_ended(read, source, &given);
    }
}

// a statement of the tile set of Godot 4 itself: its grid, its sources and the names of its custom data
static void set_new_read(SetRead *read, const AtlasWalk *walk)
{
    GridForm *const form = &read->set->form;
    const double value = grid_number(walk, 1u);
    const unsigned int whole = ((value >= 0.0) && (value < 16.0)) ? (unsigned int)value : 0u;
    form->form = grid_member(walk, "tile_shape") ? whole : form->form;
    form->layout = grid_member(walk, "tile_layout") ? whole : form->layout;
    form->axis = grid_member(walk, "tile_offset_axis") ? whole : form->axis;
    if (grid_member(walk, "tile_size"))
    {
        set_pair(walk, form->cell);
    }
    SetName name;
    unsigned int number = 0u;
    if (set_name_begins(walk->words[0], "sources/", &name) && set_name_number(&name, '/', &number) &&
        (walk->count > 2u))
    {
        const int fits = read->sources_count < GRID_SOURCES;
        read->answer = fits ? read->answer : REDDO2D_TABLE_FULL;
        if (fits)
        {
            read->sources[read->sources_count] = (SetSource){number, walk->words[2]};
            read->sources_count += 1u;
        }
    }
    if (set_name_begins(walk->words[0], "custom_data_layer_", &name) && set_name_number(&name, '/', &number) &&
        statement_word_is(name.rest, "name") && (number < GRID_NAMES))
    {
        VerbaLinea line = mmgr_line_over(read->set->names[number], REDDO2D_CHAIN_BYTES);
        (void)mmgr_line_put_n(&line, walk->words[1].text, walk->words[1].length);
        read->answer =
            (mmgr_line_finish(&line) != 0u) || (walk->words[1].length == 0u) ? read->answer : REDDO2D_TEXT_LONG;
    }
}

// ---- Godot 3 ----

// The box of the shape `id` of the text into `box`: 1, or 0 for a shape that is no box
static int set_shape_box(const SetRead *read, StatementWord id, double *box)
{
    AtlasWalk walk = {.text = read->text};
    int own = 0;
    int is = 0;
    while (!is && atlas_walk_next(&walk))
    {
        own = (walk.depth == 0u)
                  ? (statement_word_is(walk.words[0], "sub_resource") && grid_same(grid_key(&walk, "id"), id))
                  : own;
        if (own && grid_member(&walk, "extents"))
        {
            box[2] = grid_number(&walk, 2u);
            box[3] = grid_number(&walk, 3u);
            box[0] = -box[2];
            box[1] = -box[3];
            is = 1;
        }
        is = is || (own && grid_member(&walk, "points") && set_box(&walk, 2u, walk.count, box));
    }
    return is;
}

// The shape of the body of the walk, an item of `shapes`, onto the flags of the tiles of the source `source`
static void set_shape_read(SetRead *read, AtlasWalk *walk, unsigned int source)
{
    const unsigned int own = walk->inside;
    GridMap *const map = read->map;
    const GridKey key = {.set = read->at, .source = source};
    double coordinates[2] = {0.0, 0.0};
    double moved[2] = {0.0, 0.0};
    double box[4] = {0.0, 0.0, 0.0, 0.0};
    int straight = 1;
    int shaped = 0;
    unsigned int flags = GRID_FLAG_SHAPE;
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        flags |= (grid_member(walk, "one_way") && statement_word_is(walk->words[1], "true")) ? GRID_FLAG_ONE_WAY : 0u;
        if (grid_member(walk, "autotile_coord"))
        {
            set_pair(walk, coordinates);
        }
        if (grid_member(walk, "shape") && (walk->count > 2u))
        {
            shaped = set_shape_box(read, walk->words[2], box);
        }
        if (grid_member(walk, "shape_transform"))
        {
            straight = (grid_number(walk, 2u) == 1.0) && (grid_number(walk, 3u) == 0.0) &&
                       (grid_number(walk, 4u) == 0.0) && (grid_number(walk, 5u) == 1.0);
            moved[0] = grid_number(walk, 6u);
            moved[1] = grid_number(walk, 7u);
        }
    }
    const double *const cell = read->set->form.cell;
    const int whole = shaped && straight && ((box[0] + moved[0]) <= 0.0) && ((box[1] + moved[1]) <= 0.0) &&
                      ((box[2] + moved[0]) >= cell[0]) && ((box[3] + moved[1]) >= cell[1]);
    flags |= whole ? GRID_FLAG_WHOLE : 0u;
    for (unsigned int at = set_first(map, &key, 0);
         (at < map->tiles_count) && (set_order(&map->tiles[at].key, &key, 0) == 0); at += 1u)
    {
        const int is =
            ((double)map->tiles[at].key.x == coordinates[0]) && ((double)map->tiles[at].key.y == coordinates[1]);
        map->tiles[at].flags |= is ? flags : 0u;
    }
}

// The size of the image of `given` as its part, where Godot 3 names no part of it. An image that is not there gives
// none
static void set_whole(const SetRead *read, GridTile *given)
{
    unsigned int up = 0u;
    unsigned int width = 0u;
    unsigned int height = 0u;
    const Reddo2dAtlasConvertCfg *const args = read->map->args;
    const int named = (given->image != REDDO2D_NONE) && !((given->span[0] > 0.0) && (given->span[1] > 0.0));
    if (named && (args->sized != EMBED_NULL) &&
        args->sized(args->context, read->map->images[given->image], &up, &width, &height))
    {
        given->span[0] = (double)width;
        given->span[1] = (double)height;
    }
}

// The tiles of the source `source` of Godot 3 with what `given` has. `mode` is the mode of the source
static void set_old_ended(SetRead *read, unsigned int source, GridTile *given, unsigned int mode)
{
    set_whole(read, given);
    GridMap *const map = read->map;
    const GridKey key = {.set = read->at, .source = source};
    for (unsigned int at = set_first(map, &key, 0);
         (at < map->tiles_count) && (set_order(&map->tiles[at].key, &key, 0) == 0); at += 1u)
    {
        GridTile *const tile = &map->tiles[at];
        const double place[2] = {(double)tile->key.x, (double)tile->key.y};
        const int turned = (tile->key.other & GRID_TRANSPOSE) != 0u;
        tile->found = (given->image != REDDO2D_NONE) ? 1u : 0u;
        tile->image = given->image;
        tile->turns = tile->key.other & GRID_TURNS;
        for (unsigned int channel = 0u; channel < 4u; channel += 1u)
        {
            tile->color[channel] = given->color[channel];
        }
        for (unsigned int axis = 0u; axis < 2u; axis += 1u)
        {
            const double pitch = given->region[axis] + given->gap[axis];
            tile->corner[axis] = given->corner[axis] + ((mode != SET_SINGLE) ? (place[axis] * pitch) : 0.0);
            tile->span[axis] = (mode != SET_SINGLE) ? given->region[axis] : given->span[axis];
            const double origin = given->origin[turned ? (1u - axis) : axis];
            const unsigned int flip = (axis == 0u) ? GRID_FLIP_ACROSS : GRID_FLIP_DOWN;
            tile->origin[axis] = ((tile->turns & flip) != 0u) ? -origin : origin;
        }
        for (unsigned int axis = 0u; (read->set->centered != 0u) && (axis < 2u); axis += 1u)
        {
            const double size = tile->span[turned ? (1u - axis) : axis];
            tile->origin[axis] += (read->set->form.cell[axis] * 0.5) - (size * 0.5);
        }
    }
}

// The tile set of Godot 3 whose body begins at the place of `walk`
static void set_old_read(SetRead *read, AtlasWalk *walk)
{
    const unsigned int own = walk->inside;
    GridTile given = {.found = 0u};
    unsigned int source = REDDO2D_NONE;
    unsigned int mode = SET_SINGLE;
    while ((read->answer == REDDO2D_READ) && atlas_walk_next(walk) && (walk->inside >= own))
    {
        SetName name = {walk->words[0]};
        unsigned int number = 0u;
        if ((walk->depth != own) || walk->ends || !set_name_number(&name, '/', &number))
        {
            continue;
        }
        if (number != source)
        {
            if (source != REDDO2D_NONE)
            {
                set_old_ended(read, source, &given, mode);
            }
            source = number;
            mode = SET_SINGLE;
            given = (GridTile){.image = REDDO2D_NONE, .color = {1.0, 1.0, 1.0, 1.0}};
        }
        if (statement_word_is(name.rest, "texture") && statement_word_is(walk->words[1], "ExtResource"))
        {
            given.image = set_image(read, walk->words[2]);
        }
        if (statement_word_is(name.rest, "tex_offset"))
        {
            set_pair(walk, given.origin);
        }
        if (statement_word_is(name.rest, "region"))
        {
            set_pair(walk, given.corner);
            given.span[0] = grid_number(walk, 4u);
            given.span[1] = grid_number(walk, 5u);
        }
        for (unsigned int at = 0u; statement_word_is(name.rest, "modulate") && (at < 4u); at += 1u)
        {
            given.color[at] = grid_number(walk, at + 2u);
        }
        // a mode past 0 has a grid of its own
        mode = (statement_word_is(name.rest, "tile_mode") && (grid_number(walk, 1u) > 0.0)) ? 1u : mode;
        if (statement_word_is(name.rest, "autotile/tile_size"))
        {
            set_pair(walk, given.region);
        }
        if (statement_word_is(name.rest, "autotile/spacing"))
        {
            given.gap[0] = grid_number(walk, 1u);
            given.gap[1] = given.gap[0];
        }
        if (statement_word_is(name.rest, "shapes") && walk->body)
        {
            const unsigned int shapes = walk->inside;
            while (atlas_walk_next(walk) && (walk->inside >= shapes))
            {
                if (walk->body)
                {
                    set_shape_read(read, walk, source);
                }
            }
        }
    }
    if (source != REDDO2D_NONE)
    {
        set_old_ended(read, source, &given, mode);
    }
}

// ---- the sets ----

// The tile set in its text. A set of a file is the main resource of that file
static void set_read(SetRead *read)
{
    AtlasWalk walk = {.text = read->text};
    int own = 0;
    while ((read->answer == REDDO2D_READ) && atlas_walk_next(&walk))
    {
        if ((walk.depth == 0u) && !walk.ends)
        {
            own = walk.body && ((read->set->external != 0u) ? statement_word_is(walk.words[0], "resource")
                                                            : (statement_word_is(walk.words[0], "sub_resource") &&
                                                               grid_same(grid_key(&walk, "id"), read->set->id)));
            read->set->read |= own ? 1u : 0u;
            if (own && (read->old != 0u))
            {
                set_old_read(read, &walk);
                own = 0;
            }
        }
        else if (own && (walk.depth == 1u) && (walk.count > 1u))
        {
            set_new_read(read, &walk);
        }
    }
    if ((read->answer == REDDO2D_READ) && (read->old == 0u))
    {
        set_sources_read(read);
    }
}

// The file of the tile set `set` as its text into `text`. 1, or 0 for a file that is not there or that does not read
static int set_file(const GridMap *map, const GridSet *set, PlatformText *text)
{
    char path[GRID_PATH];
    char *bytes = EMBED_NULL;
    embed_word length = 0u;
    unsigned int root = 0u;
    unsigned int line = 0u;
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    StatementWord word = {"", 0u};
    while ((word.length == 0u) && atlas_walk_next(&walk))
    {
        const int is = (walk.depth == 0u) && statement_word_is(walk.words[0], "ext_resource") &&
                       grid_same(grid_key(&walk, "id"), set->id);
        word = is ? grid_key(&walk, "path") : word;
    }
    VerbaLinea out = mmgr_line_over(path, EMBED_SIZEOF(path));
    godot_plain_put(&out, word);
    if ((mmgr_line_finish(&out) == 0u) || (map->args->file == EMBED_NULL) ||
        !map->args->file(map->args->context, path, &bytes, &length))
    {
        return 0;
    }
    const unsigned int answer = EMBED_CALL(reddo2d_godot_text.imported, Reddo2dGodotTextCfg, .text = bytes,
                                           // a file is below REDDO2D_FILE_BYTES
                                           .length = (unsigned int)length, .text_out = text, .owner = map->args->owner,
                                           .root_out = &root, .line_out = &line);
    g_platform_guard->buf_release(bytes, map->args->owner);
    return answer == REDDO2D_READ;
}

unsigned int grid_sets_read(GridMap *map)
{
    SetSource *const sources = (SetSource *)g_platform_guard->temporary_buf_alloc(
        (embed_word)GRID_SOURCES * EMBED_SIZEOF(SetSource), map->args->owner);
    if (sources == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < map->sets_count); at += 1u)
    {
        GridSet *const set = &map->sets[at];
        PlatformText text;
        platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(map->args->owner), PLATFORM_TIER_MOVABLE);
        SetRead read = {.map = map,
                        .set = set,
                        .at = at,
                        .text = {map->args->text, map->args->length},
                        .sources = sources,
                        .answer = REDDO2D_READ};
        set->form.cell[0] = SET_SIDE;
        set->form.cell[1] = SET_SIDE;
        for (unsigned int layer = map->layers_count; layer != 0u; layer -= 1u)
        {
            const GridLayer *const own = &map->layers[layer - 1u];
            const int is = (own->set == at) && (own->old != 0u);
            read.old = is ? 1u : read.old;
            set->form = is ? own->form : set->form;
            set->centered = is ? own->centered : set->centered;
        }
        int there = 1;
        if (set->external != 0u)
        {
            there = set_file(map, set, &text);
            read.text.text = there ? platform_text_bytes(&text) : EMBED_NULL;
            // the text is below REDDO2D_FILE_BYTES, its bound
            read.text.length = (unsigned int)platform_text_size(&text);
        }
        if (there && (read.text.text != EMBED_NULL))
        {
            set_read(&read);
            answer = read.answer;
        }
        platform_text_ended(&text);
    }
    g_platform_guard->buf_release(sources, map->args->owner);
    return answer;
}
