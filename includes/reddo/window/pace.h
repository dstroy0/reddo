// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pace.h: the pacer of a window. It wakes the window at each refresh while a part moves, and else at the next deadline.
// The window gives it the next wait at the end of each frame. Each program with a window of its own calls it
#ifndef REDDO_WINDOW_PACE_H
#define REDDO_WINDOW_PACE_H
#include "embed_atomic.h"
#include "window/system.h"

// The word of the pacer while nothing is due, and its word for a wake at each refresh. A word past them is a wait of
// its value less REDDO_PACER_DELAYED milliseconds. The longest wait is REDDO_PACER_LONGEST_MS, and the window then
// reads its deadlines again
#define REDDO_PACER_STILL 0u
#define REDDO_PACER_REFRESH 1u
#define REDDO_PACER_DELAYED 2u
#define REDDO_PACER_LONGEST_MS 1000ULL

// the worker of the pacer started for the window `system`: 1, or 0 where the system starts none
int reddo_pacer_begun(System *system);
// the last wait of the pacer ended
void reddo_pacer_ended(void);
// the pacer given its next wait, where the word changed or the last wait ended
void reddo_pace_given(embed_atomic_word_value next);
// the word for a wait from `now_ms` to the deadline `next_ms`, still where it is 0
embed_atomic_word_value reddo_pace_until(unsigned long long next_ms, unsigned long long now_ms);

#endif
