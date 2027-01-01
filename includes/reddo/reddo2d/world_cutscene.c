// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_cutscene.c: the runs of the cutscenes of a world. A run has the cutscenes that it is in, each with its next
// step, and the steps of the world that it still waits. In each step of the world, each run goes on from its next step
// until it waits or ends. The runs go in the order of their starts.
//
// A run keeps the serial of its `self` and not its row, as a row moves where an instance before it goes. A run ends
// with its `self`
#include "memoria_operor/memoria_operor.h"
#include "world_internal.h"

// The steps of a cutscene that one run takes in one step of the world at most. A `while` with no wait then goes on in
// the next step of the world, and the game does not stop
#define CUTSCENE_BUDGET 10000u

// the row of the instance with the serial `serial`, REDDO2D_NONE where it went. The serials of the rows go up
static unsigned int cutscene_row(const Reddo2dWorld *world, unsigned int serial)
{
    unsigned int low = 0u;
    unsigned int high = world->count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = world->id[middle] < serial;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    const int is = (low < world->count) && (world->id[low] == serial) && ((world->flags[low] & REDDO2D_ALIVE) != 0u);
    return is ? low : REDDO2D_NONE;
}

void world_cutscene_started(Reddo2dWorld *world, unsigned int cutscene, unsigned int self)
{
    // a cutscene of no object has no `self`, whatever starts it
    const int owned = (world->game->cutscenes[cutscene].object != REDDO2D_NONE) && (self != REDDO2D_NONE);
    const unsigned int serial = owned ? world->id[self] : REDDO2D_NONE;
    int runs = 0;
    for (unsigned int at = 0u; at < world->cutscenes; at += 1u)
    {
        const Reddo2dCutsceneRun *const run = &world->cutscene[at];
        runs = runs || ((run->depth != 0u) && (run->place[0].cutscene == cutscene) && (run->self == serial));
    }
    if (runs || (world->cutscenes == REDDO2D_CUTSCENE_RUNS))
    {
        world->refused += runs ? 0u : 1u;
        return;
    }
    Reddo2dCutsceneRun *const run = &world->cutscene[world->cutscenes];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = run, .val = 0, .bytes = EMBED_SIZEOF(*run));
    run->self = serial;
    run->depth = 1u;
    run->place[0] = (Reddo2dCutscenePlace){cutscene, 0u};
    world->cutscenes += 1u;
}

void world_cutscene_stopped(Reddo2dWorld *world, unsigned int cutscene)
{
    for (unsigned int at = 0u; at < world->cutscenes; at += 1u)
    {
        Reddo2dCutsceneRun *const run = &world->cutscene[at];
        run->depth = (run->place[0].cutscene == cutscene) ? 0u : run->depth;
    }
}

unsigned int world_cutscene_number(const Reddo2dWorld *world, unsigned int cutscene)
{
    unsigned int number = 0u;
    for (unsigned int at = 0u; at < world->cutscenes; at += 1u)
    {
        const Reddo2dCutsceneRun *const run = &world->cutscene[at];
        number += ((run->depth != 0u) && (run->place[0].cutscene == cutscene)) ? 1u : 0u;
    }
    return number;
}

// the wait of the action `action` in steps of the world in 47.16, 0 for a source with no instance or a value below 0
static embed_i64 cutscene_wait(const Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self)
{
    embed_i64 value = 0;
    const int is = world_sourced(world, action, self, REDDO2D_NONE, &value);
    const embed_i64 speed = (embed_i64)world->game->speed;
    // a value inside 47 bits times a speed below 2^10 fits 64 bits
    const embed_i64 steps = (action->unit == REDDO2D_UNIT_S)    ? (value * speed)
                            : (action->unit == REDDO2D_UNIT_MS) ? ((value * speed) / 1000)
                                                                : value;
    return (is && (steps > 0)) ? steps : 0;
}

// The step `rule` of the flow: the step that comes next, from `next`, the one after it. A step past the last one ends
// the cutscene
static unsigned int cutscene_flow(const Reddo2dWorld *world, unsigned int rule, unsigned int self, unsigned int next)
{
    const Reddo2dRule *const step = &world->game->rules[rule];
    switch (step->flow)
    {
    case REDDO2D_FLOW_IF:
    case REDDO2D_FLOW_WHILE:
        return world_rule_held(world, rule, self) ? next : step->jump;
    case REDDO2D_FLOW_LABEL:
        return next;
    case REDDO2D_FLOW_EXIT:
        return REDDO2D_NONE;
    default:
        return step->jump;
    }
}

// The action of the step `rule` of the run `run`. A wait and a call belong to the run, and the world runs each other
// action as that of any rule
static void cutscene_acted(Reddo2dWorld *world, Reddo2dCutsceneRun *run, unsigned int rule, unsigned int self)
{
    const Reddo2dAction *const action = &world->game->rules[rule].action;
    const int calls = action->verb == REDDO2D_VERB_CUTSCENE_CALL;
    if (!calls && (action->verb != REDDO2D_VERB_WAIT))
    {
        world_rule_run(world, rule, self);
        return;
    }
    if (!world_rule_held(world, rule, self))
    {
        return;
    }
    if (!calls)
    {
        run->wait = cutscene_wait(world, action, self);
        return;
    }
    if (run->depth == REDDO2D_CUTSCENE_CALLS)
    {
        world->refused += 1u;
        return;
    }
    run->place[run->depth] = (Reddo2dCutscenePlace){action->object, 0u};
    run->depth += 1u;
}

// The run `run` from its next step to a wait or to its end. An instance that is not active holds its run still
static void cutscene_run(Reddo2dWorld *world, Reddo2dCutsceneRun *run)
{
    const Reddo2dGame *const game = world->game;
    const unsigned int self = (run->self != REDDO2D_NONE) ? cutscene_row(world, run->self) : REDDO2D_NONE;
    if ((run->self != REDDO2D_NONE) && (self == REDDO2D_NONE))
    {
        run->depth = 0u;
        return;
    }
    if ((self != REDDO2D_NONE) && !REDDO2D_ACTIVE(world->flags[self]))
    {
        return;
    }
    run->wait -= REDDO2D_FIXED(1);
    for (unsigned int taken = 0u; (run->depth != 0u) && (run->wait <= 0) && (taken < CUTSCENE_BUDGET); taken += 1u)
    {
        run->wait = 0;
        const unsigned int depth = run->depth - 1u;
        Reddo2dCutscenePlace *const place = &run->place[depth];
        const Reddo2dCutscene *const cutscene = &game->cutscenes[place->cutscene];
        if (place->step >= cutscene->steps)
        {
            run->depth = depth;
            continue;
        }
        const unsigned int rule = cutscene->first + place->step;
        place->step += 1u;
        if (game->rules[rule].flow == REDDO2D_FLOW_ACTION)
        {
            cutscene_acted(world, run, rule, self);
        }
        else
        {
            place->step = cutscene_flow(world, rule, self, place->step);
        }
        // an action can end the instance of the run
        const int gone = (self != REDDO2D_NONE) && ((world->flags[self] & REDDO2D_ALIVE) == 0u);
        run->depth = gone ? 0u : run->depth;
    }
}

void world_cutscenes_run(Reddo2dWorld *world)
{
    // a run that a step starts is after the last one, and it goes on in the same step of the world
    for (unsigned int at = 0u; at < world->cutscenes; at += 1u)
    {
        cutscene_run(world, &world->cutscene[at]);
    }
    unsigned int kept = 0u;
    for (unsigned int at = 0u; at < world->cutscenes; at += 1u)
    {
        if (world->cutscene[at].depth == 0u)
        {
            continue;
        }
        if (kept != at)
        {
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &world->cutscene[kept], .src = &world->cutscene[at],
                       .bytes = EMBED_SIZEOF(world->cutscene[at]));
        }
        kept += 1u;
    }
    world->cutscenes = kept;
}
