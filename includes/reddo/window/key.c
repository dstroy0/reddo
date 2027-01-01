// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// key.c: the keys that the views of reddo take, each as a number (key.h)
#include "key.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "embed_types.h"
#include "program/command_line/commands_keys.h"

_Static_assert((REDDO_KEY_CONTROL == COMMANDS_MOD_CONTROL) && (REDDO_KEY_ALT == COMMANDS_MOD_ALT) &&
                   (REDDO_KEY_SHIFT == COMMANDS_MOD_SHIFT),
               "the bits of the modifiers are those of the catalog");

// the command of each key
static const char *const s_commands[REDDO_KEYS] = {
    [REDDO_KEY_ACCEPT] = "accept",
    [REDDO_KEY_ACCEPT_SELECTED] = "accept-selected",
    [REDDO_KEY_SEARCH_BACK] = "search-back",
    [REDDO_KEY_CANCEL] = "cancel",
    [REDDO_KEY_FIELD_NEXT] = "next-field",
    [REDDO_KEY_FIELD_PREVIOUS] = "previous-field",
    [REDDO_KEY_SELECTION_END] = "end-selection",
    [REDDO_KEY_ERASE] = "erase",
    [REDDO_KEY_ERASE_WORD] = "erase-word",
    [REDDO_KEY_DELETE_ASKING] = "delete-asking",
    [REDDO_KEY_TIP] = "show-tip",
    [REDDO_KEY_UP] = "step-up",
    [REDDO_KEY_DOWN] = "step-down",
    [REDDO_KEY_RIGHT] = "step-right",
    [REDDO_KEY_LEFT] = "step-left",
    [REDDO_KEY_SHIFT_UP] = "shift-step-up",
    [REDDO_KEY_SHIFT_DOWN] = "shift-step-down",
    [REDDO_KEY_SHIFT_RIGHT] = "shift-step-right",
    [REDDO_KEY_SHIFT_LEFT] = "shift-step-left",
    [REDDO_KEY_DRAWN_LATER] = "draw-later",
    [REDDO_KEY_DRAWN_LATER_FAR] = "draw-later-far",
    [REDDO_KEY_DRAWN_EARLIER] = "draw-earlier",
    [REDDO_KEY_DRAWN_EARLIER_FAR] = "draw-earlier-far",
    [REDDO_KEY_PICK_ALL] = "toggle-pickability",
    [REDDO_KEY_TOOL_ROTATE] = "rotate-tool",
    [REDDO_KEY_TOOL_TRANSLATE] = "translate-tool",
    [REDDO_KEY_TOOL_SCALE] = "scale-tool",
    [REDDO_KEY_TOOL_SHEAR] = "shear-tool",
    [REDDO_KEY_TOOL_POSE] = "pose-tool",
    [REDDO_KEY_TOOL_CREATE] = "create-tool",
    [REDDO_KEY_TOOL_WEIGHTS] = "weights-tool",
    [REDDO_KEY_SET_PARENT] = "set-parent",
    [REDDO_KEY_KEY_EDITED] = "key-edited",
    [REDDO_KEY_KEY_SHOWN] = "key-shown",
    [REDDO_KEY_SELECTION_BACK] = "previous-selection",
    [REDDO_KEY_SELECTION_FORWARD] = "next-selection",
    [REDDO_KEY_ROW_BEFORE] = "row-before",
    [REDDO_KEY_ROW_AFTER] = "row-after",
    [REDDO_KEY_COLLAPSE] = "collapse",
    [REDDO_KEY_EXPAND] = "expand",
    [REDDO_KEY_MATCH_NEXT] = "next-match",
    [REDDO_KEY_MATCH_PREVIOUS] = "previous-match",
    [REDDO_KEY_SHOW_ALL] = "show-all-bones-slots",
    [REDDO_KEY_ZOOM_WHOLE] = "zoom-whole",
    [REDDO_KEY_ZOOM_FIT] = "zoom-fit",
    [REDDO_KEY_HIDE] = "toggle-visibility",
    [REDDO_KEY_ISOLATE] = "isolate",
    [REDDO_KEY_CUT] = "cut",
    [REDDO_KEY_COPY] = "copy",
    [REDDO_KEY_PASTE] = "paste",
    [REDDO_KEY_SELECT_ALL] = "select-all",
    [REDDO_KEY_RENAME] = "rename",
    [REDDO_KEY_DUPLICATE] = "duplicate",
    [REDDO_KEY_DELETE] = "delete",
    [REDDO_KEY_FRAME] = "frame-selected",
    [REDDO_KEY_HOLD] = "hold-tiles",
    [REDDO_KEY_ZOOM_100] = "zoom-100",
    [REDDO_KEY_ZOOM_200] = "zoom-200",
    [REDDO_KEY_ZOOM_400] = "zoom-400",
    [REDDO_KEY_ZOOM_800] = "zoom-800",
    [REDDO_KEY_ZOOM_1600] = "zoom-1600",
    [REDDO_KEY_ZOOM_3200] = "zoom-3200",
    [REDDO_KEY_PLAY_PAUSE] = "pause",
    [REDDO_KEY_PLAY_BACK] = "step-back",
    [REDDO_KEY_PLAY_FORWARD] = "step-forward",
    [REDDO_KEY_FLIP] = "flip-weights",
    [REDDO_KEY_HOLD_PAN] = "hold-pan",
    [REDDO_KEY_HOLD_ZOOM] = "hold-zoom",
    [REDDO_KEY_SCENE_VIEW] = "scene-view-tool",
    [REDDO_KEY_SCENE_MOVE] = "scene-move-tool",
    [REDDO_KEY_SCENE_ROTATE] = "scene-rotate-tool",
    [REDDO_KEY_SCENE_SCALE] = "scene-scale-tool",
    [REDDO_KEY_SCENE_RECT] = "scene-rect-tool",
    [REDDO_KEY_SCENE_TRANSFORM] = "scene-transform-tool",
};

// 1 where the keys `keys` of a row are the key `name`
static int key_named(const char *keys, const char *name)
{
    return (keys != EMBED_NULL) && (keys[0] != '\0') && menus_keys_name(&(MenusCfg){.keys = keys, .name = name});
}

int reddo_key_is(const char *name, unsigned int key)
{
    const char *const command = reddo_key_command(key);
    CommandLineItem item;
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = command, .cap = LABEL_MAX_LEN) ||
           (menus_named(&(MenusCfg){.name = command, .item = &item}) &&
            (key_named(item.keys, name) || key_named(item.also, name)));
}

const char *reddo_key_command(unsigned int key)
{
    return s_commands[key % REDDO_KEYS];
}

unsigned int reddo_key_mods(const char *name, char *letter_out)
{
    unsigned int mods = 0u;
    unsigned long long bytes = 0ULL;
    const char *const bare =
        EMBED_CALL(commands_mods_read, CommandsCtx, .name = name,
                   .length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = LABEL_MAX_LEN), .mods = &mods,
                   .rest = &bytes);
    *letter_out = (bytes == 1ULL) ? bare[0] : '\0';
    return mods;
}
