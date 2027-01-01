// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_rule.c: the runs of the rules of a world. A rule runs its action where each of its conditions holds. The rules
// of one event of an object are one run of the sorted rules, which the begin found once (world.c). A collision finds
// its run by a binary search, from the object of the instance and each of its parents. An event of the game runs once,
// or once for each instance of the object of its action. The draw of the GUI reads the conditions of a rule and the
// variables of an instance, and changes nothing
#include "memoria_operor/memoria_operor.h"
#include "world_internal.h"

// the order of the event, the object, the other object and the detail of a rule against those sought
static int rule_order(const Reddo2dRule *rule, const unsigned int *sought)
{
    const unsigned int held[4] = {rule->event, rule->object, rule->other, rule->detail};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        if (held[at] != sought[at])
        {
            return (held[at] < sought[at]) ? -1 : 1;
        }
    }
    return 0;
}

unsigned int world_rules_bound(const Reddo2dGame *game, unsigned int event, unsigned int object, unsigned int other,
                               unsigned int detail, int after)
{
    const unsigned int sought[4] = {event, object, other, detail};
    unsigned int low = 0u;
    unsigned int high = game->count.rules;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int order = rule_order(&game->rules[middle], sought);
        const int before = after ? (order <= 0) : (order < 0);
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    return low;
}

// Whether an action on the object `object` reaches the row `row`. It reaches each active instance of the object, and of
// each object that descends from it. A write of `active_self` reaches those that are not active too, as
// instance_activate_object of GameMaker does
static int rule_reaches(const Reddo2dWorld *world, const Reddo2dAction *action, unsigned int object, unsigned int row)
{
    const int writes = (action->variable == REDDO2D_VARIABLE_ACTIVE) &&
                       ((action->verb == REDDO2D_VERB_SET) || (action->verb == REDDO2D_VERB_ADD) ||
                        (action->verb == REDDO2D_VERB_MULTIPLY) || REDDO2D_VERB_WORKS(action->verb));
    const embed_u32 flags = world->flags[row];
    return (writes ? ((flags & REDDO2D_ALIVE) != 0u) : REDDO2D_ACTIVE(flags)) &&
           world_kin(world, world->object[row], object);
}

unsigned int world_first(const Reddo2dWorld *world, unsigned int object)
{
    for (unsigned int row = 0u; row < world->count; row += 1u)
    {
        if (REDDO2D_ACTIVE(world->flags[row]) && world_kin(world, world->object[row], object))
        {
            return row;
        }
    }
    return REDDO2D_NONE;
}

// The row of the source `source` of the object `object`, for the rows `self` and `other` of the event. A number has no
// row, and REDDO2D_NONE is the answer
static unsigned int rule_source_row(const Reddo2dWorld *world, unsigned int source, unsigned int object,
                                    unsigned int self, unsigned int other)
{
    return (source == REDDO2D_SOURCE_SELF)     ? self
           : (source == REDDO2D_SOURCE_OTHER)  ? other
           : (source == REDDO2D_SOURCE_OBJECT) ? world_first(world, object)
                                               : REDDO2D_NONE;
}

int world_sourced(const Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self, unsigned int other,
                  embed_i64 *value)
{
    const unsigned int source = action->source;
    if (REDDO2D_SOURCE_WIDE(source))
    {
        Reddo2dNumber number = {0};
        const int is = world_number(world, action, self, other, &number);
        *value = reddo2d_number_fixed(number);
        return is;
    }
    const unsigned int row = rule_source_row(world, source, action->source_object, self, other);
    *value = (row != REDDO2D_NONE) ? (embed_i64)world_variable(world, row, action->source_variable)
                                   : (embed_i64)action->value[0];
    return (source == REDDO2D_SOURCE_NUMBER) || (row != REDDO2D_NONE);
}

int world_referenced(const Reddo2dWorld *world, unsigned int source, unsigned int place, const Reddo2dElement *element,
                     Reddo2dNumber *number)
{
    if (source == REDDO2D_SOURCE_GLOBAL)
    {
        *number = world->global[place];
        return 1;
    }
    if (source == REDDO2D_SOURCE_LENGTH)
    {
        *number = reddo2d_number_whole((embed_i64)world->array[place].count);
        return 1;
    }
    const unsigned int item = world_element_found(world, element);
    *number = (item != REDDO2D_NONE) ? world->item[item] : reddo2d_number_whole(0);
    return item != REDDO2D_NONE;
}

unsigned int reddo2d_world_referenced(const Reddo2dWorldCfg *args)
{
    return world_referenced(args->world_read, args->source, args->place, args->element, args->value_out) ? 1u : 0u;
}

int world_number(const Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self, unsigned int other,
                 Reddo2dNumber *number)
{
    if (REDDO2D_SOURCE_WIDE(action->source))
    {
        return world_referenced(world, action->source, action->source_object, action->source_element, number);
    }
    if ((action->source == REDDO2D_SOURCE_NUMBER) && REDDO2D_TARGET_WIDE(action->target))
    {
        *number = action->wide;
        return 1;
    }
    embed_i64 value = 0;
    const int there = world_sourced(world, action, self, other, &value);
    *number = reddo2d_number_of_fixed(value);
    return there;
}

// the state of the chance of the world taken on by one, into 24 bits
static embed_u32 random_next(Reddo2dWorld *world)
{
    embed_u32 next = world->random;
    next ^= next << 13u;
    next ^= next >> 17u;
    next ^= next << 5u;
    world->random = next;
    return next >> 8u;
}

embed_u64 world_random(Reddo2dWorld *world, embed_u64 most)
{
    embed_u64 number = random_next(world);
    // a wide range takes two numbers, and thus each of its values is about as likely as each other one
    number = (most > 65536ULL) ? ((number << 24u) | random_next(world)) : number;
    return number % most;
}

// the whole number of chance of the action `action`, from the first number of its box to the second
static embed_i64 rule_chance(Reddo2dWorld *world, const Reddo2dAction *action)
{
    // the read holds the first number at the second one at most, and both fit 32 bits
    const embed_u64 most = (embed_u64)((embed_i64)action->box[1] - action->box[0]) + 1ULL;
    return (embed_i64)action->box[0] + (embed_i64)world_random(world, most);
}

// The number that the action `action` works out from the number `held` of its variable and the value `value` of its
// source, all with 16 bits of fraction. A value of 0 does not divide, and the number stays. A size keeps inside 47 bits
static embed_i64 rule_worked(Reddo2dWorld *world, const Reddo2dAction *action, embed_i64 held, embed_i64 value)
{
    switch (action->verb)
    {
    case REDDO2D_VERB_DIVIDE:
        return (value != 0) ? ((held * 65536) / value) : held;
    case REDDO2D_VERB_MODULO:
        return (value != 0) ? (held % value) : held;
    case REDDO2D_VERB_RANDOM:
        return rule_chance(world, action) * 65536;
    default: {
        // the rest of a number below 0 is below 0 too
        const embed_i64 rest = held % 65536;
        return held - ((rest < 0) ? (rest + 65536) : rest);
    }
    }
}

// The action `action` on the number of 64 bits that it names, with the number `number` of its source. An element that
// is not there takes nothing
static void rule_wide_put(Reddo2dWorld *world, const Reddo2dAction *action, Reddo2dNumber number)
{
    if (action->target == REDDO2D_TARGET_ARRAY)
    {
        world_array_put(world, action, number);
        return;
    }
    const int element = action->target == REDDO2D_TARGET_ELEMENT;
    const unsigned int place = element ? world_element_found(world, action->element) : action->object;
    if (place == REDDO2D_NONE)
    {
        return;
    }
    Reddo2dNumber *const held = element ? &world->item[place] : &world->global[place];
    switch (action->verb)
    {
    case REDDO2D_VERB_ADD:
        *held = reddo2d_number_sum(*held, number);
        break;
    case REDDO2D_VERB_MULTIPLY:
        *held = reddo2d_number_product(*held, number);
        break;
    case REDDO2D_VERB_DIVIDE:
        *held = reddo2d_number_quotient(*held, number);
        break;
    case REDDO2D_VERB_MODULO:
        *held = reddo2d_number_rest(*held, number);
        break;
    case REDDO2D_VERB_FLOOR:
        *held = reddo2d_number_floor(*held);
        break;
    case REDDO2D_VERB_RANDOM:
        *held = reddo2d_number_whole(rule_chance(world, action));
        break;
    default:
        *held = number;
        break;
    }
}

// The two values of the action `action` from their sources for the rows `self` and `other`, into `value`. The answer is
// 1, or 0 for a source with no instance
static int rule_pair(const Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self, unsigned int other,
                     embed_i32 *value)
{
    embed_i64 across = 0;
    embed_i64 down = 0;
    Reddo2dAction second = {.target = action->target,
                            .source = action->second_source,
                            .source_object = action->second_object,
                            .source_variable = action->second_variable,
                            .value = {action->value[1], 0}};
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = second.source_element, .src = action->second_element,
               .bytes = EMBED_SIZEOF(second.source_element));
    const int there =
        world_sourced(world, action, self, other, &across) && world_sourced(world, &second, self, other, &down);
    value[0] = world_kept(across);
    value[1] = world_kept(down);
    return there;
}

// The impulse of the action `action` on `self`, at the place of `other`. Each value comes from its source, and a
// source with no instance gives no impulse
static void rule_impulse_put(Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self, unsigned int other)
{
    embed_i32 value[2];
    if (rule_pair(world, action, self, other, value))
    {
        world_ragdoll_pushed(world, self, other, value[0], value[1]);
    }
}

// whether the verb `verb` of a condition holds for a value whose order against the number of the condition is `order`
static int rule_ordered(unsigned int verb, int order)
{
    return (verb == REDDO2D_VERB_BELOW)       ? (order < 0)
           : (verb == REDDO2D_VERB_ABOVE)     ? (order > 0)
           : (verb == REDDO2D_VERB_AT_LEAST)  ? (order >= 0)
           : (verb == REDDO2D_VERB_AT_MOST)   ? (order <= 0)
           : (verb == REDDO2D_VERB_NOT_EQUAL) ? (order != 0)
                                              : (order == 0);
}

// Whether the condition `condition` of a number of 64 bits or of an array holds. An element that is not there holds
// nothing
static int rule_wide_holds(const Reddo2dWorld *world, const Reddo2dAction *condition, unsigned int self,
                           unsigned int other)
{
    Reddo2dNumber sought = {0};
    if (!world_number(world, condition, self, other, &sought))
    {
        return 0;
    }
    if (condition->target == REDDO2D_TARGET_ARRAY)
    {
        return world_array_contains(world, condition->object, sought) == (condition->verb == REDDO2D_VERB_CONTAINS);
    }
    const int element = condition->target == REDDO2D_TARGET_ELEMENT;
    const unsigned int place = element ? world_element_found(world, condition->element) : condition->object;
    if (place == REDDO2D_NONE)
    {
        return 0;
    }
    const Reddo2dNumber value = element ? world->item[place]
                                : (condition->target == REDDO2D_TARGET_LENGTH)
                                    ? reddo2d_number_whole((embed_i64)world->array[place].count)
                                    : world->global[place];
    return rule_ordered(condition->verb, world_compared(world, value, sought));
}

// whether the condition `condition` holds for the rows `self` and `other`. A source with no instance holds nothing
static int rule_holds(const Reddo2dWorld *world, const Reddo2dAction *condition, unsigned int self, unsigned int other)
{
    const unsigned int target = condition->target;
    if (REDDO2D_TARGET_WIDE(target))
    {
        return rule_wide_holds(world, condition, self, other);
    }
    const int cutscene = target == REDDO2D_TARGET_CUTSCENE;
    const int number = (target == REDDO2D_TARGET_OBJECT) && (condition->variable == REDDO2D_VARIABLE_NUMBER);
    // a step of a cutscene can ask for a variable of the first instance of an object
    const int first = (target == REDDO2D_TARGET_OBJECT) && !number;
    const unsigned int row = first                             ? world_first(world, condition->object)
                             : (target == REDDO2D_TARGET_SELF) ? self
                                                               : other;
    if (!cutscene && !number && (row == REDDO2D_NONE))
    {
        return 0;
    }
    // a count of instances is below REDDO2D_INSTANCES, and one of cutscenes is less. Both are far below 32768
    const embed_i64 value = cutscene
                                ? (embed_i64)REDDO2D_FIXED((embed_i32)world_cutscene_number(world, condition->object))
                            : number ? (embed_i64)REDDO2D_FIXED((embed_i32)world->number[condition->object])
                                     : (embed_i64)world_variable(world, row, condition->variable);
    if (REDDO2D_SOURCE_WIDE(condition->source))
    {
        // a global variable compares with each of its digits
        Reddo2dNumber wide = {0};
        return world_number(world, condition, self, other, &wide) &&
               rule_ordered(condition->verb, reddo2d_number_compared(reddo2d_number_of_fixed(value), wide));
    }
    embed_i64 sought = 0;
    return world_sourced(world, condition, self, other, &sought) &&
           rule_ordered(condition->verb, (value > sought) - (value < sought));
}

// The value that the action of the rule `rule` writes from its value `number`. A sprite goes as its place, and an
// alarm goes in steps in 16.16. A time in seconds or in milliseconds goes as steps at the speed of the game
static embed_i32 rule_value(const Reddo2dWorld *world, unsigned int rule, embed_i32 number)
{
    const Reddo2dAction *const action = &world->game->rules[rule].action;
    const embed_i64 speed = (embed_i64)world->game->speed;
    const embed_i64 value = (embed_i64)number;
    const embed_i64 steps = (action->unit == REDDO2D_UNIT_S)    ? (value * speed)
                            : (action->unit == REDDO2D_UNIT_MS) ? ((value * speed) / 1000)
                                                                : value;
    const int sprite =
        (action->variable == REDDO2D_VARIABLE_SPRITE_INDEX) || (action->variable == REDDO2D_VARIABLE_MASK_INDEX);
    // a place of a sprite is a row of the table of sprites, and REDDO2D_NONE writes as no sprite. Steps past 32 bits
    // stop at the most that 32 bits hold
    return sprite ? (embed_i32)world->rule_sprite[rule] : (embed_i32)((steps > 2147483647) ? 2147483647 : steps);
}

// The action of the rule `rule` on the row `row`, with the value `number` of its source. A multiply takes the product
// in 16.16, cut to the range of 32 bits
static void rule_put(Reddo2dWorld *world, unsigned int rule, unsigned int row, embed_i32 number)
{
    const Reddo2dAction *const action = &world->game->rules[rule].action;
    if (action->verb == REDDO2D_VERB_PARENT_SET)
    {
        // the number is a row of the world, and -1 is REDDO2D_NONE
        world_tree_parented(world, row, (unsigned int)number, action->place == REDDO2D_PLACE_CHILD);
        return;
    }
    if (action->verb == REDDO2D_VERB_DESTROY)
    {
        world_gone(world, row);
        return;
    }
    if (REDDO2D_VERB_OF_WALK(action->verb))
    {
        world_walk_ordered(world, row, action);
        return;
    }
    const embed_i32 value = rule_value(world, rule, number);
    const embed_i32 held = world_variable(world, row, action->variable);
    if (REDDO2D_VERB_WORKS(action->verb))
    {
        world_variable_put(world, row, action->variable, world_kept(rule_worked(world, action, held, value)));
        return;
    }
    // A sum wraps through 32 bits without a fault, as the motion adds. A turn past 16.16 loses whole turns instead, and
    // thus the picture does not jump
    const embed_i64 sum = (embed_i64)held + (embed_i64)value;
    const int past = (sum > 2147483647LL) || (sum < -2147483648LL);
    const int unwound = past && ((action->variable == REDDO2D_VARIABLE_IMAGE_ANGLE) ||
                                 (action->variable == REDDO2D_VARIABLE_LOCAL_ANGLE));
    // the rest of whole turns is inside 360 degrees, and any other sum keeps its low 32 bits
    const embed_i32 added =
        unwound ? (embed_i32)(sum % REDDO2D_FIXED(360)) : (embed_i32)((embed_u32)held + (embed_u32)value);
    const embed_i64 product = ((embed_i64)held * (embed_i64)value) / 65536;
    const embed_i64 kept =
        (product < -2147483647LL) ? -2147483647LL : ((product > 2147483647LL) ? 2147483647LL : product);
    // the product keeps inside 32 bits
    const embed_i32 multiplied = (embed_i32)kept;
    world_variable_put(world, row, action->variable,
                       (action->verb == REDDO2D_VERB_ADD)        ? added
                       : (action->verb == REDDO2D_VERB_MULTIPLY) ? multiplied
                                                                 : value);
    const int placed = (action->verb == REDDO2D_VERB_SET) &&
                       ((action->variable == REDDO2D_VARIABLE_X) || (action->variable == REDDO2D_VARIABLE_Y));
    if (placed && (world->walks != 0u))
    {
        // a walker that a rule puts at another place does not go back to the cell of its walk
        world_walk_put(world, row);
    }
}

// The place of the action `action` into `place`, from the place of the row `self` where the action is relative. A
// relative place takes the scale of `self` and then its turn
static void rule_placed(const Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self, embed_i32 *place)
{
    if (action->place != REDDO2D_PLACE_RELATIVE)
    {
        place[0] = action->value[0];
        place[1] = action->value[1];
        return;
    }
    embed_i32 way[2] = {0, 0};
    world_way(world, self, action->value[0], action->value[1], way);
    // each sum wraps through 32 bits without a fault, as the motion adds
    place[0] = (embed_i32)((embed_u32)world->x[self] + (embed_u32)way[0]);
    place[1] = (embed_i32)((embed_u32)world->y[self] + (embed_u32)way[1]);
}

// The middle of the overlap of the masks of the rows `self` and `other` into `place`. Boxes that do not overlap give
// the middle of the gap between them
static void rule_contact(const Reddo2dWorld *world, unsigned int self, unsigned int other, embed_i32 *place)
{
    const PhysicsBox one = world_box(world, self, world->x[self], world->y[self]);
    const PhysicsBox two = world_box(world, other, world->x[other], world->y[other]);
    const embed_i32 left = (one.left > two.left) ? one.left : two.left;
    const embed_i32 right = (one.right < two.right) ? one.right : two.right;
    const embed_i32 top = (one.top > two.top) ? one.top : two.top;
    const embed_i32 bottom = (one.bottom < two.bottom) ? one.bottom : two.bottom;
    // the edges of two boxes of the room lie inside 32767 pixels, and their sum fits 64 bits
    place[0] = (embed_i32)(((embed_i64)left + (embed_i64)right) / 2);
    place[1] = (embed_i32)(((embed_i64)top + (embed_i64)bottom) / 2);
}

// The instance of the action `action` made, at the place of rule_placed, at the end of a limb of `self`, or at the
// contact of `self` and `other`. A limb that `self` does not have puts the instance at the place of `self`. The new
// instance takes the scale and the turn of `self` where its place comes from `self`.
//
// A child goes into `self` with the values of its object as its local values. A `self` that is not in the world gets no
// child
static void rule_created(Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self, unsigned int other)
{
    const int from_self = action->place != REDDO2D_PLACE_ROOM;
    const int contact = action->place == REDDO2D_PLACE_CONTACT;
    const int child = action->place == REDDO2D_PLACE_CHILD;
    if ((from_self && (self == REDDO2D_NONE)) || (contact && (other == REDDO2D_NONE)) ||
        (child && ((world->flags[self] & REDDO2D_ALIVE) == 0u)))
    {
        return;
    }
    embed_i32 place[2] = {0, 0};
    switch (action->place)
    {
    case REDDO2D_PLACE_BONE:
        place[0] = world->x[self];
        place[1] = world->y[self];
        (void)world_ragdoll_end(world, self, action->name, place);
        break;
    case REDDO2D_PLACE_CONTACT:
        rule_contact(world, self, other, place);
        break;
    default:
        rule_placed(world, action, self, place);
        break;
    }
    const unsigned int row = world_made(world, action->object, place[0], place[1]);
    if (row == REDDO2D_NONE)
    {
        return;
    }
    // a child adds the place of its object to that of `self`, and another instance that comes from `self` takes its
    // place
    const embed_i64 inside = (from_self && !child) ? 0 : (embed_i64)world->z[row];
    world_deep_put(world, row, world_kept(inside + (from_self ? world->z[self] : 0)));
    if (child)
    {
        world_tree_placed(world, row, self, 0u);
    }
    else if (from_self)
    {
        world_variable_put(world, row, REDDO2D_VARIABLE_IMAGE_XSCALE, world->image_xscale[self]);
        world_variable_put(world, row, REDDO2D_VARIABLE_IMAGE_YSCALE, world->image_yscale[self]);
        world_variable_put(world, row, REDDO2D_VARIABLE_IMAGE_ANGLE, world->image_angle[self]);
    }
    world_created_run(world, row);
}

// The speed of the layer of the action `action` of the rule `rule` set or added. An action whose layer the room does
// not hold moves nothing
static void rule_layer_put(Reddo2dWorld *world, unsigned int rule, const Reddo2dAction *action)
{
    const unsigned int layer = world->rule_layer[rule];
    if (layer == REDDO2D_NONE)
    {
        return;
    }
    embed_i32 *const speed =
        (action->variable == REDDO2D_VARIABLE_HSPEED) ? &world->layer_hspeed[layer] : &world->layer_vspeed[layer];
    // a sum wraps through 32 bits without a fault, as the motion adds
    const embed_i32 added = (embed_i32)((embed_u32)*speed + (embed_u32)action->value[0]);
    *speed = (action->verb == REDDO2D_VERB_LAYER_ADD) ? added : action->value[0];
}

// the side `side` of a view in 16.16, kept from 1 pixel to the most of a view
static embed_i32 rule_view_kept(embed_i64 side)
{
    const embed_i64 least = REDDO2D_FIXED(1);
    const embed_i64 most = REDDO2D_FIXED(REDDO2D_VIEW_MOST);
    // the kept side holds in 16.16
    return (embed_i32)((side < least) ? least : ((side > most) ? most : side));
}

// the action of the game of the rule `rule`, with `self` and `other` the rows of its event
static void rule_world_put(Reddo2dWorld *world, unsigned int rule, unsigned int self, unsigned int other)
{
    const Reddo2dAction *const action = &world->game->rules[rule].action;
    switch (action->verb)
    {
    case REDDO2D_VERB_INSTANCE_CREATE:
        rule_created(world, action, self, other);
        break;
    case REDDO2D_VERB_VIEW_FOLLOW:
        world->view_follow = action->object;
        break;
    case REDDO2D_VERB_VIEW_SET:
        world->view_follow = REDDO2D_NONE;
        world->view_x = action->value[0];
        world->view_y = action->value[1];
        break;
    case REDDO2D_VERB_VIEW_SIZE_SET:
        world->view_width = action->value[0];
        world->view_height = action->value[1];
        break;
    case REDDO2D_VERB_VIEW_SIZE_ADD:
        world->view_width = rule_view_kept((embed_i64)world->view_width + action->value[0]);
        world->view_height = rule_view_kept((embed_i64)world->view_height + action->value[1]);
        break;
    case REDDO2D_VERB_PHYSICS_APPLY_IMPULSE:
        rule_impulse_put(world, action, self, other);
        break;
    case REDDO2D_VERB_SKELETON_BONE_STATE_SET:
        if (self != REDDO2D_NONE)
        {
            embed_i32 place[2] = {0, 0};
            rule_placed(world, action, self, place);
            world_ragdoll_reach_set(world, self, action->name, place[0], place[1]);
        }
        break;
    case REDDO2D_VERB_ROOM_GOTO:
        world->room_next = (world->maps != EMBED_NULL) ? action->object : REDDO2D_NONE;
        break;
    case REDDO2D_VERB_AUDIO:
    case REDDO2D_VERB_AUDIO_PLAY_SOUND:
        // a sound past the most of one step does not play, as the sound does not move the world
        if (world->sounds_played < REDDO2D_SOUNDS_PLAYED)
        {
            const int once = action->verb == REDDO2D_VERB_AUDIO_PLAY_SOUND;
            world->sound_played[world->sounds_played] =
                (Reddo2dSoundOrder){.kind = once ? REDDO2D_AUDIO_PLAY : action->place,
                                    .deck = once ? REDDO2D_DECK_NONE : action->second_object,
                                    .sound = REDDO2D_GAME_INDEX(action->object),
                                    .volume = action->box[REDDO2D_AUDIO_VALUE_VOLUME],
                                    .pitch = action->box[REDDO2D_AUDIO_VALUE_PITCH],
                                    .balance = action->box[REDDO2D_AUDIO_VALUE_BALANCE],
                                    .steps = action->steps};
            world->sounds_played += 1u;
        }
        break;
    case REDDO2D_VERB_PICTURE: {
        embed_i32 place[2];
        if (rule_pair(world, action, self, other, place))
        {
            world_picture_put(world, rule, place);
        }
        break;
    }
    case REDDO2D_VERB_SCREEN:
        world_screen_put(&world->screen, action);
        break;
    case REDDO2D_VERB_CUTSCENE_START:
        world_cutscene_started(world, action->object, (action->second_object != REDDO2D_NONE) ? other : self);
        break;
    case REDDO2D_VERB_CUTSCENE_STOP:
        world_cutscene_stopped(world, action->object);
        break;
    case REDDO2D_VERB_LAYER_SET:
    case REDDO2D_VERB_LAYER_ADD:
        rule_layer_put(world, rule, action);
        break;
    default:
        world->ended = 1u;
        break;
    }
}

// The number that the action `action` takes from its source for the rows `self` and `other`, into `number`. The number
// of a `parent.set` is the row of the parent, and -1 for none. The answer is 1, or 0 for a source with no instance
static int rule_number(const Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self, unsigned int other,
                       embed_i64 *number)
{
    if (action->verb != REDDO2D_VERB_PARENT_SET)
    {
        return world_sourced(world, action, self, other, number);
    }
    const unsigned int up = rule_source_row(world, action->source, action->source_object, self, other);
    // a row is below REDDO2D_INSTANCES, and REDDO2D_NONE goes as -1
    *number = (embed_i64)(embed_i32)up;
    return (action->source == REDDO2D_SOURCE_NUMBER) || (up != REDDO2D_NONE);
}

// The rule `rule` run for the rows `self` and `other`: its action, where each of its conditions holds. An action of an
// object moves each instance of the object that is in the world. The answer is whether the conditions hold
static int rule_run(Reddo2dWorld *world, unsigned int rule, unsigned int self, unsigned int other)
{
    const Reddo2dRule *const held = &world->game->rules[rule];
    for (unsigned int at = 0u; at < held->conditions; at += 1u)
    {
        if (!rule_holds(world, &held->condition[at], self, other))
        {
            return 0;
        }
    }
    const unsigned int target = held->action.target;
    if (target == REDDO2D_TARGET_GAME)
    {
        rule_world_put(world, rule, self, other);
        return 1;
    }
    if (REDDO2D_TARGET_WIDE(target))
    {
        Reddo2dNumber number = {0};
        const int there = world_number(world, &held->action, self, other, &number);
        if (there)
        {
            rule_wide_put(world, &held->action, number);
        }
        return there;
    }
    // the value of the source comes once, before the action moves any instance
    embed_i64 wide = 0;
    if (!rule_number(world, &held->action, self, other, &wide))
    {
        return 0;
    }
    // a variable of an instance has 32 bits, and a global variable past them gives the nearest value
    const embed_i32 number = world_kept(wide);
    if (target != REDDO2D_TARGET_OBJECT)
    {
        const unsigned int row = (target == REDDO2D_TARGET_SELF) ? self : other;
        if (row != REDDO2D_NONE)
        {
            rule_put(world, rule, row, number);
        }
        return 1;
    }
    const unsigned int count = world->count;
    for (unsigned int row = 0u; row < count; row += 1u)
    {
        if (rule_reaches(world, &held->action, held->action.object, row))
        {
            rule_put(world, rule, row, number);
        }
    }
    return 1;
}

void world_kind_run(Reddo2dWorld *world, unsigned int row, unsigned int kind)
{
    const Reddo2dRun run = world->runs[world->object[row]][kind];
    for (unsigned int rule = run.first; rule < run.end; rule += 1u)
    {
        rule_run(world, rule, row, REDDO2D_NONE);
    }
}

void world_tile_run(Reddo2dWorld *world, unsigned int row)
{
    const Reddo2dRun run = world->runs[world->object[row]][world_kind(REDDO2D_EVENT_TILE, 0u)];
    for (unsigned int rule = run.first; rule < run.end; rule += 1u)
    {
        if (reddo2d_map_flagged(world->touched[row], world->rule_flag[rule]))
        {
            rule_run(world, rule, row, REDDO2D_NONE);
        }
    }
}

int world_pair_run(Reddo2dWorld *world, unsigned int event, unsigned int row, unsigned int other)
{
    const Reddo2dGame *const game = world->game;
    for (unsigned int one = world->object[row]; one != REDDO2D_NONE; one = game->objects[one].parent)
    {
        for (unsigned int two = world->object[other]; two != REDDO2D_NONE; two = game->objects[two].parent)
        {
            const unsigned int first = world_rules_bound(game, event, one, two, 0u, 0);
            const unsigned int end = world_rules_bound(game, event, one, two, 0u, 1);
            int held = 0;
            for (unsigned int rule = first; rule < end; rule += 1u)
            {
                held = rule_run(world, rule, row, other) || held;
            }
            if (first != end)
            {
                return held;
            }
        }
    }
    return 0;
}

int world_rule_held(const Reddo2dWorld *world, unsigned int rule, unsigned int self)
{
    const Reddo2dRule *const held = &world->game->rules[rule];
    int holds = 1;
    for (unsigned int at = 0u; holds && (at < held->conditions); at += 1u)
    {
        holds = rule_holds(world, &held->condition[at], self, REDDO2D_NONE);
    }
    return holds;
}

unsigned int reddo2d_world_held(const Reddo2dWorldCfg *args)
{
    return world_rule_held(args->world_read, args->rule, args->row) ? 1u : 0u;
}

embed_i32 reddo2d_world_value(const Reddo2dWorldCfg *args)
{
    return world_variable(args->world_read, args->row, args->variable);
}

unsigned int reddo2d_world_sourced(const Reddo2dWorldCfg *args)
{
    return world_number(args->world_read, &args->world_read->game->rules[args->rule].action, args->row, REDDO2D_NONE,
                        args->value_out)
               ? 1u
               : 0u;
}

// The rule `rule` of an event of the game run once, or once for each instance of its subject in the world
static void rule_game_run(Reddo2dWorld *world, unsigned int rule)
{
    const unsigned int subject = world->game->rules[rule].subject;
    if (subject == REDDO2D_NONE)
    {
        rule_run(world, rule, REDDO2D_NONE, REDDO2D_NONE);
        return;
    }
    const unsigned int count = world->count;
    for (unsigned int row = 0u; row < count; row += 1u)
    {
        if (rule_reaches(world, &world->game->rules[rule].action, subject, row))
        {
            rule_run(world, rule, row, REDDO2D_NONE);
        }
    }
}

int world_rule_walks(const Reddo2dWorld *world, unsigned int rule, unsigned int self)
{
    const Reddo2dRule *const held = &world->game->rules[rule];
    const Reddo2dAction *const action = &held->action;
    const int each = action->target == REDDO2D_TARGET_OBJECT;
    // a step of a cutscene of no object runs for each instance of its subject
    const unsigned int object = each ? action->object : held->subject;
    if (!each && (held->object != REDDO2D_NONE))
    {
        return (self != REDDO2D_NONE) && world_walk_busy(world, self);
    }
    int walks = 0;
    for (unsigned int row = 0u; !walks && (object != REDDO2D_NONE) && (row < world->count); row += 1u)
    {
        walks = rule_reaches(world, action, object, row) && world_walk_busy(world, row);
    }
    return walks;
}

void world_rule_run(Reddo2dWorld *world, unsigned int rule, unsigned int self)
{
    if (world->game->rules[rule].object == REDDO2D_NONE)
    {
        rule_game_run(world, rule);
        return;
    }
    rule_run(world, rule, self, REDDO2D_NONE);
}

void world_game_run(Reddo2dWorld *world, unsigned int event, const Reddo2dPads *pads)
{
    const Reddo2dGame *const game = world->game;
    // the buttons of each pad in its states, and last those of any pad
    embed_u32 buttons[GAMEPADS + 1u][3];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = buttons, .val = 0, .bytes = EMBED_SIZEOF(buttons));
    for (unsigned int pad = 0u; (pads != EMBED_NULL) && (pad < GAMEPADS); pad += 1u)
    {
        buttons[pad][REDDO2D_PRESSED] = pads->pads[pad].pressed;
        buttons[pad][REDDO2D_RELEASED] = pads->pads[pad].released;
        buttons[pad][REDDO2D_DOWN] = pads->pads[pad].down;
        buttons[GAMEPADS][REDDO2D_PRESSED] |= pads->pads[pad].pressed;
        buttons[GAMEPADS][REDDO2D_RELEASED] |= pads->pads[pad].released;
        buttons[GAMEPADS][REDDO2D_DOWN] |= pads->pads[pad].down;
    }
    const embed_u64 keys[3] = {world->key_pressed, world->key_released, world->key_down};
    const unsigned int first = world_rules_bound(game, event, REDDO2D_NONE, REDDO2D_NONE, 0u, 0);
    const unsigned int end = world_rules_bound(game, event, REDDO2D_NONE, REDDO2D_NONE, REDDO2D_NONE, 1);
    for (unsigned int rule = first; rule < end; rule += 1u)
    {
        const Reddo2dRule *const held = &game->rules[rule];
        const unsigned int key = world->rule_key[rule];
        const int keyed = (key != REDDO2D_NONE) && (((keys[held->state] >> key) & 1u) != 0u);
        const unsigned int pad = (held->pad < GAMEPADS) ? held->pad : GAMEPADS;
        const int pressed = ((buttons[pad][held->state] >> held->detail) & 1u) != 0u;
        const int runs = (event == REDDO2D_EVENT_KEY) ? keyed : ((event == REDDO2D_EVENT_PAD) ? pressed : 1);
        if (runs)
        {
            rule_game_run(world, rule);
        }
    }
}
