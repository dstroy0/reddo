// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// edit_event.c: New Event of Spine. The new event takes the name `event`, or `event` and the first number from 2 that
// no other thing has. Its statement has no keys, and thus each value takes its default. An event of an audio file takes
// the name of the file, and its statement has the key `audio`
//
// The statement goes after the last event. A skeleton with no event takes it before its first animation, and one with
// no animation at the end
#include "edit_internal.h"

#include "cellularum_laboro/cellularum_laboro.h"

// the stem of the name of a new event
#define EVENT_STEM skeleton_statement_word(SKELETON_RULES_EVENT)

int reddo2d_edit_event_made(const Reddo2dEditCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    char name[REDDO2D_CHAIN_BYTES];
    const char *const audio = args->value_word;
    char stem[REDDO2D_CHAIN_BYTES];
    embed_word bytes = REDDO2D_CHAIN_BYTES;
    if (audio != EMBED_NULL)
    {
        // the end of a file begins at its last dot
        const char *const dot =
            EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = audio, .cap = REDDO2D_CHAIN_BYTES, .byte = '.');
        // the dot lies inside the name, and so its place is positive
        bytes = (dot != EMBED_NULL) ? ((embed_word)(dot - audio) + 1u) : bytes;
    }
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = stem, .src = (audio != EMBED_NULL) ? audio : EVENT_STEM,
               .cap = bytes);
    if (!edit_name_free(skeleton, stem, 1u, name))
    {
        return 0;
    }
    skeleton_statement_put(args->out, SKELETON_RULES_EVENT);
    statement_name_put(args->out, name);
    if (audio != EMBED_NULL)
    {
        skeleton_key_word_put(args->out, SKELETON_RULES_EVENT, STATEMENT_TEXT, REDDO2D_EVENT_AUDIO);
        statement_name_put(args->out, audio);
    }
    mmgr_line_ch(args->out, '\n');
    // the read gives the events and the animations in the order of their lines
    const unsigned int animation = (skeleton->count.animations != 0u) ? skeleton->animations[0].line : 0u;
    *args->lines_out =
        (skeleton->count.events != 0u) ? (skeleton->events[skeleton->count.events - 1u].line + 1u) : animation;
    return mmgr_line_ok(args->out) ? 1 : 0;
}
