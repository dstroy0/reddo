// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_event.c: the walk over the events of a map. It goes through the pages of each event and their commands. For
// each of them it puts out the record of the ruleset (rpgmaker_rule.c).
//
// The walk itself knows three commands, as they take more than their own parameters. A message has its texts in the
// commands after it. A choice has its branches there. A route has its steps in a list, and it can run beside its event
#include "rpgmaker_event.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "rpgmaker_js.h"
#include "rpgmaker_rule.h"

// the codes of those commands, and of the ones that go with them
#define EVENT_MESSAGE 101
#define EVENT_MESSAGE_LINE 401
#define EVENT_MENU 102
#define EVENT_MENU_CANCEL 403
#define EVENT_MENU_END 404
#define EVENT_BRANCH 111
#define EVENT_ROUTE 205
#define EVENT_SCRIPT 355
#define EVENT_SCRIPT_LINE 655
#define EVENT_PLUGIN_TEXT 356
#define EVENT_PLUGIN 357
// the step of a route that is a script, and the question of a branch that is one
#define EVENT_STEP_SCRIPT 45
#define EVENT_ASKS_SCRIPT 12
// the movement of a page that has a route of its own
#define EVENT_WALK_ROUTE 3

// the text of `name` made of `front` and the numbers of the walk, as `m1_e3_p2`
static void scene_named(RpgEvents *events)
{
    VerbaLinea line = mmgr_line_over(events->scene, EMBED_SIZEOF(events->scene));
    mmgr_line_ch(&line, 'm');
    mmgr_line_decimal(&line, events->args->map, 1u);
    mmgr_line_put(&line, "_e");
    mmgr_line_decimal(&line, events->event, 1u);
    mmgr_line_put(&line, "_p");
    mmgr_line_decimal(&line, events->page, 1u);
    (void)mmgr_line_finish(&line);
}

static void who_named(RpgEvents *events)
{
    VerbaLinea line = mmgr_line_over(events->who, EMBED_SIZEOF(events->who));
    mmgr_line_ch(&line, 'm');
    mmgr_line_decimal(&line, events->args->map, 1u);
    mmgr_line_put(&line, ".e");
    mmgr_line_decimal(&line, events->event, 1u);
    (void)mmgr_line_finish(&line);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = events->actor, .src = events->who, .bytes = EMBED_SIZEOF(events->who));
}

// whether the value at the member `member` of the node `at` is `true`
static int member_true(const RpgEvents *events, unsigned int at, const char *member)
{
    const unsigned int node = rpg_node(events, at, member);
    return (node != REDDO2D_NONE) && statement_word_is(events->tree->nodes[node].text, "true");
}

static void unruled_noted(RpgEvents *events)
{
    static const char said[] = "no_rule_of_the_ruleset";
    rpg_event_noted(events, (StatementWord){said, (unsigned int)EMBED_SIZEOF(said) - 1u});
}

// The script `script` as the lines of a game, by its own ruleset (rpgmaker_js.c). What the lines do not have goes into
// the
// `.supp` of the map, under a line with the place of the script. That is the cutscene, the place of the command in its
// list, and the place of the step in a route. `step` is 0 for no route.
//
// A script of a route is one of its character, and it goes into the `.supp` whole. The answer is 1, or 0 for a script
// or a question that has no lines
static int js_put(RpgEvents *events, StatementWord script, unsigned int asks, unsigned int step)
{
    PlatformText supp;
    PlatformText lines;
    platform_text_begun(&supp, REDDO2D_FILE_BYTES, platform_owner_place(events->args->owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&lines, REDDO2D_FILE_BYTES, platform_owner_place(events->args->owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_rpgmaker_js.there, Reddo2dRpgmakerJsCfg, .text = script.text, .length = script.length,
                   .asks = asks, .quoted = (step != 0u) ? 1u : 0u, .map = events->args->map, .side = events->args->side,
                   .text_out = &lines, .supp_out = &supp, .used = events->args->used, .owner = events->args->owner);
    const char *const made = (answer == REDDO2D_READ) ? platform_text_bytes(&lines) : EMBED_NULL;
    if (made != EMBED_NULL)
    {
        (void)mmgr_line_put_n(events->out, made, platform_text_size(&lines));
    }
    const char *const codes = (answer == REDDO2D_READ) ? platform_text_bytes(&supp) : EMBED_NULL;
    if ((codes != EMBED_NULL) && (platform_text_size(&supp) != 0u) && (events->args->supp_out != EMBED_NULL))
    {
        VerbaLinea *const out = &events->args->supp_out->line;
        mmgr_line_put(out, "script ");
        mmgr_line_put(out, events->scene);
        mmgr_line_ch(out, ' ');
        mmgr_line_decimal(out, events->order, 1u);
        if (step != 0u)
        {
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, step, 1u);
        }
        mmgr_line_ch(out, '\n');
        (void)mmgr_line_put_n(out, codes, platform_text_size(&supp));
    }
    platform_text_ended(&supp);
    // a part that the ruleset does not have leaves the script to the rules of the events
    events->answer = ((answer != REDDO2D_READ) && (answer != REDDO2D_UNKNOWN)) ? answer : events->answer;
    // a question with no line of its own goes to the rule of its branch
    const int asked = (asks != 0u) && ((made == EMBED_NULL) || (platform_text_size(&lines) == 0u));
    platform_text_ended(&lines);
    return (answer == REDDO2D_READ) && !asked;
}

// The steps of the route at the node `route`, for the character in `actor`. With `paced` each step has the pause of the
// page after it
static void route_put(RpgEvents *events, unsigned int route, int paced, unsigned int page)
{
    const unsigned int list = rpg_node(events, route, "list");
    const int skips = events->skips;
    unsigned int place = 0u;
    const unsigned int params = events->params;
    events->skips = member_true(events, route, "skippable");
    const unsigned int end = (list != REDDO2D_NONE) ? events->tree->nodes[list].next : 0u;
    for (unsigned int step = (list != REDDO2D_NONE) ? (list + 1u) : end; step < end;
         step = events->tree->nodes[step].next)
    {
        const int code = rpg_value_whole(events, step, "code", 0);
        events->params = rpg_node(events, step, "parameters");
        place += 1u;
        if (code == EVENT_STEP_SCRIPT)
        {
            (void)js_put(events, rpg_value(events, events->params, (StatementWord){"0", 1u}), 0u, place);
        }
        // a code below 0 is no code of a step
        if ((code < 0) || !rpg_number_put(events, "step", (unsigned int)code))
        {
            unruled_noted(events);
        }
        events->params = page;
        if (paced && (code != 0))
        {
            (void)rpg_record_put(events, "walk_step", EMBED_NULL);
        }
    }
    events->skips = skips;
    events->params = params;
}

// The command of a route: its steps at their place, or as a cutscene of their own where nothing waits for them
static void route_ordered(RpgEvents *events)
{
    const unsigned int route = events->tree->nodes[events->params].kind == JSON_LIST
                                   ? events->tree->nodes[events->params + 1u].next
                                   : REDDO2D_NONE;
    const int character = rpg_value_whole(events, events->params, "0", 0);
    if ((route == REDDO2D_NONE) || (route >= events->tree->nodes[events->params].next))
    {
        unruled_noted(events);
        return;
    }
    const int waits = member_true(events, route, "wait");
    const int again = member_true(events, route, "repeat");
    VerbaLinea *const out = events->out;
    VerbaLinea line = mmgr_line_over(events->actor, EMBED_SIZEOF(events->actor));
    if (character < 0)
    {
        mmgr_line_put(&line, "player");
    }
    else if ((character == 0) || (events->event == 0u))
    {
        mmgr_line_put(&line, events->who);
    }
    else
    {
        mmgr_line_ch(&line, 'm');
        mmgr_line_decimal(&line, events->args->map, 1u);
        mmgr_line_put(&line, ".e");
        mmgr_line_decimal_signed(&line, character);
    }
    (void)mmgr_line_finish(&line);
    if (!waits)
    {
        events->routes += 1u;
        VerbaLinea *const both[2] = {out, &events->later.line};
        static const char *const fronts[2] = {"cutscene.start(", "cutscene "};
        static const char *const ends[2] = {")\n", "\n"};
        for (unsigned int at = 0u; at < 2u; at += 1u)
        {
            mmgr_line_put(both[at], fronts[at]);
            mmgr_line_put(both[at], events->scene);
            mmgr_line_put(both[at], "_r");
            mmgr_line_decimal(both[at], events->routes, 1u);
            mmgr_line_put(both[at], ends[at]);
        }
        events->out = &events->later.line;
    }
    mmgr_line_put(events->out, again ? "while\n" : "");
    route_put(events, route, 0, events->params);
    mmgr_line_put(events->out, again ? "end\n" : "");
    mmgr_line_put(events->out, waits ? "" : "end\n");
    events->out = out;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = events->actor, .src = events->who, .bytes = EMBED_SIZEOF(events->who));
}

// the texts that the commands after the message at the node `command` have, up to the node `end`
static void message_read(RpgEvents *events, unsigned int command, unsigned int end)
{
    events->first_line = events->tree->nodes[command].next;
    events->lines = 0u;
    for (unsigned int next = events->first_line;
         (next < end) && (rpg_value_whole(events, next, "code", 0) == EVENT_MESSAGE_LINE);
         next = events->tree->nodes[next].next)
    {
        events->lines += 1u;
    }
}

// The script of the command at the node `command`, with the lines in the commands after it, up to the node `end`. The
// script of MZ joins them with a line end, and they are one text here too. The answer is 1, or 0 for no lines
static int script_put(RpgEvents *events, unsigned int command, unsigned int end)
{
    PlatformText whole;
    platform_text_begun(&whole, REDDO2D_FILE_BYTES, platform_owner_place(events->args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int next = command;
    do
    {
        const StatementWord line = rpg_value(events, rpg_node(events, next, "parameters"), (StatementWord){"0", 1u});
        mmgr_line_put(&whole.line, (next != command) ? "\n" : "");
        (void)mmgr_line_put_n(&whole.line, line.text, line.length);
        next = events->tree->nodes[next].next;
    } while ((next < end) && (rpg_value_whole(events, next, "code", 0) == EVENT_SCRIPT_LINE));
    const char *const text = platform_text_bytes(&whole);
    // the script is below REDDO2D_FILE_BYTES
    const int put =
        (text != EMBED_NULL) && js_put(events, (StatementWord){text, (unsigned int)platform_text_size(&whole)}, 0u, 0u);
    platform_text_ended(&whole);
    return put;
}

// Whether the text `word` is whole parts of the records `name`, which then go out
static int whole_put(RpgEvents *events, const char *name, StatementWord word)
{
    return (word.length != 0u) && rpg_matched_put(events, name, word, 0) && rpg_matched_put(events, name, word, 1);
}

// The command of a plugin by its record: 1, or 0 for one with no record. `named` is 1 for a command of MZ, whose file,
// name and arguments are parameters of their own
static int plugin_put(RpgEvents *events, int named)
{
    char text[REDDO2D_CHAIN_BYTES];
    const StatementWord first = rpg_value(events, events->params, (StatementWord){"0", 1u});
    const StatementWord second = rpg_value(events, events->params, (StatementWord){"1", 1u});
    StatementWord word = first;
    if (named)
    {
        // the script takes the name of the file behind its folders
        const char *const slash =
            EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = first.text, .cap = first.length, .byte = '/');
        const unsigned int front = (slash != EMBED_NULL) ? (unsigned int)((slash + 1) - first.text) : 0u;
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        (void)mmgr_line_put_n(&line, first.text + front, first.length - front);
        mmgr_line_ch(&line, ' ');
        (void)mmgr_line_put_n(&line, second.text, second.length);
        // the line is below REDDO2D_CHAIN_BYTES
        word = (StatementWord){text, (unsigned int)mmgr_line_finish(&line)};
    }
    const unsigned int params = events->params;
    unsigned int arguments = REDDO2D_NONE;
    if (named && (params != REDDO2D_NONE) && (events->tree->nodes[params].kind == JSON_LIST))
    {
        // the arguments are the last of the four parameters
        for (unsigned int node = params + 1u; node < events->tree->nodes[params].next;
             node = events->tree->nodes[node].next)
        {
            arguments = (events->tree->nodes[node].kind == JSON_OBJECT) ? node : arguments;
        }
    }
    events->params = named ? arguments : params;
    const int applied = whole_put(events, "plugin", word);
    events->params = params;
    return applied;
}

// the menu of the command at the node `command` open, with the choice that a cancel takes
static void menu_opened(RpgEvents *events, unsigned int command)
{
    if (events->menus_open == RPG_MENUS)
    {
        events->answer = REDDO2D_TABLE_FULL;
        return;
    }
    // a command that leaves the number out has no cancel
    const int cancel = rpg_value_whole(events, events->params, "1", -1);
    const int listed = (events->params != REDDO2D_NONE) && (events->tree->nodes[events->params].kind == JSON_LIST) &&
                       (events->tree->nodes[events->params].count != 0u);
    // the texts of the choices are the first parameter, and their count is a count of a list in a file
    const int choices = listed ? (int)events->tree->nodes[events->params + 1u].count : 0;
    // the script takes a number past the last choice as a cancel that takes no choice
    events->menus[events->menus_open] = (RpgMenu){command, (cancel < choices) ? cancel : -2, 0};
    events->menus_open += 1u;
}

// the cutscene with the commands of the list at the node `list`
static void scene_put(RpgEvents *events, unsigned int list)
{
    const unsigned int end = events->tree->nodes[list].next;
    events->menus_open = 0u;
    events->order = 0u;
    events->routes = 0u;
    mmgr_line_put(events->out, "cutscene ");
    mmgr_line_put(events->out, events->scene);
    mmgr_line_ch(events->out, '\n');
    for (unsigned int command = list + 1u; command < end; command = events->tree->nodes[command].next)
    {
        const int code = rpg_value_whole(events, command, "code", 0);
        events->params = rpg_node(events, command, "parameters");
        events->order += 1u;
        // a code below 0 is no code of a command
        events->command = (code > 0) ? (unsigned int)code : 0u;
        int applied = 1;
        switch (code)
        {
        case EVENT_ROUTE:
            route_ordered(events);
            break;
        case EVENT_BRANCH: {
            const int kind = rpg_value_whole(events, events->params, "0", -1);
            applied = (kind == EVENT_ASKS_SCRIPT) &&
                      js_put(events, rpg_value(events, events->params, (StatementWord){"1", 1u}), 1u, 0u);
            applied = applied || ((kind >= 0) && rpg_number_put(events, "branch", (unsigned int)kind));
            break;
        }
        case EVENT_MESSAGE:
            message_read(events, command, end);
            applied = rpg_number_put(events, "command", events->command);
            break;
        case EVENT_SCRIPT:
            applied = script_put(events, command, end) || rpg_number_put(events, "command", events->command);
            break;
        case EVENT_PLUGIN_TEXT:
        case EVENT_PLUGIN:
            applied = plugin_put(events, code == EVENT_PLUGIN) || rpg_number_put(events, "command", events->command);
            break;
        case EVENT_MENU:
            menu_opened(events, command);
            applied = rpg_number_put(events, "command", events->command);
            break;
        case EVENT_MENU_CANCEL:
            if (events->menus_open != 0u)
            {
                events->menus[events->menus_open - 1u].branched = 1;
            }
            applied = rpg_number_put(events, "command", events->command);
            break;
        default:
            applied = rpg_number_put(events, "command", events->command);
            break;
        }
        if (!applied)
        {
            unruled_noted(events);
        }
        events->menus_open -= ((code == EVENT_MENU_END) && (events->menus_open != 0u)) ? 1u : 0u;
    }
    mmgr_line_put(events->out, "end\n");
    events->command = 0u;
}

// whether the list at the node `list` has a command before its end
static int list_acts(const RpgEvents *events, unsigned int list)
{
    return (list != REDDO2D_NONE) && (events->tree->nodes[list].kind == JSON_LIST) &&
           (events->tree->nodes[list].count > 1u);
}

// what the page at the node `page` does: its start, its commands, and its movement
static void page_put(RpgEvents *events, unsigned int page)
{
    const unsigned int list = rpg_node(events, page, "list");
    events->params = page;
    scene_named(events);
    if (list_acts(events, list))
    {
        const int trigger = rpg_value_whole(events, page, "trigger", 0);
        // a trigger below 0 is no trigger
        const unsigned int kept = (trigger > 0) ? (unsigned int)trigger : 0u;
        if (!rpg_number_put(events, "trigger", kept) || !rpg_number_put(events, "run", kept))
        {
            unruled_noted(events);
        }
        scene_put(events, list);
        events->params = page;
    }
    const int walk = rpg_value_whole(events, page, "moveType", 0);
    const unsigned int route = rpg_node(events, page, "moveRoute");
    const int routed = walk == EVENT_WALK_ROUTE;
    if ((walk < 0) || !rpg_number_put(events, "walk", (unsigned int)walk))
    {
        unruled_noted(events);
    }
    if (routed && (route != REDDO2D_NONE))
    {
        static const char own[] = "self";
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = events->actor, .src = own, .bytes = EMBED_SIZEOF(own));
        route_put(events, route, 1, page);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = events->actor, .src = events->who, .bytes = EMBED_SIZEOF(events->who));
        (void)rpg_record_put(events, "walk_end", EMBED_NULL);
    }
}

// the event at the node `event`, with each of its pages
static void event_put(RpgEvents *events, unsigned int event)
{
    const unsigned int pages = rpg_node(events, event, "pages");
    const int number = rpg_value_whole(events, event, "id", 0);
    if ((number <= 0) || ((unsigned int)number >= REDDO2D_RPGMAKER_EVENTS) || (pages == REDDO2D_NONE))
    {
        events->answer = REDDO2D_TABLE_FULL;
        return;
    }
    const unsigned int end = events->tree->nodes[pages].next;
    events->event = (unsigned int)number;
    events->page = 0u;
    who_named(events);
    (void)rpg_record_put(events, "event", EMBED_NULL);
    // the rules that choose the page come first, then those that show it, and then what each page does
    for (unsigned int pass = 0u; pass < 3u; pass += 1u)
    {
        static const char *const records[2] = {"condition", "page"};
        events->page = 0u;
        for (unsigned int page = pages + 1u; page < end; page = events->tree->nodes[page].next)
        {
            events->page += 1u;
            events->params = page;
            if (pass < 2u)
            {
                (void)rpg_record_put(events, records[pass], EMBED_NULL);
            }
            else
            {
                page_put(events, page);
            }
        }
        if (pass == 0u)
        {
            (void)rpg_record_put(events, "hidden", EMBED_NULL);
        }
        if (pass == 1u)
        {
            (void)rpg_record_put(events, "shown", EMBED_NULL);
        }
    }
}

// The text of `args` as its tree, and the ruleset, into `events`. The answer is REDDO2D_READ, or a refusal that leaves
// no cell
static unsigned int events_begun(const Reddo2dRpgmakerEventCfg *args, RpgEvents *events, Reddo2dRules *rules,
                                 void **cell, JsonBuilt *built)
{
    unsigned int root = 0u;
    *args->line_out = 0u;
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "rpgmaker_event", .rules = rules,
                                     .owner = args->owner, .cell_out = cell, .line_out = args->line_out);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    answer = json_text_built(&(Reddo2dJsonTextCfg){.text = args->text,
                                                   .length = args->length,
                                                   .program = REDDO2D_JSON_RPGMAKER,
                                                   .owner = args->owner,
                                                   .root_out = &root,
                                                   .line_out = args->line_out},
                             built);
    if (answer != REDDO2D_READ)
    {
        g_platform_guard->buf_release(*cell, args->owner);
        return answer;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = events, .val = 0, .bytes = EMBED_SIZEOF(*events));
    events->args = args;
    events->rules = rules;
    events->tree = &built->tree;
    events->out = &args->text_out->line;
    events->params = REDDO2D_NONE;
    events->answer = REDDO2D_READ;
    answer = rpg_patterns_begun(events);
    if (answer != REDDO2D_READ)
    {
        json_text_built_ended(built, args->owner);
        g_platform_guard->buf_release(*cell, args->owner);
        return answer;
    }
    platform_text_begun(&events->later, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    return REDDO2D_READ;
}

// the cutscenes of the routes that run beside their events after the rest, and the cells given back: the answer
static unsigned int events_ended(RpgEvents *events, void *cell, JsonBuilt *built)
{
    const CellOwner *const owner = events->args->owner;
    const char *const bytes = platform_text_bytes(&events->later);
    if (bytes != EMBED_NULL)
    {
        (void)mmgr_line_put_n(events->out, bytes, platform_text_size(&events->later));
    }
    platform_text_ended(&events->later);
    rpg_patterns_ended(events);
    json_text_built_ended(built, owner);
    g_platform_guard->buf_release(cell, owner);
    return ((events->answer == REDDO2D_READ) && !mmgr_line_ok(events->out)) ? REDDO2D_TOO_LARGE : events->answer;
}

unsigned int reddo2d_rpgmaker_events_converted(const Reddo2dRpgmakerEventCfg *args)
{
    RpgEvents events;
    Reddo2dRules rules;
    JsonBuilt built;
    void *cell = EMBED_NULL;
    const unsigned int answer = events_begun(args, &events, &rules, &cell, &built);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const int tileset = rpg_value_whole(&events, 0u, "tilesetId", 0);
    events.tileset = (tileset > 0) ? (unsigned int)tileset : 0u;
    (void)rpg_record_put(&events, "map", EMBED_NULL);
    const unsigned int list = rpg_node(&events, 0u, "events");
    const unsigned int end = (list != REDDO2D_NONE) ? built.tree.nodes[list].next : 0u;
    for (unsigned int event = (list != REDDO2D_NONE) ? (list + 1u) : end;
         (event < end) && (events.answer == REDDO2D_READ); event = built.tree.nodes[event].next)
    {
        // a number that no event has is a `null`
        if (built.tree.nodes[event].kind == JSON_OBJECT)
        {
            event_put(&events, event);
        }
    }
    return events_ended(&events, cell, &built);
}

unsigned int reddo2d_rpgmaker_commons_converted(const Reddo2dRpgmakerEventCfg *args)
{
    RpgEvents events;
    Reddo2dRules rules;
    JsonBuilt built;
    void *cell = EMBED_NULL;
    const unsigned int answer = events_begun(args, &events, &rules, &cell, &built);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    static const char nobody[] = "nobody";
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = events.who, .src = nobody, .bytes = EMBED_SIZEOF(nobody));
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = events.actor, .src = nobody, .bytes = EMBED_SIZEOF(nobody));
    const int listed = (built.tree.count != 0u) && (built.tree.nodes[0].kind == JSON_LIST);
    for (unsigned int event = 1u; listed && (event < built.tree.nodes[0].next) && (events.answer == REDDO2D_READ);
         event = built.tree.nodes[event].next)
    {
        const unsigned int commands = rpg_node(&events, event, "list");
        const int number = rpg_value_whole(&events, event, "id", 0);
        if ((commands != REDDO2D_NONE) && (number > 0))
        {
            VerbaLinea line = mmgr_line_over(events.scene, EMBED_SIZEOF(events.scene));
            mmgr_line_put(&line, "common");
            mmgr_line_decimal_signed(&line, number);
            (void)mmgr_line_finish(&line);
            // the number of a common event goes into its notes as a page
            events.page = (unsigned int)number;
            scene_put(&events, commands);
        }
    }
    return events_ended(&events, cell, &built);
}
