// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_actor.c: the database of a project as the arrays of a game. Each record of a file is a struct, and the
// ruleset has its line. This file works out what is no member of a record. That is the experience of each level of a
// class, and the places of the traits, the effects and the lessons. These three are groups of keys with their values
#include "base/arith/arith.h"
#include "rpgmaker_event.h"
#include "rpgmaker_rule.h"

// the levels of a class at most, with the level 0, which has no parameters
#define ACTOR_LEVELS 100u
// the numbers of the curve of the experience
#define ACTOR_CURVE 4u
// the places where an actor wears a thing are at this many times its number, plus the place
#define ACTOR_GEAR 100u

// the members of a record that are a group, in the order of RPG_TRAITS, RPG_EFFECTS and RPG_LESSONS
static const char *const s_groups[RPG_RANGES] = {"traits", "effects", "learnings"};

// the number of the word `word`, or 0 for none
static double word_number(StatementWord word)
{
    double number = 0.0;
    return ((word.length != 0u) && (statement_number(word, &number) == REDDO2D_READ)) ? number : 0.0;
}

// The numbers of the list at the node `list` into `numbers`, `room` at most, with 0 for each that the list leaves out.
// A list of numbers alone is one node with their text, and each other list has a node for each
static void list_numbers(const RpgEvents *events, unsigned int list, double *numbers, unsigned int room)
{
    const JsonNode *const held = (list != REDDO2D_NONE) ? &events->tree->nodes[list] : EMBED_NULL;
    unsigned int byte = 0u;
    unsigned int node = list + 1u;
    for (unsigned int at = 0u; at < room; at += 1u)
    {
        StatementWord word = {"", 0u};
        if ((held != EMBED_NULL) && (held->kind == JSON_NUMBERS))
        {
            word = json_number_next(held->text, &byte);
        }
        else if ((held != EMBED_NULL) && (held->kind == JSON_LIST) && (node < held->next))
        {
            word = events->tree->nodes[node].text;
            node = events->tree->nodes[node].next;
        }
        numbers[at] = word_number(word);
    }
}

// The experience that the level `level` needs by the curve `curve`. It is expForLevel of the script of MZ, which takes
// the steps in this order
static double level_experience(const double *curve, double level)
{
    const double rise = curve[0] * arith_pow(level - 1.0, 0.9 + (curve[2] / 250.0)) * level * (level + 1.0);
    const double flat = ((level * level) / 50.0) / curve[3];
    const double whole = (rise / (6.0 + flat)) + ((level - 1.0) * curve[1]);
    return arith_floor(whole + 0.5);
}

// the levels of the class `number` at the node `node`
static void levels_put(RpgEvents *events, unsigned int node, unsigned int number)
{
    double params[RPG_PARAMS][ACTOR_LEVELS];
    double curve[ACTOR_CURVE];
    const unsigned int lists = rpg_node(events, node, "params");
    const unsigned int end = (lists != REDDO2D_NONE) ? events->tree->nodes[lists].next : 0u;
    unsigned int list = lists + 1u;
    for (unsigned int param = 0u; param < RPG_PARAMS; param += 1u)
    {
        const int there = (lists != REDDO2D_NONE) && (list < end);
        list_numbers(events, there ? list : REDDO2D_NONE, params[param], ACTOR_LEVELS);
        list = there ? events->tree->nodes[list].next : list;
    }
    list_numbers(events, rpg_node(events, node, "expParams"), curve, ACTOR_CURVE);
    for (unsigned int level = 1u; level < ACTOR_LEVELS; level += 1u)
    {
        for (unsigned int param = 0u; param < RPG_PARAMS; param += 1u)
        {
            events->level[param] = params[param][level];
        }
        events->place = (number * ACTOR_LEVELS) + level;
        events->experience = level_experience(curve, (double)level);
        (void)rpg_record_put(events, "level", EMBED_NULL);
    }
}

// the array of the group `group`, which comes once in a game
static void head_put(RpgEvents *events, unsigned int group)
{
    Reddo2dRpgmakerUsed *const used = events->args->used;
    if (((used->heads >> group) & 1u) == 0u)
    {
        used->heads |= 1u << group;
        (void)rpg_record_put(events, "head", s_groups[group]);
    }
}

// The keys of the group `group` of the record at the node `node`, each after the last one of the game. `name` and `at`
// are the record of the ruleset for one of them. Their places go into the ranges of the walk
static void group_put(RpgEvents *events, unsigned int node, unsigned int group, const char *name, const char *at)
{
    Reddo2dRpgmakerUsed *const used = events->args->used;
    const unsigned int list = rpg_node(events, node, s_groups[group]);
    const int listed = (list != REDDO2D_NONE) && (events->tree->nodes[list].kind == JSON_LIST);
    const unsigned int end = listed ? events->tree->nodes[list].next : 0u;
    events->first[group] = used->keys[group];
    for (unsigned int each = listed ? (list + 1u) : end; each < end; each = events->tree->nodes[each].next)
    {
        events->params = each;
        events->place = used->keys[group];
        (void)rpg_record_put(events, name, at);
        used->keys[group] += 1u;
    }
    events->past[group] = used->keys[group];
    events->params = node;
}

// The next record of the list of a file after the node `node`, where 0 is the list itself. A number with no record is a
// `null`. The answer is REDDO2D_NONE past the last one
static unsigned int record_next(const RpgEvents *events, unsigned int node)
{
    const JsonTree *const tree = events->tree;
    if ((tree->count == 0u) || (tree->nodes[0].kind != JSON_LIST))
    {
        return REDDO2D_NONE;
    }
    unsigned int next = (node == 0u) ? 1u : tree->nodes[node].next;
    while ((next < tree->nodes[0].next) && (tree->nodes[next].kind != JSON_OBJECT))
    {
        next = tree->nodes[next].next;
    }
    return (next < tree->nodes[0].next) ? next : REDDO2D_NONE;
}

// the number of the record at the node `node` below `most`, or 0 for one out of its bounds, which is a refusal
static unsigned int record_number(RpgEvents *events, unsigned int node, unsigned int most)
{
    const int number = rpg_value_whole(events, node, "id", 0);
    const int fits = (number > 0) && (number < (int)most);
    events->answer = fits ? events->answer : REDDO2D_TABLE_FULL;
    return fits ? (unsigned int)number : 0u;
}

unsigned int reddo2d_rpgmaker_classes_converted(const Reddo2dRpgmakerEventCfg *args)
{
    RpgEvents events;
    RpgWalk walk;
    const unsigned int answer = rpg_events_begun(args, &events, &walk);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    args->used->classes = 1u;
    (void)rpg_record_put(&events, "classes", EMBED_NULL);
    head_put(&events, RPG_TRAITS);
    for (unsigned int node = record_next(&events, 0u); (node != REDDO2D_NONE) && (events.answer == REDDO2D_READ);
         node = record_next(&events, node))
    {
        const unsigned int number = record_number(&events, node, REDDO2D_RPGMAKER_ACTORS);
        if (number != 0u)
        {
            args->used->classes = (number >= args->used->classes) ? (number + 1u) : args->used->classes;
            levels_put(&events, node, number);
            group_put(&events, node, RPG_LESSONS, "lesson", EMBED_NULL);
            group_put(&events, node, RPG_TRAITS, "key", s_groups[RPG_TRAITS]);
            (void)rpg_record_put(&events, "class", EMBED_NULL);
        }
    }
    return rpg_events_ended(&events, &walk);
}

// the experience of the actor `number` at the node `node` in each class, and what it wears at the start
static void actor_places_put(RpgEvents *events, unsigned int node, unsigned int number)
{
    const Reddo2dRpgmakerEventCfg *const args = events->args;
    const unsigned int slots = (args->slots != 0u) ? args->slots : REDDO2D_RPGMAKER_SLOTS;
    for (unsigned int kind = 1u; kind < args->used->classes; kind += 1u)
    {
        events->place = (number * args->used->classes) + kind;
        (void)rpg_record_put(events, "actor_exp", EMBED_NULL);
    }
    double worn[ACTOR_GEAR];
    list_numbers(events, rpg_node(events, node, "equips"), worn, ACTOR_GEAR);
    for (unsigned int slot = 1u; (slot <= slots) && (slot < ACTOR_GEAR); slot += 1u)
    {
        events->place = (number * ACTOR_GEAR) + slot;
        // the number of a thing is far below the bound of an int
        events->gear = (int)worn[slot - 1u];
        (void)rpg_record_put(events, "actor_gear", EMBED_NULL);
    }
}

unsigned int reddo2d_rpgmaker_actors_converted(const Reddo2dRpgmakerEventCfg *args)
{
    RpgEvents events;
    RpgWalk walk;
    const unsigned int answer = rpg_events_begun(args, &events, &walk);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    (void)rpg_record_put(&events, "actors", EMBED_NULL);
    for (unsigned int node = record_next(&events, 0u); (node != REDDO2D_NONE) && (events.answer == REDDO2D_READ);
         node = record_next(&events, node))
    {
        const unsigned int number = record_number(&events, node, REDDO2D_RPGMAKER_ACTORS);
        if (number != 0u)
        {
            group_put(&events, node, RPG_TRAITS, "key", s_groups[RPG_TRAITS]);
            (void)rpg_record_put(&events, "actor", EMBED_NULL);
            actor_places_put(&events, node, number);
        }
    }
    // the cutscenes that change an actor are the parts of the ruleset from 1 on
    for (unsigned int part = 1u; rpg_number_put(&events, "part", part); part += 1u)
    {
    }
    return rpg_events_ended(&events, &walk);
}

unsigned int reddo2d_rpgmaker_things_converted(const Reddo2dRpgmakerEventCfg *args)
{
    RpgEvents events;
    RpgWalk walk;
    const unsigned int answer = rpg_events_begun(args, &events, &walk);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    (void)rpg_record_put(&events, "things", args->name);
    head_put(&events, RPG_TRAITS);
    head_put(&events, RPG_EFFECTS);
    for (unsigned int node = record_next(&events, 0u); (node != REDDO2D_NONE) && (events.answer == REDDO2D_READ);
         node = record_next(&events, node))
    {
        if (record_number(&events, node, REDDO2D_RPGMAKER_NUMBERS) != 0u)
        {
            // a record has the groups of its file, and no key of the other one
            group_put(&events, node, RPG_TRAITS, "key", s_groups[RPG_TRAITS]);
            group_put(&events, node, RPG_EFFECTS, "key", s_groups[RPG_EFFECTS]);
            (void)rpg_record_put(&events, "thing", args->name);
        }
    }
    return rpg_events_ended(&events, &walk);
}
