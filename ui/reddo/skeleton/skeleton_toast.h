// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_toast.h: a toast of Spine, with its text and its time. The calls hold no state (skeleton_toast.c)
#ifndef REDDO_SKELETON_TOAST_H
#define REDDO_SKELETON_TOAST_H
#include "base/callback_cfg/callback_cfg.h"

typedef struct ReddoSkeletonToastCfg ReddoSkeletonToastCfg;

// the milliseconds that a toast shows, and the most bytes of its text
#define REDDO_SKELETON_TOAST_MS 2000ULL
#define REDDO_SKELETON_TOAST_BYTES 96u

// What a toast says, each as the ID of its message: the action, and the two kinds of things that it took with their
// counts. The second kind can be EMBED_NULL
typedef struct
{
    const char *action;
    const char *things[2];
    unsigned int counts[2];
} ReddoSkeletonToast;

// The toast on show: its text, empty for none, whether its time did not begin yet, and the time that it goes, 0 for
// none
typedef struct
{
    char text[REDDO_SKELETON_TOAST_BYTES];
    int fresh;
    unsigned long long end_ms;
} ReddoSkeletonToastShown;

// The toast `toast` put into `shown`, in the place of the one before. The first kind of thing shows with the count 0
// too. The next step begins its time
void reddo_skeleton_toast_put(const ReddoSkeletonToastCfg *args);
// a step of `shown` at the time `now_ms`, which takes the toast away at its end. 1 where the view changes
int reddo_skeleton_toast_faded(const ReddoSkeletonToastCfg *args);
// the time that a step has work for the toast of `shown_read`, 0 for none
unsigned long long reddo_skeleton_toast_deadline(const ReddoSkeletonToastCfg *args);

struct ReddoSkeletonToastCfg
{
    const ReddoSkeletonToast *toast;
    ReddoSkeletonToastShown *shown;
    const ReddoSkeletonToastShown *shown_read;
    unsigned long long now_ms;
};

typedef struct
{
    void (*put)(const ReddoSkeletonToastCfg *args);
    int (*faded)(const ReddoSkeletonToastCfg *args);
    unsigned long long (*deadline)(const ReddoSkeletonToastCfg *args);
} ReddoSkeletonToastNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonToastNs, put, faded, deadline);
EMBED_TABLE_STORAGE ReddoSkeletonToastNs reddo_skeleton_toast EMBED_UNUSED = {
    .put = reddo_skeleton_toast_put,
    .faded = reddo_skeleton_toast_faded,
    .deadline = reddo_skeleton_toast_deadline,
};

#endif
