// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_toast.c: the text and the time of a toast
#include "skeleton_toast.h"
#include "text/messages/messages.h"
#include "verba_scribo/verba_linea.h"

void reddo_skeleton_toast_put(const ReddoSkeletonToastCfg *args)
{
    const ReddoSkeletonToast *const toast = args->toast;
    VerbaLinea line = mmgr_line_over(args->shown->text, EMBED_SIZEOF(args->shown->text));
    command_line_message_put(&(MessageCfg){.id = "skeleton.toast.action",
                                           .out = &line,
                                           .names = (const char *const[]){"action"},
                                           .values = (const char *const[]){command_line_message(toast->action)},
                                           .count = 1u});
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        const int alone = (at == 0u) && (toast->counts[1] == 0u);
        if ((toast->things[at] != EMBED_NULL) && ((toast->counts[at] != 0u) || alone))
        {
            const unsigned long long count = toast->counts[at];
            mmgr_line_ch(&line, ' ');
            command_line_message_put(
                &(MessageCfg){.id = "skeleton.toast.thing",
                              .out = &line,
                              .names = (const char *const[]){"thing"},
                              .values = (const char *const[]){command_line_message(toast->things[at])},
                              .count = 1u,
                              .number_names = (const char *const[]){"count"},
                              .numbers = &count,
                              .number_count = 1u});
        }
    }
    (void)mmgr_line_finish(&line);
    args->shown->fresh = 1;
}

int reddo_skeleton_toast_faded(const ReddoSkeletonToastCfg *args)
{
    ReddoSkeletonToastShown *const shown = args->shown;
    const int begins = shown->fresh;
    const int ends = !begins && (shown->end_ms != 0ULL) && (args->now_ms >= shown->end_ms);
    shown->end_ms = begins ? (args->now_ms + REDDO_SKELETON_TOAST_MS) : (ends ? 0ULL : shown->end_ms);
    shown->text[0] = ends ? '\0' : shown->text[0];
    shown->fresh = 0;
    return begins || ends;
}

unsigned long long reddo_skeleton_toast_deadline(const ReddoSkeletonToastCfg *args)
{
    // a toast with no time yet waits for the next step, and 1 is a time that is over
    return args->shown_read->fresh ? 1ULL : args->shown_read->end_ms;
}
