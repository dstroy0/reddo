// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_cutscene.c: the cutscenes of a game. A `cutscene` opens a block of steps, and each line of the block is one step
// until the `end` of the block. A step is a rule of the event of cutscenes. Thus an action and a condition read as
// those of any rule do, and the world runs them with the same code.
//
// A step can also begin with a word of the flow: `if`, `else`, `while`, `end`, `break`, `label`, `goto` or `exit`. It
// can also show a text or open a menu (game_dialog.c). The walk keeps the place where each of them goes on, as a step
// of its cutscene. A `goto` finds its label at the end of the block
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"

// the words of the flow, in the order of REDDO2D_FLOW_* from REDDO2D_FLOW_IF on
static const char *const s_flows[] = {"if",   "else", "while", "end",    "break",  "label", "goto",
                                      "exit", "text", "menu",  "choice", "cancel", "plugin"};
static const StatementWords s_flow_words = {s_flows, (unsigned int)(EMBED_SIZEOF(s_flows) / EMBED_SIZEOF(s_flows[0]))};
_Static_assert((EMBED_SIZEOF(s_flows) / EMBED_SIZEOF(s_flows[0])) == REDDO2D_FLOW_PLUGIN,
               "each code of the flow after the action must have its word");

unsigned int game_cutscene_read(GameRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dGame *const game = read->game;
    if ((count != 2u) && (count != 3u))
    {
        return REDDO2D_WORD_COUNT;
    }
    if (game->count.cutscenes == game->room.cutscenes)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dCutscene *const cutscene = &game->cutscenes[game->count.cutscenes];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = cutscene, .val = 0, .bytes = EMBED_SIZEOF(*cutscene));
    unsigned int answer = statement_name_set(cutscene->name, words[1]);
    answer = ((answer == REDDO2D_READ) && (count == 3u)) ? statement_name_set(cutscene->owner, words[2]) : answer;
    cutscene->object = REDDO2D_NONE;
    cutscene->first = game->count.rules;
    cutscene->line = read->line;
    read->cutscene = game->count.cutscenes;
    read->opened = 0u;
    game->count.cutscenes += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
}

// The step of each `goto` of the cutscene `cutscene` set to that of its label. Two labels of one name are a refusal,
// and so is a `goto` of no label. The line of a refusal goes into `read->line`
static unsigned int cutscene_labels_found(GameRead *read, const Reddo2dCutscene *cutscene)
{
    Reddo2dRule *const steps = &read->game->rules[cutscene->first];
    for (unsigned int at = 0u; at < cutscene->steps; at += 1u)
    {
        const int goes = steps[at].flow == REDDO2D_FLOW_GOTO;
        unsigned int found = REDDO2D_NONE;
        for (unsigned int label = 0u; (goes || (steps[at].flow == REDDO2D_FLOW_LABEL)) && (label < cutscene->steps);
             label += 1u)
        {
            const int same = (steps[label].flow == REDDO2D_FLOW_LABEL) &&
                             (EMBED_CALL(memor.cmp, MemoriaCfg, .src = steps[label].action.name,
                                         .other = steps[at].action.name, .bytes = REDDO2D_CHAIN_BYTES) == 0);
            found = (same && (found == REDDO2D_NONE)) ? label : found;
        }
        const int twice = (steps[at].flow == REDDO2D_FLOW_LABEL) && (found != at);
        if (twice || (goes && (found == REDDO2D_NONE)))
        {
            read->line = steps[at].line;
            return twice ? REDDO2D_TWICE : REDDO2D_NAME_UNKNOWN;
        }
        steps[at].jump = goes ? found : steps[at].jump;
    }
    return REDDO2D_READ;
}

// The `end` at the step `step` closes the innermost block of the walk, which opened at the step `open`. An `if` and an
// `else` go on after it, and a `while` goes back to its own line. Each `break` of the `while` goes on after it
static void cutscene_closed(Reddo2dRule *steps, unsigned int open, unsigned int step)
{
    const int loops = steps[open].flow == REDDO2D_FLOW_WHILE;
    steps[open].jump = step + 1u;
    steps[step].jump = loops ? open : (step + 1u);
    for (unsigned int at = open + 1u; loops && (at < step); at += 1u)
    {
        // a `break` of a `while` inside this one has its place already
        const int breaks = (steps[at].flow == REDDO2D_FLOW_BREAK) && (steps[at].jump == REDDO2D_NONE);
        steps[at].jump = breaks ? (step + 1u) : steps[at].jump;
    }
}

// The `end` at the step `step` closes the menu whose last branch is at the step `branch`. Each branch had the place of
// the one before it as its jump, and it takes the step after the `end`
static void cutscene_menu_closed(Reddo2dRule *steps, unsigned int branch, unsigned int step)
{
    unsigned int at = branch;
    while (steps[at].flow != REDDO2D_FLOW_MENU)
    {
        const unsigned int before = steps[at].jump;
        steps[at].jump = step + 1u;
        at = before;
    }
    steps[step].jump = step + 1u;
}

// The branch at the step `step` joined with the menu or with the branch before it, which is open at the step `top`. The
// first branch comes right after its menu, and a `cancel` is the last one. The answer is REDDO2D_READ, or REDDO2D_BLOCK
static unsigned int cutscene_branched(GameRead *read, Reddo2dRule *steps, unsigned int top, unsigned int step)
{
    const unsigned int open = (top != REDDO2D_NONE) ? steps[top].flow : REDDO2D_FLOW_ACTION;
    const int first = (open == REDDO2D_FLOW_MENU) && (step == (top + 1u)) && (steps[step].flow == REDDO2D_FLOW_CHOICE);
    if (!first && (open != REDDO2D_FLOW_CHOICE))
    {
        return REDDO2D_BLOCK;
    }
    if (first)
    {
        steps[top].jump = step;
    }
    else
    {
        steps[top].action.object = step;
    }
    steps[step].jump = top;
    read->open[read->opened - 1u] = step;
    return REDDO2D_READ;
}

// whether an open block of the walk is a `while`
static int cutscene_looped(const GameRead *read, const Reddo2dRule *steps)
{
    int loops = 0;
    for (unsigned int at = 0u; at < read->opened; at += 1u)
    {
        loops = loops || (steps[read->open[at]].flow == REDDO2D_FLOW_WHILE);
    }
    return loops;
}

// the flow of the step `step` joined with the blocks that are open. The answer is REDDO2D_READ, or REDDO2D_BLOCK
static unsigned int cutscene_flowed(GameRead *read, Reddo2dRule *steps, unsigned int step)
{
    const unsigned int flow = steps[step].flow;
    const unsigned int top = (read->opened != 0u) ? read->open[read->opened - 1u] : REDDO2D_NONE;
    switch (flow)
    {
    case REDDO2D_FLOW_IF:
    case REDDO2D_FLOW_WHILE:
    case REDDO2D_FLOW_MENU:
        if (read->opened == GAME_BLOCKS)
        {
            return REDDO2D_TABLE_FULL;
        }
        read->open[read->opened] = step;
        read->opened += 1u;
        return REDDO2D_READ;
    case REDDO2D_FLOW_ELSE:
        if ((top == REDDO2D_NONE) || (steps[top].flow != REDDO2D_FLOW_IF))
        {
            return REDDO2D_BLOCK;
        }
        steps[top].jump = step + 1u;
        read->open[read->opened - 1u] = step;
        return REDDO2D_READ;
    case REDDO2D_FLOW_CHOICE:
    case REDDO2D_FLOW_CANCEL:
        return cutscene_branched(read, steps, top, step);
    case REDDO2D_FLOW_END:
        // the walk takes the `end` of the cutscene itself before this
        read->opened -= 1u;
        if (steps[top].flow == REDDO2D_FLOW_MENU)
        {
            // a menu with no choice asks nothing
            return REDDO2D_BLOCK;
        }
        if ((steps[top].flow == REDDO2D_FLOW_CHOICE) || (steps[top].flow == REDDO2D_FLOW_CANCEL))
        {
            cutscene_menu_closed(steps, top, step);
            return REDDO2D_READ;
        }
        cutscene_closed(steps, top, step);
        return REDDO2D_READ;
    case REDDO2D_FLOW_BREAK:
        return cutscene_looped(read, steps) ? REDDO2D_READ : REDDO2D_BLOCK;
    default:
        return REDDO2D_READ;
    }
}

unsigned int game_step_read(GameRead *read, const StatementWord *words, unsigned int count, unsigned int at)
{
    Reddo2dGame *const game = read->game;
    Reddo2dCutscene *const cutscene = &game->cutscenes[read->cutscene];
    unsigned int code = 0u;
    const unsigned int flow =
        (statement_code(words[0], &s_flow_words, &code) == REDDO2D_READ) ? (code + 1u) : REDDO2D_FLOW_ACTION;
    const int named = (flow == REDDO2D_FLOW_LABEL) || (flow == REDDO2D_FLOW_GOTO);
    const int asks = (flow == REDDO2D_FLOW_IF) || (flow == REDDO2D_FLOW_WHILE);
    const int talks = flow >= REDDO2D_FLOW_TEXT;
    if ((named && (count != 2u)) || (!named && !asks && !talks && (flow != REDDO2D_FLOW_ACTION) && (count != 1u)))
    {
        return REDDO2D_WORD_COUNT;
    }
    if ((flow == REDDO2D_FLOW_END) && (read->opened == 0u))
    {
        read->cutscene = REDDO2D_NONE;
        return cutscene_labels_found(read, cutscene);
    }
    if (game->count.rules == game->room.rules)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dRule *const rule = &game->rules[game->count.rules];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = rule, .val = 0, .bytes = EMBED_SIZEOF(*rule));
    rule->event = REDDO2D_EVENT_CUTSCENE;
    rule->cutscene = read->cutscene;
    rule->detail = cutscene->steps;
    rule->flow = flow;
    rule->jump = REDDO2D_NONE;
    rule->at = at;
    rule->line = read->line;
    rule->action.object = REDDO2D_NONE;
    unsigned int answer = named ? statement_name_set(rule->action.name, words[1]) : REDDO2D_READ;
    answer = talks ? game_dialog_read(words, count, rule) : answer;
    game->count.rules += 1u;
    cutscene->steps += 1u;
    return (answer == REDDO2D_READ) ? cutscene_flowed(read, &game->rules[cutscene->first], rule->detail) : answer;
}

// the cutscene that answers the command of a plugin of the step `step`, `plugin.` and the first word of the command
static unsigned int cutscene_answers(const Reddo2dGame *game, const Reddo2dRule *step)
{
    char name[REDDO2D_CHAIN_BYTES] = {0};
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    mmgr_line_put(&line, "plugin.");
    (void)mmgr_line_put_n(&line, step->action.name,
                          EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = step->action.name,
                                     .cap = REDDO2D_CHAIN_BYTES, .other = "\n"));
    return (mmgr_line_finish(&line) != 0u) ? game_named(game, name, REDDO2D_GAME_CUTSCENE) : REDDO2D_NONE;
}

unsigned int game_cutscenes_resolved(Reddo2dGame *game, unsigned int *line_out)
{
    for (unsigned int at = 0u; at < game->count.cutscenes; at += 1u)
    {
        Reddo2dCutscene *const cutscene = &game->cutscenes[at];
        const int owned = cutscene->owner[0] != '\0';
        cutscene->object = owned ? game_named(game, cutscene->owner, REDDO2D_GAME_OBJECT) : REDDO2D_NONE;
        if (owned && (cutscene->object == REDDO2D_NONE))
        {
            *line_out = cutscene->line;
            return REDDO2D_NAME_UNKNOWN;
        }
        for (unsigned int step = cutscene->first; step < (cutscene->first + cutscene->steps); step += 1u)
        {
            Reddo2dRule *const rule = &game->rules[step];
            rule->action.object =
                (rule->flow == REDDO2D_FLOW_PLUGIN) ? cutscene_answers(game, rule) : rule->action.object;
        }
    }
    return REDDO2D_READ;
}

void game_cutscenes_placed(Reddo2dGame *game)
{
    for (unsigned int at = 0u; at < game->count.rules; at += 1u)
    {
        const Reddo2dRule *const rule = &game->rules[at];
        if ((rule->event == REDDO2D_EVENT_CUTSCENE) && (rule->detail == 0u))
        {
            game->cutscenes[rule->cutscene].first = at;
        }
    }
}

// whether the object `object`, or one that it descends from, is the object `sought`
static int cutscene_kin(const Reddo2dGame *game, unsigned int object, unsigned int sought)
{
    unsigned int at = object;
    while ((at != REDDO2D_NONE) && (at != sought))
    {
        at = game->objects[at].parent;
    }
    return at == sought;
}

unsigned int game_cutscene_action_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                       Reddo2dAction *action)
{
    // a start can give the cutscene to the other instance of its event
    const unsigned int words = chain->arguments;
    const int given = (words == 2u) && (action->verb == REDDO2D_VERB_CUTSCENE_START) &&
                      REDDO2D_EVENT_OF_PAIR(rule->event) && statement_word_is(game_word(chain->argument[1]), "other");
    action->second_object = given ? rule->other : REDDO2D_NONE;
    if (((words != 1u) && !given) || (chain->unit != REDDO2D_UNIT_NONE))
    {
        return ((words == 1u) || (words == 2u)) ? REDDO2D_UNKNOWN : REDDO2D_WORD_COUNT;
    }
    if ((action->verb == REDDO2D_VERB_CUTSCENE_CALL) && (rule->event != REDDO2D_EVENT_CUTSCENE))
    {
        return REDDO2D_UNKNOWN;
    }
    action->object = game_named(game, chain->argument[0], REDDO2D_GAME_CUTSCENE);
    if (action->object == REDDO2D_NONE)
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    const unsigned int owner = game->cutscenes[action->object].object;
    const unsigned int whose = (rule->object != REDDO2D_NONE) ? rule->object : rule->subject;
    const unsigned int self = given ? rule->other : whose;
    // a stop needs no instance, as it ends each run of the cutscene
    const int fits =
        (owner == REDDO2D_NONE) || (action->verb == REDDO2D_VERB_CUTSCENE_STOP) || cutscene_kin(game, self, owner);
    return fits ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
}
