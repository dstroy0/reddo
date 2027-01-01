// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_statement.c: the statements of the top of a game, and the names that they give found after the sort of the
// names. The walk reads the head, the atlases, the maps, the sounds and the objects. It keeps the place of the line of
// each variable, each instance and each tilemap. After the sort, each of those lines reads again for the name that it
// gives
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"

unsigned int game_whole(StatementWord word, double low, double high, unsigned int *value)
{
    double number = 0.0;
    const unsigned int answer = statement_number(word, &number);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if ((number < low) || (number > high) || (number != arith_floor(number)))
    {
        return REDDO2D_RANGE;
    }
    // a whole number from `low` to `high` lies inside 32 bits
    *value = (unsigned int)number;
    return REDDO2D_READ;
}

unsigned int game_placed_whole(unsigned int statement, unsigned int place, StatementWord word, unsigned int *value)
{
    const StatementLimit *const limit = &game_record(statement)->placed_limits[place];
    return game_whole(word, limit->least, limit->most, value);
}

// An atlas or a map: its name and its path into the next record of `files`. The answer is REDDO2D_READ, or a refusal
static unsigned int game_file_read(const GameRead *read, const StatementWord *words, unsigned int count,
                                   Reddo2dGameFile *files, unsigned int *files_count, unsigned int room)
{
    if (count != 3u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (*files_count == room)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dGameFile *const file = &files[*files_count];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = file, .val = 0, .bytes = EMBED_SIZEOF(*file));
    if ((statement_name_set(file->name, words[1]) != REDDO2D_READ) || (words[2].length >= REDDO2D_PATH_BYTES))
    {
        return REDDO2D_TEXT_LONG;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = file->path, .src = words[2].text, .bytes = words[2].length);
    file->volume = REDDO2D_FIXED(1);
    file->line = read->line;
    *files_count += 1u;
    return REDDO2D_READ;
}

// A sound: its name, its path, and `volume` with the volume that each play of it goes by. The answer is REDDO2D_READ,
// or a refusal
static unsigned int game_sound_file_read(const GameRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dGame *const game = read->game;
    const int valued = (count == 5u) && game_word_is(words[3], GAME_WORDS_OPTION, GAME_OPTION_VOLUME);
    const unsigned int place = game->count.sounds;
    const unsigned int answer =
        game_file_read(read, words, valued ? 3u : count, game->sounds, &game->count.sounds, game->room.sounds);
    if ((answer != REDDO2D_READ) || !valued)
    {
        return answer;
    }
    double number = 0.0;
    const unsigned int valid = statement_number(words[4], &number);
    if (valid != REDDO2D_READ)
    {
        return valid;
    }
    return ((number >= 0.0) && (number <= 1.0)) ? statement_fixed(number, &game->sounds[place].volume) : REDDO2D_RANGE;
}

// An atlas: its name, its path, and `skin` with the skin that a skeleton bakes in. The answer is REDDO2D_READ, or a
// refusal
static unsigned int game_atlas_read(const GameRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dGame *const game = read->game;
    const embed_bool skinned = (count == 5u) && game_word_is(words[3], GAME_WORDS_OPTION, GAME_OPTION_SKIN);
    const unsigned int place = game->count.atlases;
    const unsigned int answer =
        game_file_read(read, words, skinned ? 3u : count, game->atlases, &game->count.atlases, game->room.atlases);
    return ((answer == REDDO2D_READ) && skinned) ? statement_name_set(game->atlases[place].skin, words[4]) : answer;
}

// The font of the texts of the game: the path of its `.pen` file and its size in pixels. The answer is REDDO2D_READ,
// or a refusal
static unsigned int game_font_read(const GameRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dGame *const game = read->game;
    if (count != 3u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (game->font_line != 0u)
    {
        return REDDO2D_TWICE;
    }
    if (words[1].length >= REDDO2D_PATH_BYTES)
    {
        return REDDO2D_TEXT_LONG;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = game->font, .src = words[1].text, .bytes = words[1].length);
    game->font_line = read->line;
    return game_placed_whole(GAME_STATEMENT_FONT, 1u, words[2], &game->font_size);
}

// The `number` of each value of an object put into `value`, in 16.16. The tint keeps its bits, as a color of 6 hex
// digits is below 2 to the power 24. The answer is REDDO2D_READ, or REDDO2D_RANGE for a number past 16.16
static unsigned int game_object_values(const double *number, embed_i32 *value)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < REDDO2D_OBJECT_VALUES); at += 1u)
    {
        answer = (at != REDDO2D_OBJECT_IMAGE_BLEND) ? statement_fixed(number[at], &value[at]) : REDDO2D_READ;
    }
    value[REDDO2D_OBJECT_IMAGE_BLEND] = (embed_i32)number[REDDO2D_OBJECT_IMAGE_BLEND];
    return answer;
}

// An object: its chain and its keys, and `at`, the place of its line in the text. The answer is REDDO2D_READ, or a
// refusal
static unsigned int game_object_read(const GameRead *read, const StatementWord *words, unsigned int count,
                                     unsigned int at)
{
    Reddo2dGame *const game = read->game;
    if (game->count.objects == game->room.objects)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dObject *const object = &game->objects[game->count.objects];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = object, .val = 0, .bytes = EMBED_SIZEOF(*object));
    unsigned int answer = statement_named(words, count, object->name);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // the first link of the chain must not be a word of the game
    const char *const dot =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = words[1].text, .cap = words[1].length, .byte = '.');
    // the dot, where found, lies inside the word
    const StatementWord first = {words[1].text,
                                 (dot != EMBED_NULL) ? (unsigned int)(dot - words[1].text) : words[1].length};
    unsigned int kept = 0u;
    if (statement_code(first, game_words(GAME_WORDS_KEPT), &kept) == REDDO2D_READ)
    {
        return REDDO2D_UNKNOWN;
    }
    const RulesRecord *const ruled = game_record(GAME_STATEMENT_OBJECT);
    double number[REDDO2D_OBJECT_VALUES];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = number, .src = ruled->defaults, .bytes = EMBED_SIZEOF(number));
    unsigned int text[2u * GAME_OBJECT_TEXTS] = {0u};
    StatementRecord record = statement_record(ruled->keys, ruled->count, number, object->given);
    record.text = text;
    record.limits = ruled->limits;
    answer = statement_keys_read(read->text, game_words(0u), words + 2u, count - 2u, &record);
    char *const names[3] = {object->sprite, object->mask, object->light};
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < 3u); at += 1u)
    {
        char *const name = names[at];
        answer = (text[(2u * at) + 1u] == 0u)
                     ? REDDO2D_READ
                     : statement_name_set(name, (StatementWord){read->text + text[2u * at], text[(2u * at) + 1u]});
    }
    answer = ((answer == REDDO2D_READ) && (text[7] != 0u))
                 ? game_layers_read((StatementWord){read->text + text[6], text[7]}, &object->caster_layers)
                 : answer;
    answer = ((answer == REDDO2D_READ) && (text[9] != 0u))
                 ? game_rendering_read((StatementWord){read->text + text[8], text[9]}, &object->rendering)
                 : answer;
    answer = ((answer == REDDO2D_READ) && (text[11] != 0u))
                 ? statement_name_set(object->skin, (StatementWord){read->text + text[10], text[11]})
                 : answer;
    answer = (answer == REDDO2D_READ) ? game_object_values(number, object->value) : answer;
    object->lamp = REDDO2D_NONE;
    object->parent = REDDO2D_NONE;
    object->line = read->line;
    object->at = at;
    game->count.objects += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
}

// A variable: its value, and the place of its line. After the sort of the names, the read reads that line again for
// its object. The answer is REDDO2D_READ, or a refusal
static unsigned int game_variable_read(const GameRead *read, const StatementWord *words, unsigned int count,
                                       unsigned int at)
{
    Reddo2dGame *const game = read->game;
    if (count != 4u)
    {
        return REDDO2D_WORD_COUNT;
    }
    double number = 0.0;
    unsigned int answer = statement_number(words[3], &number);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if (game->count.variables == game->room.variables)
    {
        return REDDO2D_TABLE_FULL;
    }
    if (game_variable_kept(words[2]) != REDDO2D_NONE)
    {
        return REDDO2D_UNKNOWN;
    }
    Reddo2dVariable *const variable = &game->variables[game->count.variables];
    answer = statement_name_set(variable->name, words[2]);
    answer = (answer == REDDO2D_READ) ? statement_fixed(number, &variable->value) : answer;
    variable->object = REDDO2D_NONE;
    variable->line = read->line;
    variable->at = at;
    game->count.variables += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
}

// The number of the head statement `statement` of one number into `value` in 16.16. The ruleset has its limits. A value
// that is not 0 comes from a line before it. The answer is REDDO2D_READ, REDDO2D_WORD_COUNT, REDDO2D_NUMBER,
// REDDO2D_RANGE or REDDO2D_TWICE
static unsigned int game_scale_read(const StatementWord *words, unsigned int count, unsigned int statement,
                                    embed_i32 *value)
{
    if (count != 2u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (*value != 0)
    {
        return REDDO2D_TWICE;
    }
    const StatementLimit *const limit = game_record(statement)->placed_limits;
    double number = 0.0;
    unsigned int answer = statement_number(words[1], &number);
    answer = ((answer == REDDO2D_READ) && ((number < limit->least) || (number > limit->most))) ? REDDO2D_RANGE : answer;
    return (answer == REDDO2D_READ) ? statement_fixed(number, value) : answer;
}

// The place of the head statement `head` kept, on the line of `read` at `at`, where `answer` is REDDO2D_READ. The
// answer is `answer`
static unsigned int game_head_kept(const GameRead *read, unsigned int head, unsigned int at, unsigned int answer)
{
    if (answer == REDDO2D_READ)
    {
        read->game->head[head] = (Reddo2dHeadPlace){.line = read->line, .at = at};
    }
    return answer;
}

// The word of the head statement `head` as its code in `table`, into `code`, from the line of `read` at `at`. The
// answer is REDDO2D_READ, or REDDO2D_WORD_COUNT for a line that has not one word. It is REDDO2D_UNKNOWN for a word that
// the table does not hold, or REDDO2D_TWICE where a line before it gives the statement
static unsigned int game_word_read(const GameRead *read, unsigned int head, unsigned int at, const StatementWord *words,
                                   unsigned int count, const StatementWords *table, unsigned int *code)
{
    if (count != 2u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (read->game->head[head].line != 0u)
    {
        return REDDO2D_TWICE;
    }
    return game_head_kept(read, head, at, statement_code(words[1], table, code));
}

unsigned int game_statement_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at)
{
    Reddo2dGame *const game = read->game;
    unsigned int statement = 0u;
    (void)statement_code(words[0], game_statements(), &statement);
    if (statement == GAME_STATEMENT_GAME)
    {
        if (read->headed)
        {
            return REDDO2D_TWICE;
        }
        read->headed = 1;
        return game_head_kept(read, REDDO2D_HEAD_GAME, at,
                              (count == 2u) ? statement_name_set(game->name, words[1]) : REDDO2D_WORD_COUNT);
    }
    if (!read->headed)
    {
        return REDDO2D_NO_HEAD;
    }
    switch (statement)
    {
    case GAME_STATEMENT_VIEW: {
        unsigned int answer = (count == 3u) ? game_placed_whole(GAME_STATEMENT_VIEW, 0u, words[1], &game->view_width)
                                            : REDDO2D_WORD_COUNT;
        return (answer == REDDO2D_READ) ? game_placed_whole(GAME_STATEMENT_VIEW, 1u, words[2], &game->view_height)
                                        : answer;
    }
    case GAME_STATEMENT_SPEED:
        return (count == 2u) ? game_placed_whole(GAME_STATEMENT_SPEED, 0u, words[1], &game->speed) : REDDO2D_WORD_COUNT;
    case GAME_STATEMENT_ATLAS:
        return game_atlas_read(read, words, count);
    case GAME_STATEMENT_MAP:
        return game_file_read(read, words, count, game->maps, &game->count.maps, game->room.maps);
    case GAME_STATEMENT_SOUND:
        return game_sound_file_read(read, words, count);
    case GAME_STATEMENT_OBJECT:
        return game_object_read(read, words, count, at);
    case GAME_STATEMENT_INSTANCE:
        return game_instance_read(read, words, count, at);
    case GAME_STATEMENT_FONT:
        return game_font_read(read, words, count);
    case GAME_STATEMENT_LIGHT:
        return game_light_read(read, words, count, at);
    case GAME_STATEMENT_LIGHT_POINT:
        return game_light_point_read(read, words, count, at);
    case GAME_STATEMENT_BLEND_STYLE:
        return game_style_read(read, words, count, at);
    case GAME_STATEMENT_CASTER_POINT:
        return game_caster_point_read(read, words, count, at);
    case GAME_STATEMENT_TILEMAP:
        return game_tilemap_read(read, words, count, at);
    case GAME_STATEMENT_GLOBAL:
        return game_global_read(read, words, count);
    case GAME_STATEMENT_ARRAY:
        return game_array_read(read, words, count);
    case GAME_STATEMENT_STRUCT:
        return game_struct_kept(read, count, at);
    case GAME_STATEMENT_CUTSCENE:
        return game_cutscene_read(read, words, count);
    case GAME_STATEMENT_DIALOG:
        return game_dialog_look_read(read, words, count);
    case GAME_STATEMENT_HDR_SCALE:
        return game_head_kept(read, REDDO2D_HEAD_HDR, at, game_scale_read(words, count, statement, &game->hdr_scale));
    case GAME_STATEMENT_LIGHT_SCALE:
        return game_head_kept(read, REDDO2D_HEAD_LIGHT_SCALE, at,
                              game_scale_read(words, count, statement, &game->light_scale));
    case GAME_STATEMENT_CROP:
        return game_word_read(read, REDDO2D_HEAD_CROP, at, words, count, game_words(GAME_WORDS_CROP),
                              &game->crop_frame);
    case GAME_STATEMENT_SNAPPING:
        return game_word_read(read, REDDO2D_HEAD_SNAPPING, at, words, count, game_words(GAME_WORDS_SNAPPING),
                              &game->grid_snapping);
    case GAME_STATEMENT_FILTER:
        return game_word_read(read, REDDO2D_HEAD_FILTER, at, words, count, game_words(GAME_WORDS_FILTER),
                              &game->filter_mode);
    default:
        return game_variable_read(read, words, count, at);
    }
}

// The record of the kind `kind` that the word names, into `index`. The answer is REDDO2D_READ, or REDDO2D_NAME_UNKNOWN
static unsigned int game_kind_named(const Reddo2dGame *game, StatementWord word, unsigned int kind, unsigned int *index)
{
    char name[REDDO2D_CHAIN_BYTES];
    if (statement_name_set(name, word) != REDDO2D_READ)
    {
        return REDDO2D_TEXT_LONG;
    }
    const unsigned int place = EMBED_CALL(reddo2d_chain.found, Reddo2dChainCfg, .names = game->names,
                                          .names_count = game->count.names, .name = name);
    if ((place == REDDO2D_NONE) || (REDDO2D_GAME_KIND(place) != kind))
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    *index = REDDO2D_GAME_INDEX(place);
    return REDDO2D_READ;
}

unsigned int game_line_named(const Reddo2dGame *game, const char *text, unsigned int length, unsigned int at,
                             unsigned int kind, unsigned int *index)
{
    const StatementLine line = statement_line(text, length, at);
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    // the walk read the line whole, and it splits as it split there
    (void)statement_words_split(line.text, line.length, words, &count);
    return game_kind_named(game, words[1], kind, index);
}

unsigned int game_sprite_found(const Reddo2dGame *game, const char *sprite)
{
    const unsigned int place = EMBED_CALL(reddo2d_chain.parent, Reddo2dChainCfg, .names = game->names,
                                          .names_count = game->count.names, .name = sprite);
    return ((sprite[0] == '\0') || ((place != REDDO2D_NONE) && (REDDO2D_GAME_KIND(place) == REDDO2D_GAME_ATLAS)))
               ? REDDO2D_READ
               : REDDO2D_NAME_UNKNOWN;
}

// The parent of the object `at`, the values, the caster layers and the points that it takes from its parent, and the
// place of its light. The answer is REDDO2D_READ, or REDDO2D_NAME_UNKNOWN for an object before its parent, a sprite of
// no atlas, or a light of no name
static unsigned int game_object_parented(Reddo2dGame *game, unsigned int at)
{
    Reddo2dObject *const object = &game->objects[at];
    if ((game_sprite_found(game, object->sprite) != REDDO2D_READ) ||
        (game_sprite_found(game, object->mask) != REDDO2D_READ))
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    const unsigned int place = EMBED_CALL(reddo2d_chain.parent, Reddo2dChainCfg, .names = game->names,
                                          .names_count = game->count.names, .name = object->name);
    const int parented = (place != REDDO2D_NONE) && (REDDO2D_GAME_KIND(place) == REDDO2D_GAME_OBJECT);
    if (parented && (REDDO2D_GAME_INDEX(place) > at))
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    object->parent = parented ? REDDO2D_GAME_INDEX(place) : REDDO2D_NONE;
    embed_i32 plain[REDDO2D_OBJECT_VALUES];
    // each default of the ruleset is inside 16.16
    (void)game_object_values(game_record(GAME_STATEMENT_OBJECT)->defaults, plain);
    const embed_i32 *const from = parented ? game->objects[object->parent].value : plain;
    for (unsigned int value = 0u; value < REDDO2D_OBJECT_VALUES; value += 1u)
    {
        object->value[value] = game_given(object, value) ? object->value[value] : from[value];
    }
    game_caster_parented(object, parented ? &game->objects[object->parent] : EMBED_NULL);
    // an object that names no rendering layers takes those of its parent, or else the Default layer
    const unsigned int inherited = parented ? game->objects[object->parent].rendering : REDDO2D_RENDERING_DEFAULT;
    object->rendering = (object->rendering != 0u) ? object->rendering : inherited;
    if (parented)
    {
        const Reddo2dObject *const parent = &game->objects[object->parent];
        const char *const sprite = (object->sprite[0] == '\0') ? parent->sprite : object->sprite;
        const char *const mask_name = (object->mask[0] == '\0') ? parent->mask : object->mask;
        const char *const light = (object->light[0] == '\0') ? parent->light : object->light;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = object->sprite, .src = sprite, .bytes = REDDO2D_CHAIN_BYTES);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = object->mask, .src = mask_name, .bytes = REDDO2D_CHAIN_BYTES);
        const char *const skin = (object->skin[0] == '\0') ? parent->skin : object->skin;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = object->light, .src = light, .bytes = REDDO2D_CHAIN_BYTES);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = object->skin, .src = skin, .bytes = REDDO2D_CHAIN_BYTES);
        object->variables = parent->variables;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = object->variable, .src = parent->variable,
                   .bytes = EMBED_SIZEOF(object->variable));
    }
    if (object->light[0] == '\0')
    {
        return REDDO2D_READ;
    }
    // a name is shorter than REDDO2D_CHAIN_BYTES, and its length lies inside 32 bits
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = object->light, .cap = REDDO2D_CHAIN_BYTES);
    return game_kind_named(game, (StatementWord){object->light, length}, REDDO2D_GAME_LIGHT, &object->lamp);
}

// the order of two variables by the place of their object
static int game_variable_order(const void *left, const void *right)
{
    const unsigned int one = ((const Reddo2dVariable *)left)->object;
    const unsigned int other = ((const Reddo2dVariable *)right)->object;
    return (one < other) ? -1 : ((one > other) ? 1 : 0);
}

// The first variable of the object `object` among the sorted variables, by a binary search
static unsigned int game_variables_first(const Reddo2dGame *game, unsigned int object)
{
    unsigned int low = 0u;
    unsigned int high = game->count.variables;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = game->variables[middle].object < object;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    return low;
}

// The variables of the object `at`, after those that it takes from its parent. A variable of the name of one of its
// parent takes its place. The answer is REDDO2D_READ, REDDO2D_TWICE, or REDDO2D_TABLE_FULL at `line_out`
static unsigned int game_object_variables(Reddo2dGame *game, unsigned int at, unsigned int *line_out)
{
    Reddo2dObject *const object = &game->objects[at];
    const unsigned int inherited = object->variables;
    for (unsigned int each = game_variables_first(game, at);
         (each < game->count.variables) && (game->variables[each].object == at); each += 1u)
    {
        const Reddo2dVariable *const variable = &game->variables[each];
        unsigned int found = object->variables;
        for (unsigned int slot = 0u; slot < object->variables; slot += 1u)
        {
            const int same = EMBED_CALL(memor.cmp, MemoriaCfg, .src = game->variables[object->variable[slot]].name,
                                        .other = variable->name, .bytes = REDDO2D_CHAIN_BYTES) == 0;
            found = same ? slot : found;
        }
        *line_out = variable->line;
        if ((found < object->variables) && (found >= inherited))
        {
            return REDDO2D_TWICE;
        }
        if ((found == object->variables) && (object->variables == REDDO2D_VARIABLES))
        {
            return REDDO2D_TABLE_FULL;
        }
        object->variable[found] = each;
        object->variables += (found == object->variables) ? 1u : 0u;
    }
    return REDDO2D_READ;
}

// The variable of the object `at` for each key of its light that names one. The object has the variable, or the world
// keeps it. The answer is REDDO2D_READ, or REDDO2D_NAME_UNKNOWN at the line of the object
static unsigned int game_object_bound(Reddo2dGame *game, unsigned int at, unsigned int *line_out)
{
    Reddo2dObject *const object = &game->objects[at];
    *line_out = object->line;
    if (object->lamp == REDDO2D_NONE)
    {
        return REDDO2D_READ;
    }
    const Reddo2dLight *const light = &game->lights[object->lamp];
    unsigned int answer = REDDO2D_READ;
    for (unsigned int bind = 0u; (answer == REDDO2D_READ) && (bind < light->binds); bind += 1u)
    {
        answer = game_variable_found(game, at, light->bound[bind], &object->light_variable[bind]);
    }
    return answer;
}

unsigned int game_objects_resolved(Reddo2dGame *game, const char *text, unsigned int length, const CellOwner *owner,
                                   unsigned int *line_out)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < game->count.variables); at += 1u)
    {
        answer = game_line_named(game, text, length, game->variables[at].at, REDDO2D_GAME_OBJECT,
                                 &game->variables[at].object);
        *line_out = game->variables[at].line;
    }
    answer = (answer == REDDO2D_READ) ? game_instances_found(game, text, length, owner, line_out) : answer;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if (statement_sorted(game->variables, game->count.variables, EMBED_SIZEOF(Reddo2dVariable), game_variable_order,
                         owner) == REDDO2D_NONE)
    {
        *line_out = 0u;
        return REDDO2D_NO_CELL;
    }
    answer = game_caster_points_resolved(game, text, length, owner, line_out);
    answer = (answer == REDDO2D_READ) ? game_tilemaps_resolved(game, text, length, line_out) : answer;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < game->count.objects); at += 1u)
    {
        *line_out = game->objects[at].line;
        answer = game_object_parented(game, at);
        answer = (answer == REDDO2D_READ) ? game_object_variables(game, at, line_out) : answer;
        answer = (answer == REDDO2D_READ) ? game_object_bound(game, at, line_out) : answer;
    }
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    game_instances_filled(game);
    return game_casters_checked(game, line_out);
}
