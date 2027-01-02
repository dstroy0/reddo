// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_asset.c: the sprites that a room of GameMaker shows on its asset layers, as objects of Tiled with a
// picture. Each sprite is a tile of one tileset, whose tiles have an image each.
//
// GameMaker puts the origin of a sprite at the place of the asset, and scales and turns it there. Tiled puts the corner
// at the bottom left of the picture at the place of the object, and turns it there. A scale below 0 is a flip.
//
// Here too is the creation order of the instances, which a map does not have
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_carry.h"
#include "map_convert_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

// the two words `left` and `right` by their bytes, and then by their lengths
static int asset_words(StatementWord left, StatementWord right)
{
    const unsigned int least = (left.length < right.length) ? left.length : right.length;
    const embed_iword order = EMBED_CALL(memor.cmp, MemoriaCfg, .src = left.text, .other = right.text, .bytes = least);
    const int apart = (order > 0) - (order < 0);
    return (apart != 0) ? apart : ((left.length > right.length) - (left.length < right.length));
}

static int asset_word_order(const void *left, const void *right)
{
    return asset_words(*(const StatementWord *)left, *(const StatementWord *)right);
}

static int asset_order_order(const void *left, const void *right)
{
    return asset_words(((const ConvertOrder *)left)->name, ((const ConvertOrder *)right)->name);
}

// The `count` records of `size` bytes at `records` in their order. 1, or 0 with no cell
static int asset_sorted(const Convert *convert, void *records, unsigned int count, embed_word size,
                        int (*order)(const void *left, const void *right))
{
    void *const scratch = g_platform_guard->temporary_buf_alloc(((embed_word)count + 1u) * size, convert->args->owner);
    if (scratch == EMBED_NULL)
    {
        return 0;
    }
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = records, .bytes = size, .scratch = scratch, .count = count,
                     .order = order);
    g_platform_guard->buf_release(scratch, convert->args->owner);
    return 1;
}

unsigned int convert_sprites_begun(Convert *convert)
{
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < convert->tree->count; at += 1u)
    {
        count += convert_room_is(convert, at, MAP_WORD_GRAPHIC) ? 1u : 0u;
    }
    if (count == 0u)
    {
        return REDDO2D_READ;
    }
    StatementWord *const words = (StatementWord *)g_platform_guard->temporary_buf_alloc(
        (embed_word)count * EMBED_SIZEOF(StatementWord), convert->args->owner);
    if (words == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    unsigned int filled = 0u;
    for (unsigned int at = 0u; at < convert->tree->count; at += 1u)
    {
        if (convert_room_is(convert, at, MAP_WORD_GRAPHIC))
        {
            words[filled] = convert_text(convert, at, MAP_WORD_IMAGE);
            filled += 1u;
        }
    }
    unsigned int answer = asset_sorted(convert, words, count, EMBED_SIZEOF(StatementWord), asset_word_order)
                              ? REDDO2D_READ
                              : REDDO2D_NO_CELL;
    // one word of each run stays
    unsigned int apart = 0u;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < count); at += 1u)
    {
        const int other = (apart == 0u) || (asset_words(words[apart - 1u], words[at]) != 0);
        words[apart] = other ? words[at] : words[apart];
        apart += other ? 1u : 0u;
    }
    if (answer == REDDO2D_READ)
    {
        convert->sprites = (ConvertSprite *)g_platform_guard->temporary_buf_alloc(
            (embed_word)apart * EMBED_SIZEOF(ConvertSprite), convert->args->owner);
        answer = (convert->sprites != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
    }
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < apart); at += 1u)
    {
        ConvertSprite *const sprite = &convert->sprites[convert->sprites_count];
        if (convert_room_sprite(convert, words[at], sprite))
        {
            sprite->word = words[at];
            convert->sprites_count += 1u;
        }
        else if (words[at].length != 0u)
        {
            convert_noted(convert, words[at], "reddo2d.note.sprite-missing");
        }
    }
    g_platform_guard->buf_release(words, convert->args->owner);
    return answer;
}

unsigned int convert_sprites_put(Convert *convert)
{
    if (convert->sprites_count == 0u)
    {
        return REDDO2D_READ;
    }
    const ConvertTileset *const last =
        (convert->tilesets_count != 0u) ? &convert->tilesets[convert->tilesets_count - 1u] : EMBED_NULL;
    const double first = (last != EMBED_NULL) ? ((double)last->first + last->uid) : 1.0;
    if ((convert->tilesets_count == MAP_CARRY_TILESETS) || ((first + convert->sprites_count) > (double)REDDO2D_MAP_GID))
    {
        return REDDO2D_TOO_LARGE;
    }
    // the comparison above holds the gid
    convert->sprites_first = (unsigned int)first;
    unsigned int width = 0u;
    unsigned int height = 0u;
    for (unsigned int at = 0u; at < convert->sprites_count; at += 1u)
    {
        width = (convert->sprites[at].width > width) ? convert->sprites[at].width : width;
        height = (convert->sprites[at].height > height) ? convert->sprites[at].height : height;
    }
    const ConvertGiven given[] = {convert_counted(MAP_WORD_FIRSTGID, first),
                                  convert_worded(MAP_WORD_NAME, MAP_WORD_SPRITES_NAME),
                                  convert_counted(MAP_WORD_TILEWIDTH, (double)width),
                                  convert_counted(MAP_WORD_TILEHEIGHT, (double)height),
                                  convert_counted(MAP_WORD_TILECOUNT, (double)convert->sprites_count),
                                  convert_counted(MAP_WORD_COLUMNS, 0.0)};
    convert_statement_put(convert, 1u, MAP_WORD_TILESET, REDDO2D_NONE, given,
                          EMBED_SIZEOF(given) / EMBED_SIZEOF(given[0]));
    convert_body_put(convert);
    for (unsigned int at = 0u; at < convert->sprites_count; at += 1u)
    {
        const ConvertSprite *const sprite = &convert->sprites[at];
        const ConvertGiven id = convert_counted(MAP_WORD_ID, (double)at);
        convert_statement_put(convert, 2u, MAP_WORD_TILE, REDDO2D_NONE, &id, 1u);
        convert_body_put(convert);
        convert_properties_begun(convert, 3u);
        convert_image_id_put(convert, sprite->word, sprite, 8u);
        if ((sprite->origin_x != 0.0) || (sprite->origin_y != 0.0))
        {
            convert_property_put(convert, 4u, MAP_WORD_ORIGIN_X, CONVERT_TYPE_FLOAT,
                                 convert_counted(MAP_WORD_VALUE, sprite->origin_x));
            convert_property_put(convert, 4u, MAP_WORD_ORIGIN_Y, CONVERT_TYPE_FLOAT,
                                 convert_counted(MAP_WORD_VALUE, sprite->origin_y));
        }
        convert_end_put(convert, 3u);
        convert_room_image_put(convert, sprite, 3u);
        convert_end_put(convert, 2u);
    }
    convert_end_put(convert, 1u);
    return REDDO2D_READ;
}

// the sprite of the name `word`, EMBED_NULL for none. The sprites are in the order of their names
static const ConvertSprite *asset_sprite(const Convert *convert, StatementWord word)
{
    unsigned int low = 0u;
    unsigned int high = convert->sprites_count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = asset_words(convert->sprites[middle].word, word) < 0;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    const int is = (low < convert->sprites_count) && (asset_words(convert->sprites[low].word, word) == 0);
    return is ? &convert->sprites[low] : EMBED_NULL;
}

// the number of the key `key` as a property, where one of the two ways back does not give its word
static void asset_kept_put(const Convert *convert, unsigned int at, unsigned int key, double whole, double saved)
{
    convert_kept_put(convert, at, 8u, key, convert_same(convert, at, key, whole, 1) ? saved : whole, 1);
}

// The asset at `at` as an object. One with a sprite of the project is its picture, and another one is a place
static void asset_put(Convert *convert, unsigned int at)
{
    const int graphic = convert_room_is(convert, at, MAP_WORD_GRAPHIC);
    MapPlace place = {.x = convert_number(convert, at, MAP_WORD_X, 0u, 0.0),
                      .y = convert_number(convert, at, MAP_WORD_Y, 0u, 0.0),
                      .across = convert_number(convert, at, MAP_WORD_SCALEX, 0u, 1.0),
                      .down = convert_number(convert, at, MAP_WORD_SCALEY, 0u, 1.0),
                      .turn = convert_number(convert, at, MAP_WORD_ROTATION, 0u, 0.0)};
    const ConvertSprite *const found =
        graphic ? asset_sprite(convert, convert_text(convert, at, MAP_WORD_IMAGE)) : EMBED_NULL;
    const int sized = (found != EMBED_NULL) && (convert_member(convert, at, MAP_WORD_SCALEX) == REDDO2D_NONE);
    if (sized)
    {
        // GameMaker 2.0 has the size of the picture and no scale
        place.across = convert_number(convert, at, MAP_WORD_W, 0u, (double)found->width) / found->width;
        place.down = convert_number(convert, at, MAP_WORD_H, 0u, (double)found->height) / found->height;
    }
    // a picture with no size does not show, and its scale goes along as a property
    const ConvertSprite *const sprite = ((place.across != 0.0) && (place.down != 0.0)) ? found : EMBED_NULL;
    MapPicture picture = {.x = place.x, .y = place.y, .turn = -place.turn};
    // the way back from the map itself, and then from one that Tiled saved with six digits
    MapPlace whole = place;
    MapPlace back = {.x = convert_six(place.x),
                     .y = convert_six(place.y),
                     .across = convert_six(place.across),
                     .down = convert_six(place.down),
                     .turn = convert_six(place.turn)};
    if (sprite != EMBED_NULL)
    {
        const MapSprite own = {(double)sprite->width, (double)sprite->height, sprite->origin_x, sprite->origin_y};
        picture = map_picture_of(&own, &place);
        // the way back after a save of Tiled
        const MapPicture saved = {.x = convert_six(picture.x),
                                  .y = convert_six(picture.y),
                                  .width = convert_six(picture.width),
                                  .height = convert_six(picture.height),
                                  .turn = convert_six(picture.turn),
                                  .across = picture.across,
                                  .down = picture.down};
        const MapPicture given = {.x = convert_digits(picture.x, 15u),
                                  .y = convert_digits(picture.y, 15u),
                                  .width = convert_digits(picture.width, 15u),
                                  .height = convert_digits(picture.height, 15u),
                                  .turn = convert_digits(picture.turn, 15u),
                                  .across = picture.across,
                                  .down = picture.down};
        back = map_picture_back(&own, &saved);
        whole = map_picture_back(&own, &given);
    }
    ConvertGiven given[8] = {convert_counted(MAP_WORD_ID, (double)convert->object),
                             convert_texted(MAP_WORD_NAME, CONVERT_TEXT, convert_text(convert, at, MAP_WORD_NAME)),
                             convert_long(MAP_WORD_X, picture.x), convert_long(MAP_WORD_Y, picture.y)};
    unsigned int count = 4u;
    convert->object += 1u;
    if (sprite != EMBED_NULL)
    {
        // the place in the table is below the count of the sprites
        const embed_u32 gid = (convert->sprites_first + (embed_u32)(sprite - convert->sprites)) |
                              (picture.across ? REDDO2D_MAP_FLIP_ACROSS : 0u) |
                              (picture.down ? REDDO2D_MAP_FLIP_DOWN : 0u);
        given[count++] = convert_counted(MAP_WORD_GID, (double)gid);
        given[count++] = convert_long(MAP_WORD_WIDTH, picture.width);
        given[count++] = convert_long(MAP_WORD_HEIGHT, picture.height);
    }
    if (picture.turn != 0.0)
    {
        given[count++] = convert_long(MAP_WORD_ROTATION, picture.turn);
    }
    convert_statement_put(convert, 2u, MAP_WORD_OBJECT, REDDO2D_NONE, given, count);
    convert_body_put(convert);
    convert_properties_begun(convert, 3u);
    if (sprite == EMBED_NULL)
    {
        convert_room_scale_put(convert, MAP_WORD_SCALEX, place.across);
        convert_room_scale_put(convert, MAP_WORD_SCALEY, place.down);
    }
    const StatementWord record = convert_first_word(convert, at);
    if ((sprite == EMBED_NULL) || !statement_word_is(record, map_word_at(MAP_WORD_GRAPHIC)))
    {
        map_carry_word_put(convert->out, 8u, MAP_WORD_ASSET, record);
    }
    const double color = convert_number(convert, at, MAP_WORD_COLOUR, 0u, 4294967295.0);
    convert_room_color_put(convert, color);
    asset_kept_put(convert, at, MAP_WORD_X, whole.x, back.x);
    asset_kept_put(convert, at, MAP_WORD_Y, whole.y, back.y);
    asset_kept_put(convert, at, MAP_WORD_ROTATION, whole.turn, back.turn);
    asset_kept_put(convert, at, MAP_WORD_SCALEX, whole.across, back.across);
    asset_kept_put(convert, at, MAP_WORD_SCALEY, whole.down, back.down);
    convert_kept_put(convert, at, 8u, MAP_WORD_COLOUR, color, 0);
    if (sized && (sprite != EMBED_NULL))
    {
        map_carry_word_put(convert->out, 8u, MAP_WORD_W, convert_text(convert, at, MAP_WORD_W));
        map_carry_word_put(convert->out, 8u, MAP_WORD_H, convert_text(convert, at, MAP_WORD_H));
    }
    (void)convert_carry_put(convert, at, 8u, (sprite != EMBED_NULL) ? MAP_WORDS_ASSET : MAP_WORDS_ASSET_BARE,
                            MAP_WORDS_TABLES);
    convert_end_put(convert, 3u);
    convert_end_put(convert, 2u);
}

void convert_assets_put(Convert *convert, unsigned int at)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = convert_member(convert, at, MAP_WORD_ASSETS);
    for (unsigned int each = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
         (list != REDDO2D_NONE) && (each < nodes[list].next); each = nodes[each].next)
    {
        asset_put(convert, each);
    }
}

// The node after the one at `at` in the walk over the instances of the map. A layer that goes along whole has no
// instance there
static unsigned int asset_step(const Convert *convert, unsigned int at)
{
    const JsonNode *const node = &convert->tree->nodes[at];
    const int layer = (node->record != EMBED_NULL) && (node->fits == 0u) &&
                      EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = node->record->other,
                                 .other = map_word_at(MAP_WORD_LAYERS), .cap = REDDO2D_RULE_BYTES);
    return (layer && convert_plain(convert, at)) ? node->next : (at + 1u);
}

unsigned int convert_orders_begun(Convert *convert)
{
    const JsonNode *const nodes = convert->tree->nodes;
    unsigned int count = 0u;
    unsigned int instances = 0u;
    for (unsigned int at = 0u; at < convert->tree->count; at = asset_step(convert, at))
    {
        count += convert_room_is(convert, at, MAP_WORD_ORDER) ? 1u : 0u;
        instances += convert_room_is(convert, at, MAP_WORD_OBJECT) ? 1u : 0u;
    }
    if (!convert->carried || (count == 0u))
    {
        // a room with instances and no order is not in the public projects, and its file has an empty list
        convert->unordered = convert->carried && (instances != 0u);
        return REDDO2D_READ;
    }
    convert->orders = (ConvertOrder *)g_platform_guard->temporary_buf_alloc(
        (embed_word)count * EMBED_SIZEOF(ConvertOrder), convert->args->owner);
    if (convert->orders == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the order that the way back gives to a room with no order of its own is that of the layers
    unsigned int instance = 0u;
    int plain = count == instances;
    for (unsigned int at = 0u; at < convert->tree->count; at = asset_step(convert, at))
    {
        if (!convert_room_is(convert, at, MAP_WORD_ORDER))
        {
            continue;
        }
        const StatementWord name = convert_text(convert, at, MAP_WORD_NAME);
        const StatementWord path = convert_text(convert, at, MAP_WORD_PATH);
        while ((instance < convert->tree->count) && !convert_room_is(convert, instance, MAP_WORD_OBJECT))
        {
            instance = asset_step(convert, instance);
        }
        plain = plain && (instance < convert->tree->count) &&
                (asset_words(convert_text(convert, instance, MAP_WORD_NAME), name) == 0) &&
                !convert_given(convert, path);
        instance += 1u;
        convert->orders[convert->orders_count] = (ConvertOrder){name, convert->orders_count + 1u, at, 0u};
        convert->orders_count += 1u;
    }
    if (plain)
    {
        convert->orders_count = 0u;
        return REDDO2D_READ;
    }
    if (!asset_sorted(convert, convert->orders, count, EMBED_SIZEOF(ConvertOrder), asset_order_order))
    {
        return REDDO2D_NO_CELL;
    }
    for (unsigned int at = 0u; at < convert->tree->count; at = asset_step(convert, at))
    {
        ConvertOrder *const order = ((nodes[at].record != EMBED_NULL) && convert_room_is(convert, at, MAP_WORD_OBJECT))
                                        ? convert_order(convert, convert_text(convert, at, MAP_WORD_NAME))
                                        : EMBED_NULL;
        if (order != EMBED_NULL)
        {
            order->found = 1u;
        }
    }
    return REDDO2D_READ;
}

ConvertOrder *convert_order(const Convert *convert, StatementWord name)
{
    unsigned int low = 0u;
    unsigned int high = convert->orders_count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = asset_words(convert->orders[middle].name, name) < 0;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    const int is = (low < convert->orders_count) && (asset_words(convert->orders[low].name, name) == 0);
    return is ? &convert->orders[low] : EMBED_NULL;
}

void convert_assets_ended(Convert *convert)
{
    if (convert->sprites != EMBED_NULL)
    {
        g_platform_guard->buf_release(convert->sprites, convert->args->owner);
    }
    if (convert->orders != EMBED_NULL)
    {
        g_platform_guard->buf_release(convert->orders, convert->args->owner);
    }
}
