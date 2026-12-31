// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_rpgmaker_lcf.c: the reader of a map of RPG Maker 2000 or 2003 (map_convert_rpgmaker_internal.h). The map
// is a text already (lcf_text.h), and its chipset comes from the database `RPG_RT.ldb` beside it. The source is
// `Game_Map` and `TilemapLayer` of EasyRPG, and the defaults are those of liblcf.
//
// A map has a lower and an upper layer. The database has the passage of 162 parts of the lower layer and of the 144
// tiles of the upper one. A bit of a passage opens a side. The terrain of a cell is that of its lower tile
#include "lcf_text.h"
#include "map.h"
#include "map_convert_rpgmaker_internal.h"
#include "memoria_operor/memoria_operor.h"

// the size of a map with none, and the side of a tile
#define LCF_WIDTH 20u
#define LCF_HEIGHT 15u
#define LCF_SIDE 16u
// the time of a picture of the water in milliseconds: 24 steps of 60 in a second, or 12 of them
#define LCF_TIME 400u
#define LCF_TIME_FAST 200u
// The bits of a passage: the open sides, over the characters, a wall, and a counter
#define LCF_SIDES 0x0fu
#define LCF_ABOVE 0x10u
#define LCF_WALL 0x20u
#define LCF_COUNTER 0x40u
// The parts of the lower layer and the tiles of the upper one, and the places of the three tables in the free cell
#define LCF_LOWER 162u
#define LCF_UPPER 144u
#define LCF_TERRAIN_AT 0u
#define LCF_LOWER_AT LCF_LOWER
#define LCF_UPPER_AT (2u * LCF_LOWER)
#define LCF_VEHICLES_AT (LCF_UPPER_AT + LCF_UPPER)
// the numbers of the terrains, each with a place for its vehicles
#define LCF_TERRAINS 65536u
#define LCF_NUMBERS (LCF_VEHICLES_AT + LCF_TERRAINS)

// The numbers of the member `member` into the `count` numbers at `numbers`, where the statement of the walk has it. A
// long row stands in its body, and a short one on its line. 1, or 0 for another statement
static int lcf_numbers(AtlasWalk *walk, const char *member, embed_u32 *numbers, embed_word count)
{
    if (!statement_word_is(walk->words[0], member))
    {
        return 0;
    }
    for (unsigned int at = 1u; !walk->body && (at < walk->count) && (at <= count); at += 1u)
    {
        numbers[at - 1u] = rpg_whole(walk->words[at], RPG_NUMBER);
    }
    if (walk->body)
    {
        rpg_numbers(walk, numbers, count);
    }
    return 1;
}

void rpg_lcf_map_read(RpgMap *map)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    int is = 0;
    map->form = RPG_FORM_CHIPSET;
    map->side = LCF_SIDE;
    map->levels = 2u;
    map->regions = "terrain";
    while (atlas_walk_next(&walk))
    {
        const int root = (walk.depth == 0u) && statement_word_is(walk.words[0], "Map");
        is = (walk.depth == 0u) ? root : is;
        if (root)
        {
            map->width = LCF_WIDTH;
            map->height = LCF_HEIGHT;
            map->tileset = 1u;
        }
        if (is && (walk.depth < 2u))
        {
            const unsigned int from = root ? 1u : 0u;
            map->width = rpg_member(&walk, from, "width", map->width);
            map->height = rpg_member(&walk, from, "height", map->height);
            map->tileset = rpg_member(&walk, from, "chipset_id", map->tileset);
        }
        const embed_word places = (embed_word)map->width * map->height;
        for (unsigned int upper = 0u; is && (walk.depth == 1u) && (map->data != EMBED_NULL) && (upper < 2u);
             upper += 1u)
        {
            embed_u32 *const data = map->data + (places * upper);
            const int read = lcf_numbers(&walk, (upper != 0u) ? "upper_layer" : "lower_layer", data, places);
            for (embed_word at = 0u; read && (at < places); at += 1u)
            {
                data[at] = rpgmaker_chip_tile(data[at], upper != 0u);
            }
        }
    }
}

// The flags of each tile from the tables at `tables`, and the terrains of the cells with their vehicles. A tile with
// the edge of a wall at its top lets a character in, whatever its part tells
static void lcf_flags_put(RpgMap *map, const embed_u32 *tables)
{
    const embed_word places = (embed_word)map->width * map->height;
    for (unsigned int tile = 1u; tile < RPGMAKER_TILES; tile += 1u)
    {
        const unsigned int part = rpgmaker_chip_part(tile);
        const int upper = part >= LCF_LOWER;
        const embed_u32 bits = (part < (LCF_LOWER + LCF_UPPER)) ? tables[LCF_LOWER_AT + part] : LCF_SIDES;
        const int wall = !upper && ((bits & LCF_WALL) != 0u) && rpgmaker_chip_wall(tile);
        map->flags[tile] = (wall ? 0u : (~bits & LCF_SIDES)) | (((bits & LCF_ABOVE) != 0u) ? RPG_FLAG_OVER : 0u) |
                           ((upper && ((bits & LCF_COUNTER) != 0u)) ? RPG_FLAG_COUNTER : 0u);
    }
    for (embed_word at = 0u; at < places; at += 1u)
    {
        const unsigned int part = rpgmaker_chip_part(map->data[at]);
        const unsigned int terrain = (part < LCF_LOWER) ? (tables[LCF_TERRAIN_AT + part] % LCF_TERRAINS) : 0u;
        const embed_u32 flags[2] = {map->flags[map->data[at]], map->flags[map->data[places + at]]};
        // A ship goes only under an upper tile that is over the characters. An airship lands where each tile has an
        // open side
        const unsigned int ships = ((flags[1] & RPG_FLAG_OVER) != 0u) ? 0u : (RPG_NO_BOAT | RPG_NO_SHIP);
        const int shut =
            ((flags[0] & RPG_FLAG_SIDES) == RPG_FLAG_SIDES) || ((flags[1] & RPG_FLAG_SIDES) == RPG_FLAG_SIDES);
        const unsigned int vehicles = tables[LCF_VEHICLES_AT + terrain] | ships | (shut ? RPG_NO_LANDING : 0u);
        map->data[(places * RPG_REGIONS) + at] = terrain | (vehicles << RPG_VEHICLES_AT);
    }
}

// the terrain that a walk over the database is in: its number, and whether the walk is in the terrains and in one
typedef struct
{
    unsigned int number;
    int terrains;
    int is;
} LcfTerrain;

// the vehicles of the terrain at the statement of the walk into its place in `vehicles`
static void lcf_terrain_read(const AtlasWalk *walk, LcfTerrain *own, embed_u32 *vehicles)
{
    static const struct
    {
        const char *member;
        unsigned int bit;
    } s_members[] = {{"boat_pass", RPG_NO_BOAT},
                     {"ship_pass", RPG_NO_SHIP},
                     {"airship_land", RPG_NO_LANDING},
                     {"airship_pass", RPG_NO_AIRSHIP}};
    own->terrains = (walk->depth == 1u) ? statement_word_is(walk->words[0], "terrains") : own->terrains;
    const int head =
        own->terrains && (walk->depth == 2u) && (walk->count > 1u) && statement_word_is(walk->words[0], "Terrain");
    own->is = (walk->depth <= 2u) ? head : own->is;
    if (head)
    {
        own->number = rpg_whole(walk->words[1], LCF_TERRAINS - 1u);
        // a terrain is open for an airship alone where the file tells nothing
        vehicles[own->number] = RPG_NO_BOAT | RPG_NO_SHIP;
    }
    for (unsigned int at = head ? 2u : 0u; own->is && (walk->depth <= 3u) && ((at + 1u) < walk->count); at += 2u)
    {
        for (unsigned int member = 0u; member < (EMBED_SIZEOF(s_members) / EMBED_SIZEOF(s_members[0])); member += 1u)
        {
            const int is = statement_word_is(walk->words[at], s_members[member].member);
            const int open = statement_word_is(walk->words[at + 1u], "true");
            const embed_u32 rest = vehicles[own->number] & ~s_members[member].bit;
            vehicles[own->number] = is ? (rest | (open ? 0u : s_members[member].bit)) : vehicles[own->number];
        }
    }
}

// The chipset of the map from the text `text` of the database. The places of the image are free until the slots go in,
// and the tables of the chipset stand there
static unsigned int lcf_chipset_read(RpgMap *map, StatementWord text)
{
    AtlasWalk walk = {.text = text};
    embed_u32 *const tables = map->slots;
    StatementWord name = {"", 0u};
    unsigned int speed = 0u;
    LcfTerrain own = {0};
    int chipsets = 0;
    int is = 0;
    int found = 0;
    for (unsigned int at = 0u; at < LCF_NUMBERS; at += 1u)
    {
        // a terrain that the database does not have lets no vehicle in
        tables[at] = (at < LCF_LOWER_AT)      ? 1u
                     : (at < LCF_VEHICLES_AT) ? LCF_SIDES
                                              : (RPG_NO_BOAT | RPG_NO_SHIP | RPG_NO_LANDING | RPG_NO_AIRSHIP);
    }
    tables[LCF_UPPER_AT] = LCF_SIDES | LCF_ABOVE;
    while (atlas_walk_next(&walk))
    {
        chipsets = (walk.depth == 1u) ? statement_word_is(walk.words[0], "chipsets") : chipsets;
        lcf_terrain_read(&walk, &own, tables + LCF_VEHICLES_AT);
        const int head =
            chipsets && (walk.depth == 2u) && (walk.count > 1u) && statement_word_is(walk.words[0], "Chipset");
        is = (walk.depth <= 2u) ? (head && (rpg_whole(walk.words[1], RPG_NUMBER) == map->tileset)) : is;
        found = found || is;
        if (is && (walk.depth <= 3u))
        {
            const unsigned int from = head ? 2u : 0u;
            for (unsigned int at = from; (at + 1u) < walk.count; at += 2u)
            {
                name = statement_word_is(walk.words[at], "chipset_name") ? walk.words[at + 1u] : name;
            }
            map->cyclic = rpg_member(&walk, from, "animation_type", map->cyclic);
            speed = rpg_member(&walk, from, "animation_speed", speed);
        }
        if (is && (walk.depth == 3u) && !lcf_numbers(&walk, "terrain_data", tables + LCF_TERRAIN_AT, LCF_LOWER) &&
            !lcf_numbers(&walk, "passable_data_lower", tables + LCF_LOWER_AT, LCF_LOWER))
        {
            (void)lcf_numbers(&walk, "passable_data_upper", tables + LCF_UPPER_AT, LCF_UPPER);
        }
    }
    map->time = (speed != 0u) ? LCF_TIME_FAST : LCF_TIME;
    lcf_flags_put(map, tables);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = tables, .val = 0,
               .bytes = (embed_word)LCF_NUMBERS * EMBED_SIZEOF(embed_u32));
    // the caller finds the end of the file, as an image can be of three kinds
    const int fits = rpg_path("ChipSet/", name, "", map->paths[0]);
    return !found ? REDDO2D_NO_IMAGE : (fits ? REDDO2D_READ : REDDO2D_TEXT_LONG);
}

unsigned int rpg_lcf_tileset_read(RpgMap *map)
{
    char *bytes = EMBED_NULL;
    unsigned int length = 0u;
    unsigned int line = 0u;
    if (!rpg_loaded(map, "RPG_RT.ldb", &bytes, &length))
    {
        return REDDO2D_NO_IMAGE;
    }
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(map->args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = EMBED_CALL(reddo2d_lcf_text.imported, Reddo2dLcfTextCfg, .text = bytes, .length = length,
                                     .text_out = &text, .owner = map->args->owner, .line_out = &line);
    g_platform_guard->buf_release(bytes, map->args->owner);
    const char *const made = (answer == REDDO2D_READ) ? platform_text_bytes(&text) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    answer = (made != EMBED_NULL)
                 ? lcf_chipset_read(map, (StatementWord){made, (unsigned int)platform_text_size(&text)})
                 : REDDO2D_NO_IMAGE;
    platform_text_ended(&text);
    return answer;
}

void rpg_lcf_events_put(const RpgMap *map, VerbaLinea *out)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    int events = 0;
    while (atlas_walk_next(&walk))
    {
        events = (walk.depth == 1u) ? statement_word_is(walk.words[0], "events") : events;
        if (!events || (walk.depth != 2u) || (walk.count < 2u) || !statement_word_is(walk.words[0], "Event"))
        {
            continue;
        }
        const unsigned int own = walk.inside;
        const unsigned int number = rpg_whole(walk.words[1], REDDO2D_MAP_PLACES);
        const int body = walk.body;
        int inside = 1;
        StatementWord name = {"", 0u};
        int column = 0;
        int row = 0;
        while (inside)
        {
            const unsigned int from = (walk.depth == 2u) ? 2u : 0u;
            const int member = walk.depth <= own;
            for (unsigned int at = from; member && ((at + 1u) < walk.count); at += 2u)
            {
                name = statement_word_is(walk.words[at], "name") ? walk.words[at + 1u] : name;
            }
            column = member ? rpg_cell_member(&walk, from, "x", column) : column;
            row = member ? rpg_cell_member(&walk, from, "y", row) : row;
            inside = body && atlas_walk_next(&walk) && (walk.inside >= own);
        }
        rpg_object_put(map, number, name, column, row, out);
    }
}
