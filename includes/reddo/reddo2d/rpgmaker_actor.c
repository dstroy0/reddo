// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_actor.c: the actors and the classes of a project as the arrays of a game. Each actor is a struct, and each
// level of a class is one too. The ruleset has the lines of an actor, and the cutscenes that change one. This file
// works out what is a table in the project: the levels of a class with their experience, and what a class learns
#include "base/arith/arith.h"
#include "number.h"
#include "rpgmaker_event.h"
#include "rpgmaker_rule.h"

// the levels of a class at most, with the level 0, which has no parameters
#define ACTOR_LEVELS 100u
#define ACTOR_PARAMS 8u
// the numbers of the curve of the experience
#define ACTOR_CURVE 4u

// the names of the parameters in a game, in the order of the project
static const char *const s_params[ACTOR_PARAMS] = {"mhp", "mmp", "atk", "def", "mat", "mdf", "agi", "luk"};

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

// a name and a whole number, with a blank before each
static void pair_put(VerbaLinea *out, const char *name, double number)
{
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, name);
    mmgr_line_ch(out, ' ');
    reddo2d_number_put(out, reddo2d_number_of(number));
}

// the levels of the class `number` at the node `node`
static void levels_put(RpgEvents *events, unsigned int node, unsigned int number)
{
    double params[ACTOR_PARAMS][ACTOR_LEVELS];
    double curve[ACTOR_CURVE];
    const unsigned int lists = rpg_node(events, node, "params");
    const unsigned int end = (lists != REDDO2D_NONE) ? events->tree->nodes[lists].next : 0u;
    unsigned int list = lists + 1u;
    for (unsigned int param = 0u; param < ACTOR_PARAMS; param += 1u)
    {
        const int there = (lists != REDDO2D_NONE) && (list < end);
        list_numbers(events, there ? list : REDDO2D_NONE, params[param], ACTOR_LEVELS);
        list = there ? events->tree->nodes[list].next : list;
    }
    list_numbers(events, rpg_node(events, node, "expParams"), curve, ACTOR_CURVE);
    for (unsigned int level = 1u; level < ACTOR_LEVELS; level += 1u)
    {
        mmgr_line_put(events->out, "struct class_levels ");
        mmgr_line_decimal(events->out, (number * ACTOR_LEVELS) + level, 1u);
        for (unsigned int param = 0u; param < ACTOR_PARAMS; param += 1u)
        {
            pair_put(events->out, s_params[param], params[param][level]);
        }
        pair_put(events->out, "exp", level_experience(curve, (double)level));
        mmgr_line_ch(events->out, '\n');
    }
}

// The skills that the class `number` at the node `node` learns, from the place `first` among those of each class. The
// answer is the place after them
static unsigned int lessons_put(RpgEvents *events, unsigned int node, unsigned int number, unsigned int first)
{
    const unsigned int list = rpg_node(events, node, "learnings");
    const unsigned int end = (list != REDDO2D_NONE) ? events->tree->nodes[list].next : 0u;
    unsigned int place = first;
    for (unsigned int lesson = (list != REDDO2D_NONE) ? (list + 1u) : end; lesson < end;
         lesson = events->tree->nodes[lesson].next)
    {
        mmgr_line_put(events->out, "struct lessons ");
        mmgr_line_decimal(events->out, place, 1u);
        pair_put(events->out, "level", (double)rpg_value_whole(events, lesson, "level", 0));
        pair_put(events->out, "skill", (double)rpg_value_whole(events, lesson, "skillId", 0));
        mmgr_line_ch(events->out, '\n');
        place += 1u;
    }
    mmgr_line_put(events->out, "struct classes ");
    mmgr_line_decimal(events->out, number, 1u);
    pair_put(events->out, "first", (double)first);
    pair_put(events->out, "past", (double)place);
    mmgr_line_ch(events->out, '\n');
    return place;
}

// a note for each trait of the actor or the class at the node `node`, by the record of its code
static void traits_noted(RpgEvents *events, unsigned int node)
{
    const unsigned int list = rpg_node(events, node, "traits");
    const unsigned int end = (list != REDDO2D_NONE) ? events->tree->nodes[list].next : 0u;
    for (unsigned int trait = (list != REDDO2D_NONE) ? (list + 1u) : end; trait < end;
         trait = events->tree->nodes[trait].next)
    {
        const int code = rpg_value_whole(events, trait, "code", 0);
        events->params = trait;
        if ((code < 0) || !rpg_number_put(events, "trait", (unsigned int)code))
        {
            static const char said[] = "no_rule_of_the_ruleset";
            rpg_event_noted(events, (StatementWord){said, (unsigned int)EMBED_SIZEOF(said) - 1u});
        }
    }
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

// The number of the record at the node `node`, or 0 for one out of its bounds, which is a refusal
static unsigned int record_number(RpgEvents *events, unsigned int node)
{
    const int number = rpg_value_whole(events, node, "id", 0);
    const int fits = (number > 0) && (number < (int)REDDO2D_RPGMAKER_ACTORS);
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
    unsigned int lessons = 0u;
    args->used->classes = 1u;
    (void)rpg_record_put(&events, "classes", EMBED_NULL);
    for (unsigned int node = record_next(&events, 0u); (node != REDDO2D_NONE) && (events.answer == REDDO2D_READ);
         node = record_next(&events, node))
    {
        const unsigned int number = record_number(&events, node);
        if (number != 0u)
        {
            args->used->classes = (number >= args->used->classes) ? (number + 1u) : args->used->classes;
            levels_put(&events, node, number);
            lessons = lessons_put(&events, node, number, lessons);
            traits_noted(&events, node);
        }
    }
    return rpg_events_ended(&events, &walk);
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
        const unsigned int number = record_number(&events, node);
        events.params = node;
        if (number != 0u)
        {
            (void)rpg_record_put(&events, "actor", EMBED_NULL);
            for (unsigned int kind = 1u; kind < args->used->classes; kind += 1u)
            {
                // an actor has the experience of each class apart
                mmgr_line_put(events.out, "struct actor_exps ");
                mmgr_line_decimal(events.out, ((unsigned long long)number * args->used->classes) + kind, 1u);
                mmgr_line_ch(events.out, '\n');
            }
            traits_noted(&events, node);
        }
    }
    // the cutscenes that change an actor are the parts of the ruleset from 1 on
    for (unsigned int part = 1u; rpg_number_put(&events, "part", part); part += 1u)
    {
    }
    return rpg_events_ended(&events, &walk);
}
