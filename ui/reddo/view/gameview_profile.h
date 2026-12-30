// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// gameview_profile.h: the chart of the 2D profiler over the frame of the game view, inside the game view alone
// (gameview.c)
#ifndef REDDO_GAMEVIEW_PROFILE_H
#define REDDO_GAMEVIEW_PROFILE_H
#include "../game/game_editor.h"
#include "window/work.h"

// The chart of `shown` at the foot of the frame at `place`, a quarter of its height on the ground of the well. Each
// frame that the profiler keeps is a bar in the link color, the last at the right. The top of the chart holds still
// while a typical frame stays near its size, and a slow frame past it fills the chart. No frame draws no bar
void gameview_profile_draw(const WorkCfg *args, Rect place, const ReddoGameEditorShown *shown);

#endif
