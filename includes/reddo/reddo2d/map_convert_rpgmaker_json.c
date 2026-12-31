// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_rpgmaker_json.c: the reader of a map of RPG Maker MV or MZ (map_convert_rpgmaker_internal.h). The map is
// a text already (json_text.h). Its tileset and the side of its tiles come from files beside it
#include "json_text.h"
#include "json_text_internal.h"
#include "map.h"
#include "map_convert_rpgmaker_internal.h"

// The numbers of the map from its text. With a table for its data, the data go into it too
void rpg_json_map_read(RpgMap *map)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    while (atlas_walk_next(&walk))
    {
        const int root = (walk.depth == 0u) && statement_word_is(walk.words[0], "map");
        const int set = (walk.depth == 1u) && statement_word_is(walk.words[0], "set");
        if (root || set)
        {
            map->width = rpg_member(&walk, 1u, "width", map->width);
            map->height = rpg_member(&walk, 1u, "height", map->height);
            map->tileset = rpg_member(&walk, 1u, "tilesetId", map->tileset);
            map->scroll = rpg_member(&walk, 1u, "scrollType", map->scroll);
        }
        else if ((map->data != EMBED_NULL) && walk.body && (walk.depth == 1u) &&
                 statement_word_is(walk.words[0], "data"))
        {
            rpg_numbers(&walk, map->data, (embed_word)map->width * map->height * RPG_DATA);
        }
    }
}

// A tileset with a few flags has them as one word, as in `flags [16,0]`. The call reads them from the pairs of the
// statement of the walk, from the word `from` on
static void rpg_flags_read(RpgMap *map, const AtlasWalk *walk, unsigned int from)
{
    for (unsigned int at = from; (at + 1u) < walk->count; at += 2u)
    {
        unsigned int byte = 0u;
        unsigned int put = 0u;
        const StatementWord word = walk->words[at + 1u];
        const int is = statement_word_is(walk->words[at], "flags") && (word.length > 2u) && (word.text[0] == '[');
        // the brackets are no part of the numbers
        const StatementWord list = is ? (StatementWord){word.text + 1, word.length - 2u} : (StatementWord){"", 0u};
        StatementWord number = json_number_next(list, &byte);
        while ((number.length != 0u) && (put < RPGMAKER_TILES))
        {
            map->flags[put] = rpg_whole(number, RPG_NUMBER);
            put += 1u;
            number = json_number_next(list, &byte);
        }
    }
}

// the names of the images and the flags of the tileset whose statements begin at the place of `walk`: 1, or 0 for a
// name past its bound
static int rpg_tileset_read(RpgMap *map, AtlasWalk *walk)
{
    const unsigned int own = walk->inside;
    int fits = 1;
    // the pairs of an item come after its two first words
    rpg_flags_read(map, walk, 2u);
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        if ((walk->depth == own) && walk->body && statement_word_is(walk->words[0], "tilesetNames"))
        {
            const unsigned int names = walk->inside;
            unsigned int at = 0u;
            while (atlas_walk_next(walk) && (walk->inside >= names))
            {
                const int named = (walk->count == 2u) && (at < RPGMAKER_IMAGES);
                fits = (!named || rpg_path("../img/tilesets/", walk->words[1], ".png", map->paths[at])) && fits;
                at += 1u;
            }
        }
        else if ((walk->depth == own) && walk->body && statement_word_is(walk->words[0], "flags"))
        {
            rpg_numbers(walk, map->flags, RPGMAKER_TILES);
        }
        else if ((walk->depth == own) && statement_word_is(walk->words[0], "set"))
        {
            rpg_flags_read(map, walk, 1u);
        }
    }
    return fits;
}

// The file `name` of the folder of the map as its text into `text`. The answer is REDDO2D_READ, or REDDO2D_NO_IMAGE for
// a file that is not there or that does not read
static unsigned int rpg_file(const RpgMap *map, const char *name, PlatformText *text)
{
    char *bytes = EMBED_NULL;
    unsigned int length = 0u;
    unsigned int root = 0u;
    unsigned int line = 0u;
    if (!rpg_loaded(map, name, &bytes, &length))
    {
        return REDDO2D_NO_IMAGE;
    }
    const unsigned int answer = EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = bytes,
                                           .length = length, .program = REDDO2D_JSON_RPGMAKER, .text_out = text,
                                           .owner = map->args->owner, .root_out = &root, .line_out = &line);
    g_platform_guard->buf_release(bytes, map->args->owner);
    return (answer == REDDO2D_READ) ? REDDO2D_READ : REDDO2D_NO_IMAGE;
}

// The tileset of the map from the list of the tilesets. The answer is REDDO2D_READ, REDDO2D_NO_IMAGE for a list or a
// tileset that is not there, or REDDO2D_TEXT_LONG
static unsigned int rpg_tilesets_read(RpgMap *map)
{
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(map->args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = rpg_file(map, "Tilesets.json", &text);
    const char *const bytes = (answer == REDDO2D_READ) ? platform_text_bytes(&text) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    AtlasWalk walk = {.text = {bytes, (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&text) : 0u}};
    unsigned int items = 0u;
    answer = REDDO2D_NO_IMAGE;
    while (atlas_walk_next(&walk))
    {
        if ((walk.depth == 1u) && statement_word_is(walk.words[0], "item"))
        {
            // the place of a tileset in the list is its number
            const int is = (items == map->tileset) && walk.body;
            items += 1u;
            answer = is ? (rpg_tileset_read(map, &walk) ? REDDO2D_READ : REDDO2D_TEXT_LONG) : answer;
        }
    }
    platform_text_ended(&text);
    return answer;
}

// the side of a tile of the project, which `System.json` of MZ can have
static unsigned int rpg_side(const RpgMap *map)
{
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(map->args->owner), PLATFORM_TIER_MOVABLE);
    const char *const bytes =
        (rpg_file(map, "System.json", &text) == REDDO2D_READ) ? platform_text_bytes(&text) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    AtlasWalk walk = {.text = {bytes, (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&text) : 0u}};
    unsigned int side = map->side;
    while (atlas_walk_next(&walk))
    {
        const int set = (walk.depth == 1u) && statement_word_is(walk.words[0], "set");
        // the members of the root follow its two first words
        side = set ? rpg_member(&walk, 1u, "tileSize", side) : side;
        side = (walk.depth == 0u) ? rpg_member(&walk, 2u, "tileSize", side) : side;
    }
    platform_text_ended(&text);
    return side;
}

unsigned int rpg_json_tileset_read(RpgMap *map)
{
    map->side = rpg_side(map);
    return rpg_tilesets_read(map);
}

// the event whose statement the walk is at, as an object with its name and its place
static void rpg_event_put(const RpgMap *map, AtlasWalk *walk, VerbaLinea *out)
{
    const unsigned int own = walk->inside;
    StatementWord name = {"", 0u};
    for (unsigned int at = 1u; (at + 1u) < walk->count; at += 2u)
    {
        name = statement_word_is(walk->words[at], "name") ? walk->words[at + 1u] : name;
    }
    const unsigned int number = rpg_member(walk, 1u, "id", 0u);
    int column = rpg_cell_member(walk, 1u, "x", 0);
    int row = rpg_cell_member(walk, 1u, "y", 0);
    while (walk->body && atlas_walk_next(walk) && (walk->inside >= own))
    {
        // a page has members with these names too, one deeper
        const int set = (walk->depth == own) && statement_word_is(walk->words[0], "set");
        name = (set && (walk->count > 2u) && statement_word_is(walk->words[1], "name")) ? walk->words[2] : name;
        column = set ? rpg_cell_member(walk, 1u, "x", column) : column;
        row = set ? rpg_cell_member(walk, 1u, "y", row) : row;
        walk->body = 1;
    }
    rpg_object_put(map, number, name, column, row, out);
}

void rpg_json_events_put(const RpgMap *map, VerbaLinea *out)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    int events = 0;
    while (atlas_walk_next(&walk))
    {
        events = (walk.depth == 1u) ? statement_word_is(walk.words[0], "events") : events;
        if (events && (walk.depth == 2u) && statement_word_is(walk.words[0], "event"))
        {
            rpg_event_put(map, &walk, out);
        }
    }
}
