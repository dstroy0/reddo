// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_settings.h: the calls of reddo.c that keep no state. Each call reads its values from its arguments
// alone. The state machine is in reddo.c.
#ifndef UI_REDDO_REDDO_SETTINGS_H
#define UI_REDDO_REDDO_SETTINGS_H
#include "base/pool/pool.h"
#include "base/system_calls/command_line_base.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "console.h"
#include "game/game_editor.h"
#include "graphics/raster/raster.h"
#include "program/command_line/commands.h"
#include "program/machine/reach.h"
#include "program/machine/report.h"
#include "reddo.h"
#include "reddo_started.h"
#include "reddo_text.h"
#include "sheets/sheets.h"
#include "skeleton/skeleton_editor.h"
#include "text/messages/messages.h"
#include "text/text.h"
#include "view/gameview.h"
#include "view/gameview_play.h"
#include "view/projectview.h"
#include "view/skeletonview.h"
#include "view/viewpanels.h"
#include "window/block.h"
#include "window/chrome.h"
#include "window/controls.h"
#include "window/faces.h"
#include "window/frame.h"
#include "window/glyphs.h"
#include "window/hits.h"
#include "window/icons.h"
#include "window/input_event.h"
#include "window/lights.h"
#include "window/menubar.h"
#include "window/pages.h"
#include "window/palette.h"
#include "window/pointer.h"
#include "window/preferences_view.h"
#include "window/statusbar.h"
#include "window/system.h"
#include "window/tip.h"
#include "window/window_ground.h"
#include "window/work.h"

// the key of the view setting of the skeleton editor at `at`, in the order of REDDO_SKELETON_SETTING_*
const char *reddo_spine_key(unsigned int at);

// The states of the play in reddo's folder: the key of each and its values, in the order of the numbers of the state.
// Then the number of each that the folder has. The shape copies the sizes of the panels above
#define REDDO_PLAY_MODE 0u

#define REDDO_PLAY_MUTE 1u

// the key of the state of a game in reddo's folder, with the path of the game after it
#define SCENE_KEY "reddo.scene:"

// The setting `name` read into `value`, sized for `capacity`. 1, or 0 where the setting is not there or is empty
int reddo_setting_read(const char *name, char *value, embed_word capacity);

// the view settings that are on now, a bit for each
unsigned int reddo_spine_states(void);

// the view setting whose key is `key`, and REDDO_SKELETON_SETTINGS where none is
unsigned int reddo_spine_setting(const char *key);

// the setting that is a number whose key is `key`, REDDO_SKELETON_SIZE_*, and REDDO_SKELETON_SIZES where none is
unsigned int reddo_spine_number(const char *key);
// 1 where the setting `at` is a choice that has the word `value`, with its number in `number`
int reddo_spine_choice(unsigned int at, const char *value, unsigned int *number);

// the color of the background whose key is `key`, REDDO_SKELETON_GROUND_*, and REDDO_SKELETON_GROUNDS where none is
unsigned int reddo_spine_ground(const char *key);

// The range of the count `key`, where it is a setting of the skeleton editor. 1 where it is
int reddo_preferences_ranged(const WindowPreferencesViewCfg *args);

// the number of the state `at` of the play now
unsigned int reddo_play_state(unsigned int at);

// whether the switch `key` is on where reddo's folder keeps no value of it: a view setting that the editor starts on
int reddo_preferences_switched(const WindowPreferencesViewCfg *args);

// a wake and a change of the wish for less motion go to the main window
void reddo_preferences_nothing(void *context);

// The key of the game of `reddo` into the `capacity` bytes of `key`, and reddo's folder into `folder`. 1, or 0 where
// the path does not fit or there is no folder
int reddo_scene_keyed(const Reddo *reddo, char *key, embed_word capacity, char *folder);

// the state of the key `key` in `folder` put into the open editor
void reddo_scene_put(const char *folder, const char *key);

// The state of the open game saved under its key in reddo's folder. 1, or 0 with the reason in the `capacity` bytes of
// `reason`. A game that does not show its scene, and a state that does not write, give 1 and save nothing
int reddo_scene_saved(const Reddo *reddo, char *reason, unsigned long long capacity);

#endif
