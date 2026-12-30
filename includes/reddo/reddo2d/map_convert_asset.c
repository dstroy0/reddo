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

// The keys of an asset that an object of Tiled has. GameMaker 2.0 has the size of the picture there
static const char *const s_asset_keys[] = {"name",   "image",  "x", "y", "rotation", "scalex",
                                           "scaley", "colour", "w", "h", EMBED_NULL};
// the same for an asset with no picture here, whose sprite goes along as a property
static const char *const s_bare_keys[] = {"name", "x", "y", "rotation", "scalex", "scaley", "colour", EMBED_NULL};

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
        count += convert_room_is(convert, at, "graphic") ? 1u : 0u;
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
        if (convert_room_is(convert, at, "graphic"))
        {
            words[filled] = convert_text(convert, at, "image");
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
            convert_noted(convert, words[at], "a sprite that is not in the project has no picture");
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
    if ((convert->tilesets_count == REDDO2D_MAP_TILESETS) ||
        ((first + convert->sprites_count) > (double)REDDO2D_MAP_GID))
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
    mmgr_line_put(convert->out, "  tileset");
    convert_number_put(convert, "firstgid", first);
    mmgr_line_put(convert->out, " name Sprites");
    convert_number_put(convert, "tilewidth", (double)width);
    convert_number_put(convert, "tileheight", (double)height);
    convert_number_put(convert, "tilecount", (double)convert->sprites_count);
    mmgr_line_put(convert->out, " columns 0 :\n");
    for (unsigned int at = 0u; at < convert->sprites_count; at += 1u)
    {
        const ConvertSprite *const sprite = &convert->sprites[at];
        mmgr_line_put(convert->out, "    tile");
        convert_number_put(convert, "id", (double)at);
        mmgr_line_put(convert->out, " :\n      properties :\n");
        convert_image_id_put(convert, sprite->word, sprite, 8u);
        if ((sprite->origin_x != 0.0) || (sprite->origin_y != 0.0))
        {
            mmgr_line_put(convert->out, "        property name " MAP_ORIGIN_X " type float");
            convert_number_put(convert, "value", sprite->origin_x);
            mmgr_line_put(convert->out, "\n        property name " MAP_ORIGIN_Y " type float");
            convert_number_put(convert, "value", sprite->origin_y);
            mmgr_line_ch(convert->out, '\n');
        }
        mmgr_line_put(convert->out, "      end\n");
        convert_room_image_put(convert, sprite, "      ");
        mmgr_line_put(convert->out, "    end\n");
    }
    mmgr_line_put(convert->out, "  end\n");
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

// a number with all its digits, as the way back takes the place of the asset from it
static void asset_number_put(const Convert *convert, const char *key, double number)
{
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_put(convert->out, key);
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_general(convert->out, number, 15u, 0u, EMBED_FALSE);
}

// The asset at `at` as an object. One with a sprite of the project is its picture, and another one is a place
static void asset_put(Convert *convert, unsigned int at)
{
    const int graphic = convert_room_is(convert, at, "graphic");
    MapPlace place = {.x = convert_number(convert, at, "x", 0u, 0.0),
                      .y = convert_number(convert, at, "y", 0u, 0.0),
                      .across = convert_number(convert, at, "scalex", 0u, 1.0),
                      .down = convert_number(convert, at, "scaley", 0u, 1.0),
                      .turn = convert_number(convert, at, "rotation", 0u, 0.0)};
    const ConvertSprite *const found = graphic ? asset_sprite(convert, convert_text(convert, at, "image")) : EMBED_NULL;
    const int sized = (found != EMBED_NULL) && (convert_member(convert, at, "scalex") == REDDO2D_NONE);
    if (sized)
    {
        // GameMaker 2.0 has the size of the picture and no scale
        place.across = convert_number(convert, at, "w", 0u, (double)found->width) / found->width;
        place.down = convert_number(convert, at, "h", 0u, (double)found->height) / found->height;
    }
    // a picture with no size does not show, and its scale goes along as a property
    const ConvertSprite *const sprite = ((place.across != 0.0) && (place.down != 0.0)) ? found : EMBED_NULL;
    MapPicture picture = {.x = place.x, .y = place.y, .turn = -place.turn};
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
        back = map_picture_back(&own, &saved);
    }
    mmgr_line_put(convert->out, "    object");
    convert_number_put(convert, "id", (double)convert->object);
    convert->object += 1u;
    convert_text_put(convert, "name", convert_text(convert, at, "name"));
    if (sprite != EMBED_NULL)
    {
        // the place in the table is below the count of the sprites
        const embed_u32 gid = (convert->sprites_first + (embed_u32)(sprite - convert->sprites)) |
                              (picture.across ? REDDO2D_MAP_FLIP_ACROSS : 0u) |
                              (picture.down ? REDDO2D_MAP_FLIP_DOWN : 0u);
        mmgr_line_put(convert->out, " gid ");
        mmgr_line_decimal(convert->out, gid, 1u);
    }
    asset_number_put(convert, "x", picture.x);
    asset_number_put(convert, "y", picture.y);
    if (sprite != EMBED_NULL)
    {
        asset_number_put(convert, "width", picture.width);
        asset_number_put(convert, "height", picture.height);
    }
    if (picture.turn != 0.0)
    {
        asset_number_put(convert, "rotation", picture.turn);
    }
    mmgr_line_put(convert->out, " :\n      properties :\n");
    if (sprite == EMBED_NULL)
    {
        convert_room_scale_put(convert, "scalex", place.across);
        convert_room_scale_put(convert, "scaley", place.down);
    }
    const StatementWord record = convert_first_word(convert, at);
    if ((sprite == EMBED_NULL) || !statement_word_is(record, "graphic"))
    {
        map_carry_word_put(convert->out, 8u, MAP_CARRY_ASSET, record);
    }
    const double color = convert_number(convert, at, "colour", 0u, 4294967295.0);
    if (color != 4294967295.0)
    {
        mmgr_line_put(convert->out, "        property name colour type color");
        convert_room_color_put(convert, "value", color, 1);
        mmgr_line_ch(convert->out, '\n');
    }
    convert_kept_put(convert, at, 8u, "x", back.x, 1);
    convert_kept_put(convert, at, 8u, "y", back.y, 1);
    convert_kept_put(convert, at, 8u, "rotation", back.turn, 1);
    convert_kept_put(convert, at, 8u, "scalex", back.across, 1);
    convert_kept_put(convert, at, 8u, "scaley", back.down, 1);
    convert_kept_put(convert, at, 8u, "colour", color, 0);
    if (sized && (sprite != EMBED_NULL))
    {
        map_carry_word_put(convert->out, 8u, "w", convert_text(convert, at, "w"));
        map_carry_word_put(convert->out, 8u, "h", convert_text(convert, at, "h"));
    }
    (void)convert_carry_put(convert, at, 8u, (sprite != EMBED_NULL) ? s_asset_keys : s_bare_keys, EMBED_NULL);
    mmgr_line_put(convert->out, "      end\n    end\n");
}

void convert_assets_put(Convert *convert, unsigned int at)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = convert_member(convert, at, "assets");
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
                      EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = node->record->other, .other = "layers",
                                 .cap = REDDO2D_RULE_BYTES);
    return (layer && convert_plain(convert, at)) ? node->next : (at + 1u);
}

unsigned int convert_orders_begun(Convert *convert)
{
    const JsonNode *const nodes = convert->tree->nodes;
    unsigned int count = 0u;
    unsigned int instances = 0u;
    for (unsigned int at = 0u; at < convert->tree->count; at = asset_step(convert, at))
    {
        count += convert_room_is(convert, at, "order") ? 1u : 0u;
        instances += convert_room_is(convert, at, "object") ? 1u : 0u;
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
        if (!convert_room_is(convert, at, "order"))
        {
            continue;
        }
        const StatementWord name = convert_text(convert, at, "name");
        const StatementWord path = convert_text(convert, at, "path");
        while ((instance < convert->tree->count) && !convert_room_is(convert, instance, "object"))
        {
            instance = asset_step(convert, instance);
        }
        plain = plain && (instance < convert->tree->count) &&
                (asset_words(convert_text(convert, instance, "name"), name) == 0) && !convert_given(convert, path);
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
        ConvertOrder *const order = ((nodes[at].record != EMBED_NULL) && convert_room_is(convert, at, "object"))
                                        ? convert_order(convert, convert_text(convert, at, "name"))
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
