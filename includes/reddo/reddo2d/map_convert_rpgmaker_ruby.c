// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_rpgmaker_ruby.c: the reader of a map of RPG Maker XP, VX or VX Ace (map_convert_rpgmaker_internal.h). The
// map is a text already (ruby_text.h), and its tileset comes from the file `Tilesets` beside it. VX has one tileset,
// whose marks are in the file `System`.
//
// VX Ace has the tiles and the flags of MV. Its fourth layer has the shadow of a cell in its four low bits, and the
// region in the bits from 8 up. XP has three layers, and tables for the passages, the priorities and the terrains. The
// source is `Game_Map` of the scripts of the three programs, and tilemap.cpp of mkxp-z for the autotiles of XP.
//
// VX has three layers with the tiles of MV. It casts the shadows of its walls by a rule, as its manual tells
#include "map.h"
#include "map_convert_rpgmaker_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "ruby_text.h"

// the layers of the data of VX Ace, and those of XP
#define RUBY_ACE_LAYERS 4u
#define RUBY_XP_LAYERS 3u
// The side of a tile of both programs. A picture of the water of VX Ace shows for 30 steps of 60 in a second, and one
// of XP for 15 steps of 40
#define RUBY_SIDE 32u
#define RUBY_ACE_TIME 500u
#define RUBY_XP_TIME 375u
// the sides of an autotile of XP in pixels, and its pictures at most
#define RUBY_XP_WIDE 96u
#define RUBY_XP_PICTURES 8u

// The place of the first pair of the statement of the walk. The pairs of an object come after `object` and its class,
// and a member of a body begins its statement
static unsigned int ruby_pairs(const AtlasWalk *walk)
{
    unsigned int from = 0u;
    for (unsigned int at = 1u; (from == 0u) && (at < 5u) && ((at + 1u) < walk->count); at += 1u)
    {
        const int is = (walk->words[at].text[-1] != '"') && statement_word_is(walk->words[at], "object");
        from = is ? (at + 2u) : 0u;
    }
    return from;
}

// Whether the word at `at` tells the encoding of the string after it, as in `name utf8 "Door"`. The start of a list is
// no encoding
static int ruby_encoding(const AtlasWalk *walk, unsigned int at)
{
    return ((at + 1u) < walk->count) && (walk->words[at].text[-1] != '"') && (walk->words[at + 1u].text[-1] == '"') &&
           !statement_word_is(walk->words[at], "[") && !statement_word_is(walk->words[at], "{");
}

// the place after the value at `at`: a word, a string with its encoding, or a list with all its words
static unsigned int ruby_value_past(const AtlasWalk *walk, unsigned int at)
{
    unsigned int depth = 0u;
    unsigned int place = at + (ruby_encoding(walk, at) ? 1u : 0u);
    do
    {
        const int plain = (place < walk->count) && (walk->words[place].text[-1] != '"');
        depth += (plain && (statement_word_is(walk->words[place], "[") || statement_word_is(walk->words[place], "{")))
                     ? 1u
                     : 0u;
        depth -= (plain && (depth != 0u) &&
                  (statement_word_is(walk->words[place], "]") || statement_word_is(walk->words[place], "}")))
                     ? 1u
                     : 0u;
        place += 1u;
    } while ((depth != 0u) && (place < walk->count));
    return place;
}

// the place of the value of the member `member` in the statement of the walk, 0 for none
static unsigned int ruby_place(const AtlasWalk *walk, const char *member)
{
    unsigned int at = ruby_pairs(walk);
    unsigned int found = 0u;
    while ((found == 0u) && ((at + 1u) < walk->count))
    {
        found = statement_word_is(walk->words[at], member) ? (at + 1u) : 0u;
        at = ruby_value_past(walk, at + 1u);
    }
    return found;
}

// the value of the member `member` of the statement of the walk as a word, or `value`
static StatementWord ruby_word(const AtlasWalk *walk, const char *member, StatementWord value)
{
    const unsigned int at = ruby_place(walk, member);
    return (at != 0u) ? walk->words[at + (ruby_encoding(walk, at) ? 1u : 0u)] : value;
}

// the same for a whole number
static unsigned int ruby_number(const AtlasWalk *walk, const char *member, unsigned int value)
{
    const StatementWord word = ruby_word(walk, member, (StatementWord){"", 0u});
    return (word.length != 0u) ? rpg_whole(word, REDDO2D_MAP_PLACES) : value;
}

// whether the statement of the walk is the member `member` with a table in its body
static int ruby_table(const AtlasWalk *walk, const char *member)
{
    return walk->body && (walk->count > 3u) && statement_word_is(walk->words[0], member) &&
           statement_word_is(walk->words[1], "table");
}

// The layers of the data into the places of those of MV. The fourth layer of VX Ace becomes the shadows and the regions
static void ruby_layers_placed(const RpgMap *map, unsigned int layers)
{
    const embed_word places = (embed_word)map->width * map->height;
    embed_u32 *const last = map->data + (places * RUBY_XP_LAYERS);
    for (embed_word at = 0u; (layers == RUBY_ACE_LAYERS) && (at < places); at += 1u)
    {
        map->data[(places * RPG_SHADOWS) + at] = last[at] & 0x0fu;
        map->data[(places * RPG_REGIONS) + at] = (last[at] >> 8u) & 0xffu;
        last[at] = 0u;
    }
}

// The shadows of the walls of a map of VX. A wall or a roof with another one above it casts a shadow over the left half
// of the cell at its right. At the top of the map a wall needs none above it
static void ruby_shadows_cast(const RpgMap *map)
{
    embed_u32 *const shadows =
        (map->data != EMBED_NULL) ? (map->data + ((embed_word)map->width * map->height * RPG_SHADOWS)) : EMBED_NULL;
    for (unsigned int row = 0u; (shadows != EMBED_NULL) && (row < map->height); row += 1u)
    {
        for (unsigned int column = 1u; column < map->width; column += 1u)
        {
            const embed_word place = ((embed_word)row * map->width) + column;
            const int wall = rpgmaker_tile_wall(map->data[place - 1u]) &&
                             ((row == 0u) || rpgmaker_tile_wall(map->data[place - 1u - map->width]));
            // the bits of the two quarters at the left
            shadows[place] = (wall && rpgmaker_tile_shaded(map->data[place])) ? 5u : 0u;
        }
    }
}

void rpg_ruby_map_read(RpgMap *map)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    int is = 0;
    int data = 0;
    int numbered = 0;
    unsigned int layers = 0u;
    map->side = RUBY_SIDE;
    map->levels = RUBY_XP_LAYERS;
    while (atlas_walk_next(&walk))
    {
        if (walk.depth == 0u)
        {
            is = (walk.count > 2u) && statement_word_is(walk.words[0], "value") &&
                 statement_word_is(walk.words[2], "RPG::Map");
        }
        if (is && (walk.depth < 2u))
        {
            numbered = (ruby_place(&walk, "tileset_id") != 0u) || numbered;
            map->tileset = ruby_number(&walk, "tileset_id", map->tileset);
            map->scroll = ruby_number(&walk, "scroll_type", map->scroll);
        }
        // a table with variables of its own stands in a body, as the first item there
        data = (walk.depth == 1u) ? statement_word_is(walk.words[0], "data") : data;
        const int table = ((walk.depth == 1u) && ruby_table(&walk, "data")) ||
                          ((walk.depth == 2u) && data && ruby_table(&walk, "item"));
        if (is && table && (walk.count == 7u))
        {
            layers = rpg_whole(walk.words[5], RUBY_ACE_LAYERS);
            const int ace = layers == RUBY_ACE_LAYERS;
            map->width = (layers >= RUBY_XP_LAYERS) ? rpg_whole(walk.words[3], REDDO2D_MAP_PLACES) : 0u;
            map->height = rpg_whole(walk.words[4], REDDO2D_MAP_PLACES);
            map->form = ace ? RPG_FORM_AUTOTILES : RPG_FORM_XP;
            map->time = ace ? RUBY_ACE_TIME : RUBY_XP_TIME;
            if (map->data != EMBED_NULL)
            {
                rpg_numbers(&walk, map->data, (embed_word)map->width * map->height * layers);
                ruby_layers_placed(map, layers);
            }
        }
    }
    // a map of VX names no tileset, as VX has one alone
    if ((layers == RUBY_XP_LAYERS) && !numbered)
    {
        map->form = RPG_FORM_AUTOTILES;
        map->time = RUBY_ACE_TIME;
        map->vx = 1u;
        map->kinds[0] = RPG_FLAG_COUNTER;
        map->kinds[1] = RPG_FLAG_BUSH;
        map->kinds[2] = 0u;
        ruby_shadows_cast(map);
    }
}

// The names of the member `member` as the images of its tileset, `count` at most, in the folder `folder`. They stand on
// the line of the statement, or in its body. 1, or 0 for a name past its bound
static int ruby_names_read(RpgMap *map, AtlasWalk *walk, const char *member, const char *folder, unsigned int count)
{
    const unsigned int from = ruby_place(walk, member);
    const int listed = (from != 0u) && statement_word_is(walk->words[from], "[");
    const unsigned int past = listed ? ruby_value_past(walk, from) : 0u;
    unsigned int put = 0u;
    int fits = 1;
    // the words `[` and `]` stand round the names
    for (unsigned int at = from + 1u; ((at + 1u) < past) && (put < count); at += 1u)
    {
        const int name = !ruby_encoding(walk, at);
        fits = (!name || rpg_path(folder, walk->words[at], ".png", map->paths[put])) && fits;
        put += name ? 1u : 0u;
    }
    const int bodied = walk->body && (from == 1u) && statement_word_is(walk->words[1], "list");
    const unsigned int own = walk->inside;
    while (bodied && atlas_walk_next(walk) && (walk->inside >= own))
    {
        const int named = (walk->count >= 2u) && (put < count);
        fits = (!named || rpg_path(folder, walk->words[walk->count - 1u], ".png", map->paths[put])) && fits;
        put += 1u;
    }
    return fits;
}

// The table of the walk into the flags of the tiles. A number of the table that is not 0 gives the bits of `bits`. With
// `bits` of 0, the number itself goes in from the bit `shift` up. The places of the image are free until the slots go
// in
static void ruby_flags_read(RpgMap *map, AtlasWalk *walk, unsigned int bits, unsigned int shift)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = map->slots, .val = 0,
               .bytes = (embed_word)RPGMAKER_TILES * EMBED_SIZEOF(embed_u32));
    rpg_numbers(walk, map->slots, RPGMAKER_TILES);
    for (unsigned int tile = 0u; tile < RPGMAKER_TILES; tile += 1u)
    {
        const embed_u32 number = map->slots[tile];
        map->flags[tile] |= (bits != 0u) ? ((number != 0u) ? bits : 0u) : (number << shift);
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = map->slots, .val = 0,
               .bytes = (embed_word)RPGMAKER_TILES * EMBED_SIZEOF(embed_u32));
}

// the members of a tileset in the statement of the walk: 1, or 0 for a name past its bound
static int ruby_tileset_member(RpgMap *map, AtlasWalk *walk)
{
    if (ruby_table(walk, "flags") || ruby_table(walk, "passages"))
    {
        ruby_flags_read(map, walk, 0u, 0u);
        return 1;
    }
    if (ruby_table(walk, "priorities"))
    {
        ruby_flags_read(map, walk, 0u, RPG_FLAG_PRIORITY);
        for (unsigned int tile = 0u; tile < RPGMAKER_TILES; tile += 1u)
        {
            map->flags[tile] |= ((map->flags[tile] >> RPG_FLAG_PRIORITY) != 0u) ? RPG_FLAG_OVER : 0u;
        }
        return 1;
    }
    if (ruby_table(walk, "terrain_tags"))
    {
        ruby_flags_read(map, walk, 0u, RPG_FLAG_TERRAIN);
        return 1;
    }
    const StatementWord name = ruby_word(walk, "tileset_name", (StatementWord){"", 0u});
    const int tileset =
        (name.length == 0u) || rpg_path("../Graphics/Tilesets/", name, ".png", map->paths[RPGMAKER_XP_TILESET]);
    const int xp = map->form == RPG_FORM_XP;
    const char *const folder = xp ? "../Graphics/Autotiles/" : "../Graphics/Tilesets/";
    return ruby_names_read(map, walk, xp ? "autotile_names" : "tileset_names", folder,
                           xp ? RPGMAKER_XP_AUTOTILES : RPGMAKER_IMAGES) &&
           tileset;
}

// the tileset of the map from the text `text` of the list of the tilesets
static unsigned int ruby_tilesets_read(RpgMap *map, StatementWord text)
{
    AtlasWalk walk = {.text = text};
    unsigned int items = 0u;
    unsigned int answer = REDDO2D_NO_IMAGE;
    while (atlas_walk_next(&walk))
    {
        // the place of a tileset in the list is its number
        const int item = (walk.depth == 1u) && statement_word_is(walk.words[0], "item");
        const int is = item && (items == map->tileset) && walk.body;
        items += item ? 1u : 0u;
        const unsigned int own = walk.inside;
        int fits = !is || ruby_tileset_member(map, &walk);
        while (is && atlas_walk_next(&walk) && (walk.inside >= own))
        {
            fits = ((walk.depth != own) || ruby_tileset_member(map, &walk)) && fits;
        }
        answer = is ? (fits ? REDDO2D_READ : REDDO2D_TEXT_LONG) : answer;
    }
    return answer;
}

// The pictures of each autotile of XP, from the size of its image. An image as high as one tile has a tile alone in
// each picture
static void ruby_autotiles_sized(RpgMap *map)
{
    for (unsigned int at = 0u; at < RPGMAKER_XP_AUTOTILES; at += 1u)
    {
        unsigned int up = 0u;
        unsigned int width = 0u;
        unsigned int height = 0u;
        const int is =
            (map->paths[at][0] != '\0') && map->args->sized(map->args->context, map->paths[at], &up, &width, &height);
        map->small[at] = (is && (height == RUBY_SIDE)) ? 1u : 0u;
        const unsigned int pictures = width / ((map->small[at] != 0u) ? RUBY_SIDE : RUBY_XP_WIDE);
        map->pictures[at] = (pictures == 0u) ? 1u : ((pictures < RUBY_XP_PICTURES) ? pictures : RUBY_XP_PICTURES);
    }
}

// The tileset of VX from the text `text` of its system. The first four marks of a tile are for a walk, a boat, a ship
// and an airship that comes down. The marks for a star, a bush and a counter are those of VX Ace
static unsigned int ruby_system_read(RpgMap *map, StatementWord text)
{
    static const char *const s_images[RPGMAKER_IMAGES] = {"TileA1", "TileA2", "TileA3", "TileA4", "TileA5",
                                                          "TileB",  "TileC",  "TileD",  "TileE"};
    AtlasWalk walk = {.text = text};
    int read = 0;
    while (atlas_walk_next(&walk))
    {
        if ((walk.depth == 1u) && ruby_table(&walk, "passages"))
        {
            ruby_flags_read(map, &walk, 0u, 0u);
            read = 1;
        }
    }
    for (unsigned int tile = 0u; tile < RPGMAKER_TILES; tile += 1u)
    {
        const embed_u32 own = map->flags[tile];
        map->flags[tile] = (((own & 1u) != 0u) ? RPG_FLAG_SIDES : 0u) | ((own & 0x0eu) << 8u) |
                           (own & (RPG_FLAG_OVER | RPG_FLAG_BUSH | RPG_FLAG_COUNTER));
    }
    for (unsigned int at = 0u; at < RPGMAKER_IMAGES; at += 1u)
    {
        const StatementWord name = {s_images[at], (at < 5u) ? 6u : 5u};
        (void)rpg_path("../Graphics/System/", name, ".png", map->paths[at]);
    }
    return read ? REDDO2D_READ : REDDO2D_NO_IMAGE;
}

unsigned int rpg_ruby_tileset_read(RpgMap *map)
{
    const char *const file = (map->vx != 0u)              ? "System.rvdata"
                             : (map->form == RPG_FORM_XP) ? "Tilesets.rxdata"
                                                          : "Tilesets.rvdata2";
    char *bytes = EMBED_NULL;
    unsigned int length = 0u;
    unsigned int line = 0u;
    if (!rpg_loaded(map, file, &bytes, &length))
    {
        return REDDO2D_NO_IMAGE;
    }
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(map->args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = EMBED_CALL(reddo2d_ruby_text.imported, Reddo2dRubyTextCfg, .text = bytes, .length = length,
                                     .text_out = &text, .owner = map->args->owner, .line_out = &line);
    g_platform_guard->buf_release(bytes, map->args->owner);
    const char *const made = (answer == REDDO2D_READ) ? platform_text_bytes(&text) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    const StatementWord whole = {made, (made != EMBED_NULL) ? (unsigned int)platform_text_size(&text) : 0u};
    answer = (made == EMBED_NULL) ? REDDO2D_NO_IMAGE
                                  : ((map->vx != 0u) ? ruby_system_read(map, whole) : ruby_tilesets_read(map, whole));
    platform_text_ended(&text);
    if ((answer == REDDO2D_READ) && (map->form == RPG_FORM_XP))
    {
        ruby_autotiles_sized(map);
    }
    return answer;
}

void rpg_ruby_events_put(const RpgMap *map, VerbaLinea *out)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    int events = 0;
    while (atlas_walk_next(&walk))
    {
        events = (walk.depth == 1u) ? statement_word_is(walk.words[0], "events") : events;
        if (!events || (walk.depth != 2u) || !statement_word_is(walk.words[0], "key"))
        {
            continue;
        }
        const unsigned int own = walk.inside;
        int inside = 1;
        int body = walk.body;
        StatementWord name = {"", 0u};
        unsigned int number = 0u;
        int column = 0;
        int row = 0;
        // the pairs of the event itself, and then those of each member in its body
        while (inside)
        {
            const unsigned int from = ruby_pairs(&walk);
            const int member = (walk.depth == 2u) || ((walk.depth == own) && (from == 0u));
            name = member ? ruby_word(&walk, "name", name) : name;
            number = member ? ruby_number(&walk, "id", number) : number;
            column = member ? rpg_cell(ruby_word(&walk, "x", (StatementWord){"", 0u}), column) : column;
            row = member ? rpg_cell(ruby_word(&walk, "y", (StatementWord){"", 0u}), row) : row;
            inside = body && atlas_walk_next(&walk) && (walk.inside >= own);
        }
        rpg_object_put(map, number, name, column, row, out);
    }
}
