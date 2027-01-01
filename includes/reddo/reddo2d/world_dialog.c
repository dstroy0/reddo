// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_dialog.c: the dialog of a world, one at a time. It shows a text character by character, and then it waits for
// the player. It takes a choice of a menu, or the digits of a number. The keys and the pads move it, and thus a replay
// gives the same answers.
//
// A text whose next step is a menu or a number stays, and that step goes into the same dialog
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "text_mark.h"
#include "window/gamepad.h"
#include "world_internal.h"

// the presses of the dialog, each a bit
#define DIALOG_CONFIRM 1u
#define DIALOG_CANCEL 2u
#define DIALOG_UP 4u
#define DIALOG_DOWN 8u
#define DIALOG_LEFT 16u
#define DIALOG_RIGHT 32u

// The keys of the dialog in the order of their bytes, and the press that each gives. Each name has the bytes of a key
// of a rule, as the merge of the keys compares whole names
const char g_dialog_keys[REDDO2D_DIALOG_KEYS][REDDO2D_CHAIN_BYTES] = {"Down",  "Enter", "Escape", "Left",
                                                                      "Right", "Space", "Up"};
static const embed_u32 s_key_press[REDDO2D_DIALOG_KEYS] = {DIALOG_DOWN,  DIALOG_CONFIRM, DIALOG_CANCEL, DIALOG_LEFT,
                                                           DIALOG_RIGHT, DIALOG_CONFIRM, DIALOG_UP};

// the buttons of a pad that the dialog takes, and the press that each gives
static const embed_u32 s_button_press[][2] = {{GAMEPAD_SOUTH, DIALOG_CONFIRM}, {GAMEPAD_EAST, DIALOG_CANCEL},
                                              {GAMEPAD_UP, DIALOG_UP},         {GAMEPAD_DOWN, DIALOG_DOWN},
                                              {GAMEPAD_LEFT, DIALOG_LEFT},     {GAMEPAD_RIGHT, DIALOG_RIGHT}};
#define DIALOG_BUTTONS (EMBED_SIZEOF(s_button_press) / EMBED_SIZEOF(s_button_press[0]))

int world_dialog_has(const Reddo2dGame *game)
{
    int has = 0;
    for (unsigned int rule = 0u; !has && (rule < game->count.rules); rule += 1u)
    {
        const Reddo2dRule *const held = &game->rules[rule];
        has = (held->flow == REDDO2D_FLOW_TEXT) || (held->flow == REDDO2D_FLOW_MENU) ||
              (held->action.verb == REDDO2D_VERB_INPUT_NUMBER);
    }
    return has;
}

void world_dialog_closed(Reddo2dWorld *world)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &world->dialog, .val = 0, .bytes = EMBED_SIZEOF(world->dialog));
    world->dialog.text = REDDO2D_NONE;
    world->dialog.menu = REDDO2D_NONE;
    world->dialog.input = REDDO2D_NONE;
}

// the choices of the menu of the rule `rule`, and whether it has a branch for no choice into `cancels`
static unsigned int dialog_choices(const Reddo2dGame *game, unsigned int rule, unsigned int *cancels)
{
    const unsigned int first = rule - game->rules[rule].detail;
    unsigned int count = 0u;
    *cancels = 0u;
    for (unsigned int step = game->rules[rule].jump; step != REDDO2D_NONE;
         step = game->rules[first + step].action.object)
    {
        const int choice = game->rules[first + step].flow == REDDO2D_FLOW_CHOICE;
        count += choice ? 1u : 0u;
        *cancels |= choice ? 0u : 1u;
    }
    return count;
}

unsigned int world_dialog_branch(const Reddo2dWorld *world, unsigned int rule)
{
    const Reddo2dGame *const game = world->game;
    const unsigned int first = rule - game->rules[rule].detail;
    const unsigned int chosen = world->dialog.chosen;
    unsigned int step = game->rules[rule].jump;
    unsigned int at = 0u;
    // the branch for no choice has the number REDDO2D_NONE
    while (step != REDDO2D_NONE)
    {
        const int choice = game->rules[first + step].flow == REDDO2D_FLOW_CHOICE;
        if (choice ? (at == chosen) : (chosen == REDDO2D_NONE))
        {
            return step + 1u;
        }
        at += choice ? 1u : 0u;
        step = game->rules[first + step].action.object;
    }
    return game->rules[rule].detail + 1u;
}

int world_dialog_opened(Reddo2dWorld *world, unsigned int rule, int kept, int follows)
{
    Reddo2dDialog *const dialog = &world->dialog;
    const Reddo2dRule *const step = &world->game->rules[rule];
    const int busy =
        (dialog->text != REDDO2D_NONE) || (dialog->menu != REDDO2D_NONE) || (dialog->input != REDDO2D_NONE);
    if (busy && !kept)
    {
        return 0;
    }
    if (step->flow == REDDO2D_FLOW_TEXT)
    {
        world_dialog_closed(world);
        dialog->text = rule;
        dialog->rate = REDDO2D_FIXED(REDDO2D_MARK_SPEED_DEFAULT);
        dialog->follows = follows ? 1u : 0u;
        return 1;
    }
    dialog->done = 0u;
    dialog->age = 0u;
    dialog->chosen = 0u;
    if (step->flow == REDDO2D_FLOW_MENU)
    {
        dialog->menu = rule;
        dialog->choices = dialog_choices(world->game, rule, &dialog->cancels);
        return 1;
    }
    // the digits begin at the value of the variable, as far as they hold it
    embed_u32 most = 1u;
    for (embed_i32 digit = 0; digit < step->action.box[0]; digit += 1)
    {
        most *= 10u;
    }
    const embed_i64 value = reddo2d_number_fixed(world->global[step->action.source_object]) / 65536;
    dialog->input = rule;
    // the value is from 0 to below 10^8, which 32 bits hold
    dialog->value = (value < 0) ? 0u : ((value >= (embed_i64)most) ? (most - 1u) : (embed_u32)value);
    return 1;
}

// the presses of this step from the keys of `world` and from each pad
static embed_u32 dialog_pressed(const Reddo2dWorld *world, const Reddo2dPads *pads)
{
    embed_u32 pressed = 0u;
    for (unsigned int key = 0u; key < REDDO2D_DIALOG_KEYS; key += 1u)
    {
        const unsigned int place = world->dialog_key[key];
        const int is = (place != REDDO2D_NONE) && (((world->key_pressed >> place) & 1u) != 0u);
        pressed |= is ? s_key_press[key] : 0u;
    }
    for (unsigned int pad = 0u; (pads != EMBED_NULL) && (pad < GAMEPADS); pad += 1u)
    {
        for (unsigned int button = 0u; button < DIALOG_BUTTONS; button += 1u)
        {
            const int is = ((pads->pads[pad].pressed >> s_button_press[button][0]) & 1u) != 0u;
            pressed |= is ? s_button_press[button][1] : 0u;
        }
    }
    return pressed;
}

// The text of the dialog taken on by one mark. The answer is 1 where the mark shows something, which takes time
static int dialog_mark_taken(Reddo2dWorld *world)
{
    Reddo2dDialog *const dialog = &world->dialog;
    Reddo2dTextMark mark;
    // the read of the game took each mark of the text
    (void)reddo2d_text_mark_read(world->game, world->game->rules[dialog->text].action.name, dialog->at, &mark);
    dialog->at += mark.bytes;
    switch (mark.kind)
    {
    case REDDO2D_MARK_END:
        dialog->whole = 1u;
        return 0;
    case REDDO2D_MARK_WAIT:
        // the seconds are 3600 at most, and the steps of them in 47.16 fit 64 bits
        dialog->hold = (embed_i64)mark.number * world->game->speed;
        dialog->held = (mark.number == 0) ? 1u : 0u;
        return 0;
    case REDDO2D_MARK_SPEED:
        dialog->rate = mark.number;
        return 0;
    case REDDO2D_MARK_NO_WAIT:
        dialog->passes = 1u;
        return 0;
    case REDDO2D_MARK_CHARACTER:
    case REDDO2D_MARK_VALUE:
        dialog->shown += 1u;
        return 1;
    default:
        return 0;
    }
}

// The text of the dialog taken on by one step of the world, or to its next wait where `all` is 1. Each mark that shows
// takes its part of the characters that the step has due
static void dialog_text_stepped(Reddo2dWorld *world, int all)
{
    Reddo2dDialog *const dialog = &world->dialog;
    dialog->due += dialog->rate / (embed_i32)world->game->speed;
    while ((dialog->whole == 0u) && (dialog->held == 0u) && (dialog->hold <= 0) &&
           (all || (dialog->rate == 0) || (dialog->due >= REDDO2D_FIXED(1))))
    {
        const int shows = dialog_mark_taken(world);
        dialog->due -= (shows && !all && (dialog->rate != 0)) ? REDDO2D_FIXED(1) : 0;
    }
    dialog->due = (dialog->due > REDDO2D_FIXED(1)) ? REDDO2D_FIXED(1) : dialog->due;
}

// the text of the dialog with the presses `pressed` of the step
static void dialog_text_run(Reddo2dWorld *world, embed_u32 pressed)
{
    Reddo2dDialog *const dialog = &world->dialog;
    const int goes = (pressed & (DIALOG_CONFIRM | DIALOG_CANCEL)) != 0u;
    if (dialog->held != 0u)
    {
        // a wait inside the text takes one press, and the text goes on in the next step
        dialog->held = goes ? 0u : 1u;
        return;
    }
    if (dialog->whole == 0u)
    {
        dialog->hold = goes ? 0 : (dialog->hold - REDDO2D_FIXED(1));
        dialog_text_stepped(world, goes);
        if ((dialog->whole == 0u) || ((dialog->follows == 0u) && (dialog->passes == 0u)))
        {
            return;
        }
    }
    dialog->done = (goes || (dialog->follows != 0u) || (dialog->passes != 0u)) ? 1u : 0u;
}

// the menu of the dialog with the presses `pressed` of the step. The choices go round at each end
static void dialog_menu_run(Reddo2dDialog *dialog, embed_u32 pressed)
{
    const unsigned int last = dialog->choices - 1u;
    const unsigned int down = (dialog->chosen == last) ? 0u : (dialog->chosen + 1u);
    const unsigned int up = (dialog->chosen == 0u) ? last : (dialog->chosen - 1u);
    dialog->chosen = ((pressed & DIALOG_DOWN) != 0u) ? down : ((pressed & DIALOG_UP) != 0u) ? up : dialog->chosen;
    const int cancels = ((pressed & DIALOG_CANCEL) != 0u) && (dialog->cancels != 0u);
    dialog->chosen = cancels ? REDDO2D_NONE : dialog->chosen;
    dialog->done = (cancels || ((pressed & DIALOG_CONFIRM) != 0u)) ? 1u : 0u;
}

// The number of the dialog with the presses `pressed` of the step. `chosen` is the digit that moves, from the left
static void dialog_input_run(Reddo2dWorld *world, embed_u32 pressed)
{
    Reddo2dDialog *const dialog = &world->dialog;
    const Reddo2dAction *const action = &world->game->rules[dialog->input].action;
    // the digits are from 1 to REDDO2D_DIALOG_DIGITS
    const unsigned int digits = (unsigned int)action->box[0];
    const unsigned int right = (dialog->chosen + 1u) % digits;
    const unsigned int left = ((dialog->chosen + digits) - 1u) % digits;
    dialog->chosen = ((pressed & DIALOG_RIGHT) != 0u) ? right : ((pressed & DIALOG_LEFT) != 0u) ? left : dialog->chosen;
    embed_u32 one = 1u;
    for (unsigned int at = dialog->chosen + 1u; at < digits; at += 1u)
    {
        one *= 10u;
    }
    const embed_u32 digit = (dialog->value / one) % 10u;
    const embed_u32 turned = ((pressed & DIALOG_UP) != 0u)     ? ((digit + 1u) % 10u)
                             : ((pressed & DIALOG_DOWN) != 0u) ? ((digit + 9u) % 10u)
                                                               : digit;
    dialog->value = (dialog->value - (digit * one)) + (turned * one);
    if ((pressed & DIALOG_CONFIRM) != 0u)
    {
        world->global[action->source_object] = reddo2d_number_whole((embed_i64)dialog->value);
        dialog->done = 1u;
    }
}

void world_dialog_run(Reddo2dWorld *world, const Reddo2dPads *pads)
{
    Reddo2dDialog *const dialog = &world->dialog;
    const int asks = (dialog->menu != REDDO2D_NONE) || (dialog->input != REDDO2D_NONE);
    if (!asks && (dialog->text == REDDO2D_NONE))
    {
        return;
    }
    const embed_u32 pressed = dialog_pressed(world, pads);
    dialog->age += 1u;
    if (dialog->done != 0u)
    {
        return;
    }
    if (dialog->menu != REDDO2D_NONE)
    {
        dialog_menu_run(dialog, pressed);
    }
    else if (dialog->input != REDDO2D_NONE)
    {
        dialog_input_run(world, pressed);
    }
    else
    {
        dialog_text_run(world, pressed);
    }
}
