// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_dialog.c: the steps of a cutscene that talk with the player. A `text` has its lines in quotes, and then its
// keys. The lines go into the name of its action, with the end of a line between two. The name of who talks goes into
// the key of the rule. A `menu` opens a block whose branches are its choices, and `input_number` takes the digits of a
// global variable.
//
// The box of the action holds the place of the window and its background, as codes of REDDO2D_DIALOG_*. The first
// condition of the rule has no test, and it holds the name of the sprite of the face
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "text_mark.h"

// The words of the places of a text and of a menu, in the order of REDDO2D_DIALOG_BOTTOM and those after it. Then the
// words of the backgrounds, in the order of REDDO2D_DIALOG_WINDOW
static const char *const s_places[] = {"bottom", "middle", "top"};
static const char *const s_sides[] = {"right", "middle", "left"};
static const char *const s_backgrounds[] = {"window", "dim", "none"};
#define DIALOG_WORDS(table) ((unsigned int)(EMBED_SIZEOF(table) / EMBED_SIZEOF((table)[0])))
static const StatementWords s_place_words = {s_places, DIALOG_WORDS(s_places)};
static const StatementWords s_side_words = {s_sides, DIALOG_WORDS(s_sides)};
static const StatementWords s_background_words = {s_backgrounds, DIALOG_WORDS(s_backgrounds)};

// whether a word stands in quotes, as the byte before it tells
static int dialog_quoted(StatementWord word)
{
    return word.text[-1] == '"';
}

// the keys of the words from `at` on into the rule `rule`, with the places `places`. The answer is REDDO2D_READ, or a
// refusal
static unsigned int dialog_keys_read(const StatementWord *words, unsigned int count, unsigned int at,
                                     const StatementWords *places, Reddo2dRule *rule)
{
    unsigned int answer = ((count - at) % 2u == 0u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    for (unsigned int key = at; (answer == REDDO2D_READ) && (key < count); key += 2u)
    {
        unsigned int code = 0u;
        const int named = statement_word_is(words[key], "name") && (rule->flow == REDDO2D_FLOW_TEXT);
        const int faced = statement_word_is(words[key], "face") && (rule->flow == REDDO2D_FLOW_TEXT);
        const int placed = statement_word_is(words[key], "position");
        const int backed = statement_word_is(words[key], "background");
        answer = named    ? statement_name_set(rule->key, words[key + 1u])
                 : faced  ? statement_name_set(rule->condition[0].name, words[key + 1u])
                 : placed ? statement_code(words[key + 1u], places, &code)
                 : backed ? statement_code(words[key + 1u], &s_background_words, &code)
                          : REDDO2D_UNKNOWN;
        // a code of a table is a small whole number
        rule->action.box[0] = placed ? (embed_i32)code : rule->action.box[0];
        rule->action.box[1] = backed ? (embed_i32)code : rule->action.box[1];
    }
    return answer;
}

// The keys of a command of a plugin from the word `at` on. `of` has the file of the plugin, and `title` has the name
// that the editor shows. Each goes at most once. The answer is REDDO2D_READ, or a refusal
static unsigned int plugin_keys_read(const StatementWord *words, unsigned int count, unsigned int at, Reddo2dRule *rule)
{
    unsigned int answer = ((count - at) % 2u == 0u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    for (unsigned int key = at; (answer == REDDO2D_READ) && (key < count); key += 2u)
    {
        const int of = statement_word_is(words[key], "of");
        char *const out = of ? rule->key : rule->condition[0].name;
        answer = (!of && !statement_word_is(words[key], "title"))
                     ? REDDO2D_UNKNOWN
                     : ((out[0] != '\0') ? REDDO2D_TWICE : statement_name_set(out, words[key + 1u]));
    }
    return answer;
}

unsigned int game_dialog_read(const StatementWord *words, unsigned int count, Reddo2dRule *rule)
{
    VerbaLinea text = mmgr_line_over(rule->action.name, REDDO2D_CHAIN_BYTES);
    unsigned int at = 1u;
    while ((at < count) && dialog_quoted(words[at]))
    {
        if (at > 1u)
        {
            mmgr_line_ch(&text, '\n');
        }
        (void)mmgr_line_put_n(&text, words[at].text, words[at].length);
        at += 1u;
    }
    const unsigned int lines = at - 1u;
    if (!mmgr_line_ok(&text))
    {
        return REDDO2D_TEXT_LONG;
    }
    (void)mmgr_line_finish(&text);
    switch (rule->flow)
    {
    case REDDO2D_FLOW_TEXT:
        return (lines != 0u) ? dialog_keys_read(words, count, at, &s_place_words, rule) : REDDO2D_WORD_COUNT;
    case REDDO2D_FLOW_MENU:
        return (lines == 0u) ? dialog_keys_read(words, count, at, &s_side_words, rule) : REDDO2D_UNKNOWN;
    case REDDO2D_FLOW_PLUGIN:
        return ((lines != 0u) && (words[1].length != 0u)) ? plugin_keys_read(words, count, at, rule)
                                                          : REDDO2D_WORD_COUNT;
    case REDDO2D_FLOW_CHOICE:
        return ((lines == 1u) && (count == 2u)) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    default:
        return (count == 1u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    }
}

unsigned int game_dialog_checked(const Reddo2dGame *game, const Reddo2dRule *rule)
{
    const int says = (rule->flow == REDDO2D_FLOW_TEXT) || (rule->flow == REDDO2D_FLOW_CHOICE);
    const unsigned int answer = says ? reddo2d_text_marks_checked(game, rule->action.name) : REDDO2D_READ;
    const unsigned int named =
        (rule->flow == REDDO2D_FLOW_TEXT) ? reddo2d_text_marks_checked(game, rule->key) : REDDO2D_READ;
    const unsigned int read = (answer == REDDO2D_READ) ? named : answer;
    // a text needs the font of the game
    return ((read == REDDO2D_READ) && says && (game->font_line == 0u)) ? REDDO2D_NAME_UNKNOWN : read;
}

unsigned int game_input_number_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                    Reddo2dAction *action)
{
    if ((chain->arguments != 2u) || (chain->unit != REDDO2D_UNIT_NONE))
    {
        return (chain->arguments != 2u) ? REDDO2D_WORD_COUNT : REDDO2D_UNKNOWN;
    }
    if (rule->event != REDDO2D_EVENT_CUTSCENE)
    {
        return REDDO2D_UNKNOWN;
    }
    const unsigned int sourced = game_global_sourced(game, chain->argument[0], action);
    if ((sourced != REDDO2D_READ) || (action->source != REDDO2D_SOURCE_GLOBAL))
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    unsigned int digits = 0u;
    const unsigned int answer = game_whole(game_word(chain->argument[1]), 1.0, REDDO2D_DIALOG_DIGITS, &digits);
    // the digits are REDDO2D_DIALOG_DIGITS at most
    action->box[0] = (embed_i32)digits;
    return ((answer == REDDO2D_READ) && (game->font_line == 0u)) ? REDDO2D_NAME_UNKNOWN : answer;
}
