// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// driven_test.c: the check of the queue of the keys that the door gives a window (reddo/window/driven.h). More lines
// come while the window takes those that wait, and the queue has the room of each line that the window took
#include "../../../../../ui/reddo/reddo.h"
#include "../../check/check.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "reddo/window/driven.h"

// the lines that the check puts in while one line waits, which are more bytes than the queue has
#define CHECK_TURNS 4096u
// the turns of the check that fills the queue, which are more bytes than the queue has
#define CHECK_FULL_TURNS 1024u

static const char *const s_keys[] = {"key Left", "key Escape", "key Shift+Right"};
static const char *const s_names[] = {"Left", "Escape", "Shift+Right"};
#define CHECK_KEYS (EMBED_SIZEOF(s_keys) / EMBED_SIZEOF(s_keys[0]))

// The check gives no text of reddo, and thus a text is a failure
void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

// The check refuses nothing of reddo, and thus a refusal is a failure. The answer is 1, as main.c gives it
int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// 1 where the next input of the queue is the key `name`, else 0
static int key_came(const char *name)
{
    Input input = {0};
    return reddo_drive_next(&input) && (input.type == INPUT_KEY) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = input.name, .other = name, .cap = LABEL_MAX_LEN);
}

// A line goes in for each line that the window takes, and one line always waits
static void kept_in_use(void)
{
    int put = reddo_drive_lines(&s_keys[0], 1u);
    int came = 1;
    for (unsigned int turn = 1u; turn <= CHECK_TURNS; turn += 1u)
    {
        put = put && reddo_drive_lines(&s_keys[turn % CHECK_KEYS], 1u);
        came = came && key_came(s_names[(turn - 1u) % CHECK_KEYS]);
    }
    check_that(put, "a queue that stays in use takes each line");
    check_that(came && key_came(s_names[CHECK_TURNS % CHECK_KEYS]), "the keys come in the order of their lines");
    Input input = {0};
    check_that(!reddo_drive_waits() && !reddo_drive_next(&input), "no key waits after the last one");
}

// The window takes nothing, and the queue refuses the line that does not fit
static void filled(void)
{
    unsigned int put = 0u;
    while ((put < CHECK_FULL_TURNS) && reddo_drive_lines(&s_keys[0], 1u))
    {
        put += 1u;
    }
    check_that((put != 0u) && (put < CHECK_FULL_TURNS), "a full queue refuses a line");
    unsigned int came = 0u;
    while ((came < CHECK_FULL_TURNS) && key_came(s_names[0]))
    {
        came += 1u;
    }
    check_that(came == put, "a full queue gives each line that it took");
    check_that(reddo_drive_lines(&s_keys[0], 1u) && key_came(s_names[0]), "an empty queue takes a line again");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    kept_in_use();
    filled();
    return check_ended();
}
