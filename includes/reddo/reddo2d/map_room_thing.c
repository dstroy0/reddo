// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_room_thing.c: the objects of a group of Tiled as the instances and the assets of a room of GameMaker. An object
// with a type is an instance. One with a tile that has its own image is an asset with that sprite, and the arithmetic
// of its place is that of map_convert_asset.c
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_room_internal.h"
#include "memoria_operor/memoria_operor.h"

// the kinds of an object in a room
#define THING_NONE 0u
#define THING_INSTANCE 1u
#define THING_ASSET 2u

// the properties of an object that go out by their own calls
static const char *const s_own_keys[] = {MAP_CARRY_ASSET,
                                         MAP_CARRY_LINE,
                                         MAP_CARRY_ORDER,
                                         MAP_CARRY_ORDER_PATH,
                                         MAP_CARRY_OBJECT,
                                         MAP_CARRY_OBJECT_TYPE,
                                         "x",
                                         "y",
                                         "rotation",
                                         "scalex",
                                         "scaley",
                                         "colour",
                                         "w",
                                         "h",
                                         EMBED_NULL};

// The image of the tile `gid`, EMBED_NULL for a tile with none. The images are in the order of their gids
static const RoomImage *thing_image(const Room *room, double gid)
{
    if ((gid < 1.0) || (gid > 4294967295.0))
    {
        return EMBED_NULL;
    }
    // the comparison above holds the gid
    const unsigned int bare = (embed_u32)gid & REDDO2D_MAP_GID;
    unsigned int low = 0u;
    unsigned int high = room->images_count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = room->images[middle].gid < bare;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    return ((low < room->images_count) && (room->images[low].gid == bare)) ? &room->images[low] : EMBED_NULL;
}

static StatementWord thing_type(const RoomStatement *statement)
{
    const StatementWord type = room_value(statement, "type");
    return (type.length != 0u) ? type : room_value(statement, "class");
}

// what the object `statement` is in a room, one of THING_NONE to THING_ASSET
static unsigned int thing_kind(const Room *room, const RoomStatement *statement, unsigned int properties)
{
    const StatementWord asset = room_carried(room, properties, MAP_CARRY_ASSET);
    if (asset.text != EMBED_NULL)
    {
        return statement_word_is(map_carry_kind(asset), "object") ? THING_INSTANCE : THING_ASSET;
    }
    if (thing_type(statement).length != 0u)
    {
        return THING_INSTANCE;
    }
    return (thing_image(room, room_number(statement, "gid", 0.0)) != EMBED_NULL) ? THING_ASSET : THING_NONE;
}

// whether no thing before has the name `name`, which then goes into the names
static int thing_named(Room *room, StatementWord name)
{
    int own = name.length != 0u;
    for (unsigned int at = 0u; own && (at < room->named); at += 1u)
    {
        own =
            !((room->names[at].length == name.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = room->names[at].text,
                                                                     .other = name.text, .bytes = name.length) == 0));
    }
    if (own)
    {
        room->names[room->named] = name;
        room->named += 1u;
    }
    return own;
}

// The number of the property `name` among those at `from`, `other` for none. With `color` its value is a color
static double thing_property(const Room *room, unsigned int from, const char *name, int color, double other)
{
    RoomStatement inside;
    double number = other;
    unsigned int next = from;
    while (next < room->args->length)
    {
        if ((room_statement(room, next, &inside) != REDDO2D_READ) || room_is(&inside, "end"))
        {
            break;
        }
        next = inside.next;
        if (room_is(&inside, "property") && statement_word_is(room_value(&inside, "name"), name))
        {
            number = color ? room_color(room_value(&inside, "value"), other) : room_number(&inside, "value", other);
        }
    }
    return number;
}

static double thing_size(double number)
{
    return (number < 0.0) ? -number : number;
}

// the instance or the asset `statement` as its line, with its body
static unsigned int thing_put(Room *room, const RoomStatement *statement, unsigned int properties, unsigned int kind)
{
    const RoomImage *const image =
        (kind == THING_ASSET) ? thing_image(room, room_number(statement, "gid", 0.0)) : EMBED_NULL;
    const StatementWord asset = room_carried(room, properties, MAP_CARRY_ASSET);
    const StatementWord name = room_value(statement, "name");
    MapPlace place = {.x = room->shift_x + room_number(statement, "x", 0.0),
                      .y = room->shift_y + room_number(statement, "y", 0.0),
                      .across = thing_property(room, properties, "scalex", 0, 1.0),
                      .down = thing_property(room, properties, "scaley", 0, 1.0),
                      .turn = -room_number(statement, "rotation", 0.0)};
    double far = thing_size(place.x) + thing_size(place.y);
    if (image != EMBED_NULL)
    {
        // the read of the gid is below 32 bits
        const embed_u32 gid = (embed_u32)room_number(statement, "gid", 0.0);
        const MapPicture picture = {.x = place.x,
                                    .y = place.y,
                                    .width = room_number(statement, "width", image->sprite.width),
                                    .height = room_number(statement, "height", image->sprite.height),
                                    .turn = -place.turn,
                                    .across = (gid & REDDO2D_MAP_FLIP_ACROSS) != 0u,
                                    .down = (gid & REDDO2D_MAP_FLIP_DOWN) != 0u};
        place = map_picture_back(&image->sprite, &picture);
        far += picture.width + picture.height;
    }
    if (room_carried(room, properties, MAP_CARRY_LINE).text != EMBED_NULL)
    {
        static const StatementWord s_words[] = {{"object", 6u}, {"graphic", 7u}};
        const RoomSeen seen = {name, &place, far, 1};
        return room_plain_put(room, (asset.text != EMBED_NULL) ? asset : s_words[(kind == THING_INSTANCE) ? 0u : 1u],
                              properties, &seen);
    }
    mmgr_line_put(room->out, "    ");
    if (asset.text != EMBED_NULL)
    {
        map_carry_back(room->out, asset);
    }
    else
    {
        mmgr_line_put(room->out, (kind == THING_INSTANCE) ? "object" : "graphic");
    }
    mmgr_line_put(room->out, " name ");
    if (thing_named(room, name))
    {
        room_text_put(room, name);
    }
    else
    {
        // an id of Tiled is a count from 1
        mmgr_line_put(room->out, (kind == THING_INSTANCE) ? "inst_" : "graphic_");
        mmgr_line_hex(room->out, (embed_u32)room_number(statement, "id", 0.0), 8u);
    }
    const StatementWord type = thing_type(statement);
    if ((kind == THING_INSTANCE) && (type.length != 0u))
    {
        // the id of a room of GameMaker 2.0 goes with the type that it came with
        const StatementWord own = room_carried(room, properties, MAP_CARRY_OBJECT_TYPE);
        const int same =
            (own.text != EMBED_NULL) && (own.length == type.length) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text, .other = type.text, .bytes = own.length) == 0);
        mmgr_line_put(room->out, " object ");
        room_text_put(room, same ? room_carried(room, properties, MAP_CARRY_OBJECT) : type);
    }
    if (image != EMBED_NULL)
    {
        mmgr_line_put(room->out, " image ");
        room_text_put(room, image->name);
    }
    if ((place.turn != 0.0) || (room_carried(room, properties, "rotation").text != EMBED_NULL))
    {
        room_kept_put(room, properties, "rotation", place.turn, 360.0, 1);
    }
    room_kept_put(room, properties, "x", place.x, far, 1);
    room_kept_put(room, properties, "y", place.y, far, 1);
    if (room->old && (image != EMBED_NULL))
    {
        room_kept_put(room, properties, "w", place.across * image->sprite.width, far, 1);
        room_kept_put(room, properties, "h", place.down * image->sprite.height, far, 1);
    }
    else
    {
        // a scale of 1 has only its word where the room has another one for it
        if ((place.across != 1.0) || (room_carried(room, properties, "scalex").text != EMBED_NULL))
        {
            room_kept_put(room, properties, "scalex", place.across, 1.0 + thing_size(place.across), 1);
        }
        if ((place.down != 1.0) || (room_carried(room, properties, "scaley").text != EMBED_NULL))
        {
            room_kept_put(room, properties, "scaley", place.down, 1.0 + thing_size(place.down), 1);
        }
    }
    const double color = thing_property(room, properties, "colour", 1, 4294967295.0);
    if ((color != 4294967295.0) || (room_carried(room, properties, "colour").text != EMBED_NULL))
    {
        room_kept_put(room, properties, "colour", color, 0.0, 0);
    }
    room_words_put(room, properties, s_own_keys,
                   "a room has this property in the object of the instance, and it stays out");
    const int body = room_body_put(room, properties, 0) != 0u;
    mmgr_line_put(room->out, body ? " :\n" : "\n");
    (void)room_body_put(room, properties, 1);
    mmgr_line_put(room->out, body ? "    end\n" : "");
    return REDDO2D_READ;
}

// the instance `statement` into the creation order, after those with a number where it has none
static void thing_ordered(Room *room, const RoomStatement *statement, unsigned int properties)
{
    const StatementWord name = room_value(statement, "name");
    const double place = room_carried_number(room, properties, MAP_CARRY_ORDER, 0.0);
    const int own = (place >= 1.0) && (place <= 2147483647.0);
    const int named = thing_named(room, name);
    const StatementWord none = {"", 0u};
    // the comparison above holds the place, and an id of Tiled is a count from 1
    room->orders[room->orders_count] = (RoomOrder){.place = own ? (unsigned int)place : 0x80000000u,
                                                   .each = room->orders_count,
                                                   .id = (unsigned int)room_number(statement, "id", 0.0),
                                                   .name = named ? name : none,
                                                   .path = room_carried(room, properties, MAP_CARRY_ORDER_PATH),
                                                   .line = none};
    room->orders_count += 1u;
}

// The objects of the group `statement` that are of the kind `kind`: their count. With `write` they go out, and with
// `order` they go into the creation order
static unsigned int things_walked(Room *room, const RoomStatement *statement, unsigned int kind, int write, int order,
                                  unsigned int *count)
{
    RoomStatement inside;
    unsigned int answer = REDDO2D_READ;
    unsigned int depth = statement->body ? 1u : 0u;
    unsigned int next = statement->next;
    *count = 0u;
    while ((depth != 0u) && (answer == REDDO2D_READ) && (next < room->args->length))
    {
        answer = room_statement(room, next, &inside);
        next = inside.next;
        depth = depth + (inside.body ? 1u : 0u) - (room_is(&inside, "end") ? 1u : 0u);
        if ((answer != REDDO2D_READ) || !room_is(&inside, "object"))
        {
            continue;
        }
        const unsigned int properties = room_properties(room, &inside);
        if (thing_kind(room, &inside, properties) != kind)
        {
            continue;
        }
        *count += 1u;
        if (order)
        {
            thing_ordered(room, &inside, properties);
        }
        else if (write && (kind == THING_NONE))
        {
            room_noted(room, inside.at, "an object with no type stays out, as an instance has an object");
        }
        else if (write)
        {
            answer = thing_put(room, &inside, properties, kind);
        }
    }
    return answer;
}

static unsigned int things_group_put(Room *room, const RoomStatement *statement, int order)
{
    static const char *const s_group_keys[] = {MAP_CARRY_LAYER, MAP_CARRY_DEPTH, "x", "y", EMBED_NULL};
    static const StatementWord s_part = {"Sprites", 7u};
    const StatementWord none = {"", 0u};
    const unsigned int properties = room_properties(room, statement);
    const StatementWord own = room_carried(room, properties, MAP_CARRY_LAYER);
    unsigned int instances = 0u;
    unsigned int assets = 0u;
    unsigned int others = 0u;
    if (order)
    {
        return things_walked(room, statement, THING_INSTANCE, 0, 1, &instances);
    }
    unsigned int answer = things_walked(room, statement, THING_INSTANCE, 0, 0, &instances);
    answer = (answer == REDDO2D_READ) ? things_walked(room, statement, THING_ASSET, 0, 0, &assets) : answer;
    answer = (answer == REDDO2D_READ) ? things_walked(room, statement, THING_NONE, 1, 0, &others) : answer;
    // a layer in its own words is whole in its properties
    const int natural = (own.text != EMBED_NULL) && (room_carried(room, properties, MAP_CARRY_LINE).text == EMBED_NULL);
    const int asset_layer = natural && statement_word_is(map_carry_kind(own), "assetlayer");
    const int instance_layer = natural && statement_word_is(map_carry_kind(own), "objectgroup");
    if ((answer == REDDO2D_READ) && (own.text != EMBED_NULL) && !asset_layer && !instance_layer)
    {
        if (room_carried(room, properties, MAP_CARRY_LINE).text != EMBED_NULL)
        {
            const RoomSeen seen = {room_value(statement, "name"), EMBED_NULL, 0.0,
                                   !statement_word_is(room_value(statement, "visible"), "0")};
            return room_plain_put(room, own, properties, &seen);
        }
        // a layer that Tiled does not have is whole in its properties
        room_layer_begun(room, statement, EMBED_NULL, none);
        room_layer_words_put(room, statement, s_group_keys);
        mmgr_line_put(room->out, (room_body_put(room, properties, 0) != 0u) ? "  end\n" : "");
        return answer;
    }
    // the assets are above the instances, as a layer of a room has one kind
    if ((answer == REDDO2D_READ) && ((assets != 0u) || asset_layer))
    {
        room_layer_begun(room, statement, asset_layer ? EMBED_NULL : "assetlayer",
                         ((instances != 0u) || instance_layer) ? s_part : none);
        room_words_put(room, asset_layer ? properties : REDDO2D_NONE, s_group_keys, EMBED_NULL);
        mmgr_line_put(room->out, " :\n");
        (void)room_body_put(room, asset_layer ? properties : REDDO2D_NONE, 1);
        answer = things_walked(room, statement, THING_ASSET, 1, 0, &assets);
        mmgr_line_put(room->out, "  end\n");
    }
    if ((answer == REDDO2D_READ) && ((instances != 0u) || instance_layer || ((assets == 0u) && !asset_layer)))
    {
        room_layer_begun(room, statement, instance_layer ? EMBED_NULL : "objectgroup", none);
        room_words_put(room, instance_layer ? properties : REDDO2D_NONE, s_group_keys, EMBED_NULL);
        mmgr_line_put(room->out, statement->body ? " :\n" : "\n");
        (void)room_body_put(room, instance_layer ? properties : REDDO2D_NONE, 1);
        answer = things_walked(room, statement, THING_INSTANCE, 1, 0, &instances);
        mmgr_line_put(room->out, statement->body ? "  end\n" : "");
    }
    return answer;
}

unsigned int room_group_put(Room *room, const RoomStatement *statement, int order)
{
    // the offset of the layer goes into the places of its objects
    const double shift_x = room_number(statement, "offsetx", 0.0);
    const double shift_y = room_number(statement, "offsety", 0.0);
    room->shift_x += shift_x;
    room->shift_y += shift_y;
    const unsigned int answer = things_group_put(room, statement, order);
    room->shift_x -= shift_x;
    room->shift_y -= shift_y;
    return answer;
}
