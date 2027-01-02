// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_turn.c: the word `turn` of reddo. `reddo turn <skeleton> [<animation>]...` puts the animations into the
// skeleton again as the view has them from other sides (turn.h). Each `--yaw <degrees>` names a side, and without one
// the word gives the eight sides that are 45 degrees apart. `--pitch <degrees>` looks down on the character.
//
// Each `--hold <pose> <bone>` names a limb that keeps its place of that pose. A run has one such pose.
// `--sway <part>` is the part of its own swing that such a limb keeps, from 0 to 1.
//
// A new animation whose name is there takes the place of the old one, as the turn of a motion that changed does
#include "../../includes/reddo/reddo2d/merge.h"
#include "../../includes/reddo/reddo2d/statement.h"
#include "reddo.h"
#include "reddo_started.h"

// the place of the skeleton among the words
#define TURN_SKELETON 2
// the sides of a run at most, and those of a run with no side
#define TURN_YAWS 72u
#define TURN_SIDES 8u
#define TURN_APART 45.0
// the animations of a run at most
#define TURN_NAMES 256u
// the limbs that hold their place at most
#define TURN_HOLDS 16u

// The words of a run: the names of the animations with their count, the yaws with their count, and the pitch. Last are
// the pose of the limbs that hold their place, and those limbs with their count
typedef struct
{
    const char *name[TURN_NAMES];
    unsigned int names;
    double yaw[TURN_YAWS];
    unsigned int yaws;
    double pitch;
    const char *hold;
    const char *held[TURN_HOLDS];
    unsigned int holds;
    double sway;
} ReddoTurnRun;

// a run of reddo turns one skeleton
static ReddoTurnRun s_run;

static int turn_word_is(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = PATH_MAX_LEN) != 0;
}

// the number of the word `text` into `number`: 1, or 0 for a word that is no number
static int turn_number_read(const char *text, double *number)
{
    // a word of the command line is far shorter than an unsigned int counts
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_CHAIN_BYTES);
    return statement_number((StatementWord){text, length}, number) == REDDO2D_READ;
}

// the words of `args` into `run`. 1, or 0 where they are those of no turn
static int turn_run_read(const ReddoWordsCfg *args, ReddoTurnRun *run)
{
    int reads = (args->count > TURN_SKELETON) && (args->words[TURN_SKELETON][0] != '-');
    for (int at = TURN_SKELETON + 1; reads && (at < args->count); at += 1)
    {
        const char *const word = args->words[at];
        const int yaw = turn_word_is(word, "--yaw");
        const int sway = turn_word_is(word, "--sway");
        if (yaw || sway || turn_word_is(word, "--pitch"))
        {
            at += 1;
            reads = (at < args->count) && (!yaw || (run->yaws < TURN_YAWS)) &&
                    turn_number_read(args->words[at], yaw ? &run->yaw[run->yaws] : (sway ? &run->sway : &run->pitch));
            run->yaws += (reads && yaw) ? 1u : 0u;
            continue;
        }
        if (turn_word_is(word, "--hold"))
        {
            at += 2;
            reads = (at < args->count) && (run->holds < TURN_HOLDS) &&
                    ((run->hold == EMBED_NULL) || turn_word_is(run->hold, args->words[at - 1]));
            if (reads)
            {
                run->hold = args->words[at - 1];
                run->held[run->holds] = args->words[at];
                run->holds += 1u;
            }
            continue;
        }
        reads = (word[0] != '-') && (run->names < TURN_NAMES);
        if (reads)
        {
            run->name[run->names] = word;
            run->names += 1u;
        }
    }
    const unsigned int sides = (run->yaws == 0u) ? TURN_SIDES : 0u;
    for (unsigned int at = 0u; at < sides; at += 1u)
    {
        run->yaw[at] = (double)at * TURN_APART;
        run->yaws += 1u;
    }
    return reads;
}

// the counts of the turn of the skeleton at `path` said
static void turn_said(const char *path, const Reddo2dMergeCounts *counts)
{
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    command_line_message_put(
        &(MessageCfg){.id = "reddo.import-merged",
                      .out = &line,
                      .names = (const char *const[]){"path"},
                      .values = (const char *const[]){path},
                      .count = 1u,
                      .number_names = (const char *const[]){"added", "replaced", "kept"},
                      .numbers = (const unsigned long long[]){counts->added, counts->replaced, 0ULL},
                      .number_count = 3u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
}

int reddo_turned(const ReddoWordsCfg *args)
{
    if (!turn_run_read(args, &s_run))
    {
        reddo_message_said("reddo.turn-usage");
        return 2;
    }
    const char *const path = args->words[TURN_SKELETON];
    char *into = EMBED_NULL;
    unsigned long long got = 0ULL;
    unsigned int line = 0u;
    Reddo2dMergeCounts counts = {0u, 0u, 0u, 0u, 0u};
    unsigned int answer = EMBED_CALL(reddo_file_read, ReddoFileCfg, .path = path, .text_out = &into, .got_out = &got);
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    if (answer == REDDO2D_READ)
    {
        // the text is below REDDO2D_FILE_BYTES, as the read checks, and fits an unsigned int
        answer = EMBED_CALL(reddo2d_merge.turned, Reddo2dMergeCfg, .into = {into, (unsigned int)got},
                            .names_read = s_run.name, .names = s_run.names, .yaws_read = s_run.yaw, .yaws = s_run.yaws,
                            .pitch = s_run.pitch, .hold = s_run.hold, .holds_read = s_run.held, .holds = s_run.holds,
                            .sway = s_run.sway, .text_out = &text, .counts_out = &counts, .line_out = &line,
                            .owner = g_reddo_owner);
    }
    if (answer == REDDO2D_READ)
    {
        const int written = platform_file_written(path, platform_text_bytes(&text), platform_text_size(&text));
        answer = written ? REDDO2D_READ : REDDO2D_UNWRITTEN;
    }
    platform_text_ended(&text);
    if (into != EMBED_NULL)
    {
        g_platform_guard->buf_release(into, g_reddo_owner);
    }
    if (answer != REDDO2D_READ)
    {
        (void)reddo_file_refused(path, line, answer);
        return 1;
    }
    turn_said(path, &counts);
    return 0;
}
