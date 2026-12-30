// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_profile.h: the 2D profiler of the game editor, inside the editor alone (game_editor.h). While it is open and the
// game plays (game_play.h), each frame gives the times of its steps and its counts (Reddo2dProfile of runner.h). The
// profiler keeps the last REDDO_GAME_EDITOR_SAMPLES frames (game_profile.c). Each call here keeps no state, and the
// state machine is in game_editor.c.
#ifndef REDDO_GAME_PROFILE_H
#define REDDO_GAME_PROFILE_H
#include "game_editor.h"

// The 2D profiler of the game editor, inside the editor alone (game_editor.h). While it is open and the
// game plays (game_editor.h), each frame gives the times of its steps and its
// counts (Reddo2dProfile of runner.h). The profiler keeps the last REDDO_GAME_EDITOR_SAMPLES frames (game_editor.c)

typedef struct GameProfileCfg GameProfileCfg;

struct GameProfileCfg
{
    Reddo2dRunner *runner;
    unsigned int index;
    ReddoGameEditorRow *row_out;
    ReddoGameEditorShown *shown_out;
    int on;
};

// the bytes of a time or a count as text: 20 digits at most, the point, two more digits and the 0 at the end
#define GAME_PROFILE_NUMBER_BYTES 24u

// `value` of the row `row` as text into the GAME_PROFILE_NUMBER_BYTES of `text`: a time in milliseconds, or a count
void game_profile_number(unsigned int row, unsigned long long value, char *text);

// The ring of the frames: its REDDO_GAME_EDITOR_SAMPLES frames, the place of the next frame and the count of the frames
typedef struct
{
    const Reddo2dProfile *frame;
    unsigned int next;
    unsigned int count;
} GameProfileRing;

// the value of the row `row` in the frame `at` of `ring`, where 0 is the oldest frame and `at` is below the count
unsigned long long game_profile_value(const GameProfileRing *ring, unsigned int row, unsigned int at);

// the greatest value of the row `row` in the frames of `ring`, 0 where it has none
unsigned long long game_profile_most(const GameProfileRing *ring, unsigned int row);

// The middle value of the row `row` in the frames of `ring`, which one slow frame does not move. It is the greatest one
// where the middle is 0, and 0 where the ring has no frame
unsigned long long game_profile_typical(const GameProfileRing *ring, unsigned int row);

// The value at the top of the chart, from the value `held` there now and a typical frame. The top stays while a typical
// frame fills from a sixth to three quarters of the chart. Else it is twice a typical frame
unsigned long long game_profile_top(unsigned long long held, unsigned long long typical);

#endif
