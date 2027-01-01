// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_light.c: the lights of a game and the blend styles of their light, as the 2D lights of Unity have them
// (game_format.md). The walk reads each light, each blend style, and each point of a freeform or a mesh light. A point
// keeps the place of its line. After the sort of the names, that line reads again for the light that it names. Then
// each light takes its points, and the read checks its shape and its sprite. A key of a number can name a variable of
// the object that carries the light, and the light keeps the name
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"

// The factor that multiplies the color and the factor that adds to it, for each mode, in 16.16. Unity gives these
// factors to its blend modes
static const embed_i32 s_mode_factors[3][2] = {{REDDO2D_FIXED(1), 0}, {0, REDDO2D_FIXED(1)}, {0, -REDDO2D_FIXED(1)}};

// The shape of a freeform light with no points. It is a square 100 pixels on a side about the place of the light, as
// the shape of a new freeform light of Unity is
static const embed_i32 s_square[REDDO2D_LIGHT_SQUARE][2] = {{REDDO2D_FIXED(-50), REDDO2D_FIXED(-50)},
                                                            {REDDO2D_FIXED(50), REDDO2D_FIXED(-50)},
                                                            {REDDO2D_FIXED(50), REDDO2D_FIXED(50)},
                                                            {REDDO2D_FIXED(-50), REDDO2D_FIXED(50)}};

unsigned int game_layers_read(StatementWord word, unsigned int *layers)
{
    *layers = 0u;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < word.length);)
    {
        const char *const comma =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = word.text + at, .cap = word.length - at, .byte = ',');
        // the comma, where found, lies inside the word
        const unsigned int end = (comma != EMBED_NULL) ? (unsigned int)(comma - word.text) : word.length;
        unsigned int layer = 0u;
        answer = statement_code((StatementWord){word.text + at, end - at}, game_words(GAME_WORDS_LAYER), &layer);
        const unsigned int bit = 1u << layer;
        answer = ((answer == REDDO2D_READ) && ((*layers & bit) != 0u)) ? REDDO2D_TWICE : answer;
        *layers |= bit;
        at = end + 1u;
    }
    // a comma at the end names an empty layer
    return ((answer == REDDO2D_READ) && (word.text[word.length - 1u] == ',')) ? REDDO2D_UNKNOWN : answer;
}

unsigned int game_rendering_read(StatementWord word, unsigned int *rendering)
{
    *rendering = 0u;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < word.length);)
    {
        const char *const comma =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = word.text + at, .cap = word.length - at, .byte = ',');
        // the comma, where found, lies inside the word
        const unsigned int end = (comma != EMBED_NULL) ? (unsigned int)(comma - word.text) : word.length;
        unsigned int layer = 0u;
        answer =
            game_whole((StatementWord){word.text + at, end - at}, 0.0, (double)(REDDO2D_RENDERING_LAYERS - 1u), &layer);
        // a layer that the read refuses takes no bit
        const unsigned int bit = (answer == REDDO2D_READ) ? (1u << layer) : 0u;
        answer = ((answer == REDDO2D_READ) && ((*rendering & bit) != 0u)) ? REDDO2D_TWICE : answer;
        *rendering |= bit;
        at = end + 1u;
    }
    // a comma at the end names an empty layer
    return ((answer == REDDO2D_READ) && (word.text[word.length - 1u] == ',')) ? REDDO2D_UNKNOWN : answer;
}

// whether the value `at` of a light is a color, which keeps its bits
static int light_colored(unsigned int at)
{
    return (at == REDDO2D_LIGHT_COLOR) || (at == REDDO2D_LIGHT_SHADOW_COLOR) || (at == REDDO2D_LIGHT_VOLUME_COLOR);
}

// The values of a light, as the read of its keys put them in `number`, put in 16.16. The ruleset has the limits of each
// value. The inner radius is no more than the outer, and the inner angle no more than the outer.
//
// The bits `given` name the keys that the line gives. A volume color that the line does not give is the color. A
// shadow angle that the line gives sets the truth REDDO2D_LIGHT_SHADOW_AIMED. The answer is REDDO2D_READ, or
// REDDO2D_RANGE
static unsigned int light_values(Reddo2dLight *light, const double *number, unsigned int given)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < REDDO2D_LIGHT_VALUES); at += 1u)
    {
        if (light_colored(at))
        {
            // a color of 6 hex digits is below 2 to the power 24
            light->value[at] = (embed_i32)number[at];
            continue;
        }
        answer = statement_fixed(number[at], &light->value[at]);
    }
    const int volume_given = (given & (1u << REDDO2D_LIGHT_VOLUME_COLOR)) != 0u;
    light->value[REDDO2D_LIGHT_VOLUME_COLOR] =
        light->value[volume_given ? REDDO2D_LIGHT_VOLUME_COLOR : REDDO2D_LIGHT_COLOR];
    const int aimed = (given & (1u << REDDO2D_LIGHT_SHADOW_ANGLE)) != 0u;
    light->value[REDDO2D_LIGHT_SHADOW_AIMED] = aimed ? REDDO2D_FIXED(1) : 0;
    const int fits = (number[REDDO2D_LIGHT_INNER_RADIUS] <= number[REDDO2D_LIGHT_OUTER_RADIUS]) &&
                     (number[REDDO2D_LIGHT_INNER_ANGLE] <= number[REDDO2D_LIGHT_OUTER_ANGLE]);
    return ((answer == REDDO2D_READ) && !fits) ? REDDO2D_RANGE : answer;
}

// A global light alone in its blend style on each of its layers, as Unity uses one global light there. The answer is
// REDDO2D_READ, or REDDO2D_TWICE where a global light of the game before it shares the blend style and a layer
static unsigned int light_global_alone(const Reddo2dGame *game, const Reddo2dLight *light)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int before = 0u; (light->kind == REDDO2D_LIGHT_GLOBAL) && (before < game->count.lights); before += 1u)
    {
        const Reddo2dLight *const other = &game->lights[before];
        const int shared = (other->kind == REDDO2D_LIGHT_GLOBAL) && ((other->layers & light->layers) != 0u) &&
                           (other->value[REDDO2D_LIGHT_BLEND_STYLE] == light->value[REDDO2D_LIGHT_BLEND_STYLE]);
        answer = shared ? REDDO2D_TWICE : answer;
    }
    return answer;
}

// The keys of the light that name a variable, from the places and lengths `bound` of the read of its keys. A key of a
// global light names no variable, since no instance carries the light. A bound shadow angle aims the shadows as a
// given one does. The answer is REDDO2D_READ, REDDO2D_NUMBER for a global light, REDDO2D_TABLE_FULL past
// REDDO2D_LIGHT_BINDS, or REDDO2D_TEXT_LONG
static unsigned int light_bound_read(const char *text, Reddo2dLight *light, const unsigned int *bound)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < REDDO2D_LIGHT_VALUES); at += 1u)
    {
        const unsigned int length = bound[(2u * at) + 1u];
        if (length == 0u)
        {
            continue;
        }
        if ((light->kind == REDDO2D_LIGHT_GLOBAL) || (light->binds == REDDO2D_LIGHT_BINDS))
        {
            return (light->kind == REDDO2D_LIGHT_GLOBAL) ? REDDO2D_NUMBER : REDDO2D_TABLE_FULL;
        }
        light->bound_key[light->binds] = at;
        answer = statement_name_set(light->bound[light->binds], (StatementWord){text + bound[2u * at], length});
        light->value[REDDO2D_LIGHT_SHADOW_AIMED] =
            (at == REDDO2D_LIGHT_SHADOW_ANGLE) ? REDDO2D_FIXED(1) : light->value[REDDO2D_LIGHT_SHADOW_AIMED];
        light->binds += 1u;
    }
    return answer;
}

unsigned int game_light_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at)
{
    Reddo2dGame *const game = read->game;
    if (count < 3u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (game->count.lights == game->room.lights)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dLight *const light = &game->lights[game->count.lights];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = light, .val = 0, .bytes = EMBED_SIZEOF(*light));
    unsigned int answer = statement_name_set(light->name, words[1]);
    answer =
        (answer == REDDO2D_READ) ? statement_code(words[2], game_words(GAME_WORDS_LIGHT_KIND), &light->kind) : answer;
    const RulesRecord *const ruled = game_record(GAME_STATEMENT_LIGHT);
    double number[REDDO2D_LIGHT_VALUES];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = number, .src = ruled->defaults, .bytes = EMBED_SIZEOF(number));
    unsigned int given = 0u;
    unsigned int text[2u * GAME_LIGHT_TEXTS] = {0u};
    unsigned int bound[2u * REDDO2D_LIGHT_VALUES] = {0u};
    StatementRecord record = statement_record(ruled->keys, ruled->count, number, &given);
    record.text = text;
    record.bound = bound;
    record.limits = ruled->limits;
    answer = (answer == REDDO2D_READ) ? statement_keys_read(read->text, game_words(0u), words + 3u, count - 3u, &record)
                                      : answer;
    light->layers = REDDO2D_LAYERS_ALL;
    answer = ((answer == REDDO2D_READ) && (text[(2u * GAME_LIGHT_LAYERS) + 1u] != 0u))
                 ? game_layers_read(
                       (StatementWord){read->text + text[2u * GAME_LIGHT_LAYERS], text[(2u * GAME_LIGHT_LAYERS) + 1u]},
                       &light->layers)
                 : answer;
    answer = ((answer == REDDO2D_READ) && (text[(2u * GAME_LIGHT_SPRITE) + 1u] != 0u))
                 ? statement_name_set(light->sprite, (StatementWord){read->text + text[2u * GAME_LIGHT_SPRITE],
                                                                     text[(2u * GAME_LIGHT_SPRITE) + 1u]})
                 : answer;
    answer = ((answer == REDDO2D_READ) && (text[(2u * GAME_LIGHT_COOKIE) + 1u] != 0u))
                 ? statement_name_set(light->cookie, (StatementWord){read->text + text[2u * GAME_LIGHT_COOKIE],
                                                                     text[(2u * GAME_LIGHT_COOKIE) + 1u]})
                 : answer;
    light->rendering = REDDO2D_RENDERING_DEFAULT;
    answer = ((answer == REDDO2D_READ) && (text[(2u * GAME_LIGHT_RENDERING) + 1u] != 0u))
                 ? game_rendering_read((StatementWord){read->text + text[2u * GAME_LIGHT_RENDERING],
                                                       text[(2u * GAME_LIGHT_RENDERING) + 1u]},
                                       &light->rendering)
                 : answer;
    answer = (answer == REDDO2D_READ) ? light_values(light, number, given) : answer;
    answer = (answer == REDDO2D_READ) ? light_bound_read(read->text, light, bound) : answer;
    answer = (answer == REDDO2D_READ) ? light_global_alone(game, light) : answer;
    light->line = read->line;
    light->at = at;
    game->count.lights += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
}

unsigned int game_light_point_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at)
{
    Reddo2dGame *const game = read->game;
    if (count != 4u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (game->count.light_points == game->room.light_points)
    {
        return REDDO2D_TABLE_FULL;
    }
    double numbers[2] = {0.0, 0.0};
    unsigned int answer = statement_number(words[2], &numbers[0]);
    answer = (answer == REDDO2D_READ) ? statement_number(words[3], &numbers[1]) : answer;
    Reddo2dLightPoint *const point = &game->light_points[game->count.light_points];
    answer = (answer == REDDO2D_READ) ? statement_fixed(numbers[0], &point->x) : answer;
    answer = (answer == REDDO2D_READ) ? statement_fixed(numbers[1], &point->y) : answer;
    point->light = REDDO2D_NONE;
    point->line = read->line;
    point->at = at;
    game->count.light_points += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
}

unsigned int game_style_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at)
{
    Reddo2dGame *const game = read->game;
    if ((count < 3u) || (count > 6u))
    {
        return REDDO2D_WORD_COUNT;
    }
    unsigned int index = 0u;
    unsigned int mode = 0u;
    unsigned int answer = game_placed_whole(GAME_STATEMENT_BLEND_STYLE, 0u, words[1], &index);
    answer = (answer == REDDO2D_READ) ? statement_code(words[2], game_words(GAME_WORDS_STYLE_MODE), &mode) : answer;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if ((game->styles_given & (1u << index)) != 0u)
    {
        return REDDO2D_TWICE;
    }
    Reddo2dStyle style = {.multiplicative = s_mode_factors[mode][0],
                          .additive = s_mode_factors[mode][1],
                          .channel = REDDO2D_CHANNEL_NONE,
                          .inverted = 0u};
    const StatementKey *const keys = game_record(GAME_STATEMENT_BLEND_STYLE)->keys;
    unsigned int next = 3u;
    if (((next + 1u) < count) && statement_word_is(words[next], keys[GAME_STYLE_MASK].word))
    {
        unsigned int channel = 0u;
        answer = statement_code(words[next + 1u], game_words(GAME_WORDS_CHANNEL), &channel);
        style.channel = channel + 1u;
        next += 2u;
    }
    if ((answer == REDDO2D_READ) && (next < count) && (style.channel != REDDO2D_CHANNEL_NONE) &&
        statement_word_is(words[next], keys[GAME_STYLE_INVERTED].word))
    {
        style.inverted = 1u;
        next += 1u;
    }
    answer = ((answer == REDDO2D_READ) && (next != count)) ? REDDO2D_UNKNOWN : answer;
    if (answer == REDDO2D_READ)
    {
        game->style[index] = style;
        game->styles_given |= 1u << index;
        game->head[index] = (Reddo2dHeadPlace){.line = read->line, .at = at};
    }
    return answer;
}

// 1 where the kind `kind` of a light takes points: a freeform light or a mesh light
static int light_pointed(unsigned int kind)
{
    return (kind == REDDO2D_LIGHT_FREEFORM) || (kind == REDDO2D_LIGHT_MESH);
}

// The light of the point `point` found. The answer is REDDO2D_READ, or REDDO2D_UNKNOWN for a light that takes no points
static unsigned int light_point_found(Reddo2dGame *game, const char *text, unsigned int length,
                                      Reddo2dLightPoint *point)
{
    unsigned int index = 0u;
    const unsigned int answer = game_line_named(game, text, length, point->at, REDDO2D_GAME_LIGHT, &index);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    point->light = index;
    return light_pointed(game->lights[index].kind) ? REDDO2D_READ : REDDO2D_UNKNOWN;
}

// the order of two light points by the place of their light, then by the place of their line in the text
static int light_point_order(const void *left, const void *right)
{
    const Reddo2dLightPoint *const one = (const Reddo2dLightPoint *)left;
    const Reddo2dLightPoint *const other = (const Reddo2dLightPoint *)right;
    const int same = one->light == other->light;
    const int before = (one->light < other->light) || (same && (one->at < other->at));
    const int after = (one->light > other->light) || (same && (one->at > other->at));
    return before ? -1 : (after ? 1 : 0);
}

// The shape, the sprite and the cookie of the light `index` checked. A freeform light with no points takes the square
// of Unity, after the points of the lines, and one with 1 or 2 points is a refusal. The points of a mesh light are
// whole triangles, one at least. A sprite light names a sprite of an atlas, and no other light names one. A cookie
// names a sprite of an atlas, and only a spot, a freeform or a mesh light has one. The answer is REDDO2D_READ, or a
// refusal
static unsigned int light_checked(Reddo2dGame *game, unsigned int index)
{
    Reddo2dLight *const light = &game->lights[index];
    if ((light->kind == REDDO2D_LIGHT_FREEFORM) && (light->points == 0u))
    {
        // the count of the game keeps room for the square of each light
        light->point_first = game->count.light_points;
        for (unsigned int at = 0u; at < REDDO2D_LIGHT_SQUARE; at += 1u)
        {
            game->light_points[game->count.light_points] =
                (Reddo2dLightPoint){index, s_square[at][0], s_square[at][1], light->line, 0u};
            game->count.light_points += 1u;
        }
        light->points = REDDO2D_LIGHT_SQUARE;
    }
    if (light_pointed(light->kind) && (light->points < 3u))
    {
        return REDDO2D_RANGE;
    }
    if ((light->kind == REDDO2D_LIGHT_MESH) && ((light->points % 3u) != 0u))
    {
        return REDDO2D_RANGE;
    }
    const int sprited = light->sprite[0] != '\0';
    if ((light->kind == REDDO2D_LIGHT_SPRITE) != sprited)
    {
        return sprited ? REDDO2D_UNKNOWN : REDDO2D_NAME_UNKNOWN;
    }
    const unsigned int answer = game_sprite_found(game, light->sprite);
    if ((answer != REDDO2D_READ) || (light->cookie[0] == '\0'))
    {
        return answer;
    }
    const int cookied = (light->kind == REDDO2D_LIGHT_SPOT) || light_pointed(light->kind);
    return cookied ? game_sprite_found(game, light->cookie) : REDDO2D_UNKNOWN;
}

unsigned int game_lights_resolved(Reddo2dGame *game, const char *text, unsigned int length, const CellOwner *owner,
                                  unsigned int *line_out)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < game->count.light_points); at += 1u)
    {
        *line_out = game->light_points[at].line;
        answer = light_point_found(game, text, length, &game->light_points[at]);
    }
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if (statement_sorted(game->light_points, game->count.light_points, EMBED_SIZEOF(Reddo2dLightPoint),
                         light_point_order, owner) == REDDO2D_NONE)
    {
        *line_out = 0u;
        return REDDO2D_NO_CELL;
    }
    // The walk goes from the last point to the first. Thus the first point of each light is the last that it puts
    for (unsigned int at = game->count.light_points; at > 0u; at -= 1u)
    {
        Reddo2dLight *const light = &game->lights[game->light_points[at - 1u].light];
        light->point_first = at - 1u;
        light->points += 1u;
    }
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < game->count.lights); at += 1u)
    {
        *line_out = game->lights[at].line;
        answer = light_checked(game, at);
    }
    return answer;
}
