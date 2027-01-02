// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// turn_internal.h: what the turn of a body and the turn of a thing share (turn.c, turn_thing.c)
#ifndef REDDO2D_TURN_INTERNAL_H
#define REDDO2D_TURN_INTERNAL_H
#include "turn.h"
#include "verba_scribo/verba_linea.h"

// 1 where the name `name` ends with `end`, which is not empty (turn.c)
int turn_ends(const char *name, const char *end);
// 1 where the names of the turn pick the animation `place` (turn.c)
int turn_picks(const Reddo2dTurnCfg *args, unsigned int place);
// the statement of the turn of `animation` to the yaw `yaw`, with its name and its truths (turn.c)
void turn_name_put(VerbaLinea *out, const Reddo2dAnimation *animation, double yaw);
// 1 for a skeleton of a thing: one bone, and a bar on it that turns it out of the page (turn_thing.c)
int turn_thing_is(const Reddo2dSkeleton *skeleton);
// The turn of a thing. The answer is that of the turn (turn_thing.c)
unsigned int turn_thing_turned(const Reddo2dTurnCfg *args);

#endif
