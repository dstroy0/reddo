// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_tilemap.c: the tilemaps of a game, each with the keys of a Tilemap and its Tilemap Renderer of Unity
// (game_format.md). A `tilemap` names a map of the game and a layer of its tiles. The walk reads its keys, and the
// record keeps the place of its line. After the sort of the names, that line reads again for the map that it names. The
// make of a scene finds the layer, as the game does not hold the maps
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"

// The values of a tilemap that its line leaves out. The animations play at the rate of the map file, and each tile
// stands at the middle of its cell. The order is that of a layer of Tiled, the material is lit, and the scene finds the
// bounds
static const double s_tilemap_defaults[REDDO2D_TILEMAP_VALUES] = {1.0,
                                                                  0.5,
                                                                  0.5,
                                                                  (double)REDDO2D_SORT_TOP_LEFT,
                                                                  (double)REDDO2D_MATERIAL_LIT,
                                                                  (double)REDDO2D_CHUNK_CULLING_AUTO,
                                                                  0.0,
                                                                  0.0,
                                                                  (double)REDDO2D_TILEMAP_CHUNK,
                                                                  0.0};

unsigned int game_tilemap_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at)
{
    Reddo2dGame *const game = read->game;
    if (count < 3u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (game->count.tilemaps == game->room.tilemaps)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dTilemap *const tilemap = &game->tilemaps[game->count.tilemaps];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = tilemap, .val = 0, .bytes = EMBED_SIZEOF(*tilemap));
    unsigned int answer = statement_name_set(tilemap->layer, words[2]);
    double number[REDDO2D_TILEMAP_VALUES];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = number, .src = s_tilemap_defaults, .bytes = EMBED_SIZEOF(number));
    unsigned int text[2] = {0u, 0u};
    unsigned int keys_count = 0u;
    const StatementKey *const keys = game_tilemap_keys(&keys_count);
    StatementRecord record = statement_record(keys, keys_count, number, &tilemap->given);
    record.text = text;
    answer = (answer == REDDO2D_READ) ? statement_keys_read(read->text, game_words(0u), words + 3u, count - 3u, &record)
                                      : answer;
    tilemap->rendering = REDDO2D_RENDERING_DEFAULT;
    answer = ((answer == REDDO2D_READ) && (text[1] != 0u))
                 ? game_rendering_read((StatementWord){read->text + text[0], text[1]}, &tilemap->rendering)
                 : answer;
    const int below = (number[REDDO2D_TILEMAP_ANIMATION_FRAME_RATE] < 0.0) ||
                      (number[REDDO2D_TILEMAP_CHUNK_CULLING_BOUNDS_X] < 0.0) ||
                      (number[REDDO2D_TILEMAP_CHUNK_CULLING_BOUNDS_Y] < 0.0);
    answer = ((answer == REDDO2D_READ) && below) ? REDDO2D_RANGE : answer;
    for (unsigned int value = 0u; (answer == REDDO2D_READ) && (value < REDDO2D_TILEMAP_VALUES); value += 1u)
    {
        answer = statement_fixed(number[value], &tilemap->value[value]);
    }
    tilemap->map = REDDO2D_NONE;
    tilemap->line = read->line;
    tilemap->at = at;
    game->count.tilemaps += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
}

unsigned int game_tilemaps_resolved(Reddo2dGame *game, const char *text, unsigned int length, unsigned int *line_out)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < game->count.tilemaps); at += 1u)
    {
        Reddo2dTilemap *const tilemap = &game->tilemaps[at];
        *line_out = tilemap->line;
        answer = game_line_named(game, text, length, tilemap->at, REDDO2D_GAME_MAP, &tilemap->map);
    }
    return answer;
}
