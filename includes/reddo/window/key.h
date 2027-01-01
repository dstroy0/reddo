// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// key.h: the keys that the views of reddo take, each as a number. The name of a key stands in the commands.json of the
// program, in the row of its command, and a person changes it in Preferences. The code compares the numbers alone.
#ifndef REDDO_WINDOW_KEY_H
#define REDDO_WINDOW_KEY_H

// the keys, each for the command in its row
enum
{
    REDDO_KEY_ACCEPT,
    REDDO_KEY_ACCEPT_SELECTED,
    REDDO_KEY_SEARCH_BACK,
    REDDO_KEY_CANCEL,
    REDDO_KEY_FIELD_NEXT,
    REDDO_KEY_FIELD_PREVIOUS,
    REDDO_KEY_SELECTION_END,
    REDDO_KEY_ERASE,
    REDDO_KEY_ERASE_WORD,
    REDDO_KEY_DELETE_ASKING,
    REDDO_KEY_TIP,
    REDDO_KEY_UP,
    REDDO_KEY_DOWN,
    REDDO_KEY_RIGHT,
    REDDO_KEY_LEFT,
    REDDO_KEY_SHIFT_UP,
    REDDO_KEY_SHIFT_DOWN,
    REDDO_KEY_SHIFT_RIGHT,
    REDDO_KEY_SHIFT_LEFT,
    REDDO_KEY_DRAWN_LATER,
    REDDO_KEY_DRAWN_LATER_FAR,
    REDDO_KEY_DRAWN_EARLIER,
    REDDO_KEY_DRAWN_EARLIER_FAR,
    REDDO_KEY_PICK_ALL,
    REDDO_KEY_TOOL_ROTATE,
    REDDO_KEY_TOOL_TRANSLATE,
    REDDO_KEY_TOOL_SCALE,
    REDDO_KEY_TOOL_SHEAR,
    REDDO_KEY_TOOL_POSE,
    REDDO_KEY_TOOL_CREATE,
    REDDO_KEY_TOOL_WEIGHTS,
    REDDO_KEY_SET_PARENT,
    REDDO_KEY_KEY_EDITED,
    REDDO_KEY_KEY_SHOWN,
    REDDO_KEY_SELECTION_BACK,
    REDDO_KEY_SELECTION_FORWARD,
    REDDO_KEY_ROW_BEFORE,
    REDDO_KEY_ROW_AFTER,
    REDDO_KEY_COLLAPSE,
    REDDO_KEY_EXPAND,
    REDDO_KEY_MATCH_NEXT,
    REDDO_KEY_MATCH_PREVIOUS,
    REDDO_KEY_SHOW_ALL,
    REDDO_KEY_ZOOM_WHOLE,
    REDDO_KEY_ZOOM_FIT,
    REDDO_KEY_HIDE,
    REDDO_KEY_ISOLATE,
    REDDO_KEY_CUT,
    REDDO_KEY_COPY,
    REDDO_KEY_PASTE,
    REDDO_KEY_SELECT_ALL,
    REDDO_KEY_RENAME,
    REDDO_KEY_DUPLICATE,
    REDDO_KEY_DELETE,
    REDDO_KEY_FRAME,
    REDDO_KEY_HOLD,
    REDDO_KEY_ZOOM_100,
    REDDO_KEY_ZOOM_200,
    REDDO_KEY_ZOOM_400,
    REDDO_KEY_ZOOM_800,
    REDDO_KEY_ZOOM_1600,
    REDDO_KEY_ZOOM_3200,
    REDDO_KEY_PLAY_PAUSE,
    REDDO_KEY_PLAY_BACK,
    REDDO_KEY_PLAY_FORWARD,
    REDDO_KEY_FLIP,
    REDDO_KEY_HOLD_PAN,
    REDDO_KEY_HOLD_ZOOM,
    REDDO_KEY_SCENE_VIEW,
    REDDO_KEY_SCENE_MOVE,
    REDDO_KEY_SCENE_ROTATE,
    REDDO_KEY_SCENE_SCALE,
    REDDO_KEY_SCENE_RECT,
    REDDO_KEY_SCENE_TRANSFORM,
    REDDO_KEYS
};

// the modifiers of a key, as bits
#define REDDO_KEY_CONTROL 1u
#define REDDO_KEY_ALT 2u
#define REDDO_KEY_SHIFT 4u

// 1 where the key `name` of an input is the key `key`. A command in the place of the name is its key too, so that a
// menu gives a view its command
int reddo_key_is(const char *name, unsigned int key);
// the command of the key `key`, which a caller gives a view in the place of a name
const char *reddo_key_command(unsigned int key);
// the modifiers of the key `name`, with its one character into `letter_out`, 0 for a key of more characters
unsigned int reddo_key_mods(const char *name, char *letter_out);

#endif
