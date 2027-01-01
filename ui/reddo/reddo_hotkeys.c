// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_hotkeys.c: the hotkeys of the skeleton view as commands of the catalog. Each has its keys there, and a person
// changes them in Preferences, as in the hotkeys file of Spine. The view knows each command by its first keys. A press
// of the keys of a command gives the view those first keys, whatever the keys are now. The menus and the door run a
// command in the same way.
//
// A field of the view that is open takes each key and each text as it is
#include "reddo_parts.h"
#include "skeleton/skeleton_editor_bone.h"
#include "skeleton/skeleton_editor_keys.h"
#include "skeleton/skeleton_editor_mesh.h"
#include "skeleton/skeleton_editor_pane.h"
#include "skeleton/skeleton_editor_tree.h"
#include "skeleton/skeleton_physics.h"
#include "text/messages/messages.h"

// A hotkey: its command, and the key or the text that the view knows it by. A command that the view has no key for has
// a call of its own, `act`, which takes `at`. `animates` is 1 for a command of animate mode alone. `shared` is 1 where
// a game has the command too
typedef struct
{
    const char *command;
    const char *key;
    const char *text;
    void (*act)(unsigned int at);
    unsigned int at;
    int animates;
    int shared;
} Hotkey;

// the ways of a jump, and the frames of one
#define HOTKEY_BACKWARD 0u
#define HOTKEY_FORWARD 1u
#define HOTKEY_END 2u
#define HOTKEY_JUMP 10u
// a step of the strength of the brush, and the place of Overlay in the checks of the Weights tool
#define HOTKEY_STRENGTH 0.01f
#define HOTKEY_OVERLAY 1u
_Static_assert(REDDO_SKELETON_WEIGHTS_OVERLAY == (1u << HOTKEY_OVERLAY), "Overlay is the second check");

// the skeleton view as it is now
static ReddoSkeletonEditorShown hotkey_view(void)
{
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    return shown;
}

// the check `at` of the physics turned
static void act_checked(unsigned int at)
{
    EMBED_CALL(reddo_skeleton_constraint.switched, ReddoSkeletonEditorCfg, .at = at);
}

// the control `at` of the playback pressed
static void act_played(unsigned int at)
{
    (void)EMBED_CALL(reddo_skeleton_editor.played, ReddoSkeletonEditorCfg, .control = at,
                     .now_ms = clock_milliseconds());
}

// The tool keyed on the selected bones. With `at` 1, Rotate, Translate, Scale and Shear each take a key
static void act_keyed(unsigned int at)
{
    const ReddoSkeletonEditorShown shown = hotkey_view();
    (void)EMBED_CALL(reddo_skeleton_key.set, ReddoSkeletonEditorCfg, .key = shown.key,
                     .tool = (at != 0u) ? 0u : shown.tool, .every = at != 0u);
}

// the selected bones keyed as the constraints leave them
static void act_constrained(unsigned int at)
{
    (void)at;
    const ReddoSkeletonEditorShown shown = hotkey_view();
    (void)EMBED_CALL(reddo_skeleton_key.constrained, ReddoSkeletonEditorCfg, .key = shown.key);
}

// Scale X of the selection flipped for `at` 0, and Scale Y for 1
static void act_flipped(unsigned int at)
{
    (void)EMBED_CALL(reddo_skeleton_value.flipped, ReddoSkeletonEditorCfg, .at = at);
}

// Attachment Hover down, until the release of a key (skeletonview_camera.c)
static void act_hovered(unsigned int at)
{
    (void)at;
    (void)EMBED_CALL(reddo_skeleton_bone.hovers, ReddoSkeletonEditorCfg, .on = 1);
}

// a pan or a zoom of the viewport that holds until the release of a key (skeletonview_camera.c)
static void act_camera(unsigned int at)
{
    reddo_skeletonview_camera_keyed(at);
}

// each selected bone drawn one place later for `at` 0, and one place earlier for 1
static void act_bones_ordered(unsigned int at)
{
    (void)EMBED_CALL(reddo_skeleton_value.ordered, ReddoSkeletonEditorCfg, .at = at);
}

// the picked `slot` or folder drawn over each other one for `at` 0, and under each other one for 1
static void act_drawn(unsigned int at)
{
    // the count of the slots is a small number, far inside an int
    const int steps = (int)REDDO2D_SLOTS;
    (void)EMBED_CALL(reddo_skeleton_draw_order.stepped, ReddoSkeletonEditorCfg, .steps = (at == 0u) ? steps : -steps);
}

// the cursor of the text of the view `key` on the line `line` of a new statement, from 1. The line 0 is no statement
static void hotkey_cursor_put(const char *key, unsigned int line)
{
    if (line != 0u)
    {
        (void)EMBED_CALL(reddo_text.placed, ReddoTextCfg, .key = key, .from = {(unsigned long long)line - 1ULL, 0ULL});
    }
}

// each selected region a mesh, or each selected mesh a region
static void act_meshed(unsigned int at)
{
    (void)at;
    const ReddoSkeletonEditorShown shown = hotkey_view();
    hotkey_cursor_put(shown.key, EMBED_CALL(reddo_skeleton_mesh.turned, ReddoSkeletonEditorCfg, .key = shown.key));
}

// the picker of the system opened for the image of the selected attachment
static void act_pictured(unsigned int at)
{
    (void)at;
    (void)EMBED_CALL(reddo_skeleton_files.picturing, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
}

// a slider selected, or the one after the selected one
static void act_slider_selected(unsigned int at)
{
    (void)at;
    reddo_skeletonview_constraint_next(REDDO2D_CONSTRAINT_SLIDER);
}

// a new slider for the selected animation
static void act_slider_made(unsigned int at)
{
    (void)at;
    const ReddoSkeletonEditorShown shown = hotkey_view();
    if (shown.properties == REDDO_SKELETON_PROPERTIES_ANIMATION)
    {
        hotkey_cursor_put(shown.key, EMBED_CALL(reddo_skeleton_choose.begun, ReddoSkeletonEditorCfg, .key = shown.key,
                                                .at = REDDO2D_CONSTRAINT_SLIDER));
    }
}

// Sequence of the selected attachment turned, where the Inspector shows its rows
static void act_sequenced(unsigned int at)
{
    (void)at;
    const ReddoSkeletonEditorShown shown = hotkey_view();
    // the row has the text of its message, which is one text for the program
    if ((shown.constraint.rows != 0u) &&
        (shown.constraint.row[0].label == command_line_message("skeleton.sequence.sequence")))
    {
        (void)EMBED_CALL(reddo_skeleton_constraint.pressed, ReddoSkeletonEditorCfg, .at = 0u, .to = 0u);
    }
}

// The strength of the brush of the Weights tool a hundredth more for `at` 0, and a hundredth less for 1. Direct takes
// the step on its weight
static void act_strengthened(unsigned int at)
{
    const ReddoSkeletonEditorShown shown = hotkey_view();
    if (shown.tool != REDDO_SKELETON_TOOL_WEIGHTS)
    {
        return;
    }
    const unsigned int slider = (shown.weights.brush == REDDO_SKELETON_WEIGHTS_DIRECT)
                                    ? REDDO_SKELETON_WEIGHTS_WEIGHT
                                    : REDDO_SKELETON_WEIGHTS_STRENGTH;
    (void)EMBED_CALL(reddo_skeleton_weights.slid, ReddoSkeletonEditorCfg, .key = shown.key, .at = slider,
                     .place = shown.weights.sliders[slider] + ((at == 0u) ? HOTKEY_STRENGTH : -HOTKEY_STRENGTH));
    // the step is a whole drag of the slider
    EMBED_CALL(reddo_skeleton_editor.released, ReddoSkeletonEditorCfg, .now_ms = clock_milliseconds());
}

// the axes `at` of the transform tools picked, with the tool that is on
static void act_axed(unsigned int at)
{
    const ReddoSkeletonEditorShown shown = hotkey_view();
    EMBED_CALL(reddo_skeleton_editor.picked, ReddoSkeletonEditorCfg, .tool = shown.tool, .axes = at);
}

// Overlay of the Weights tool turned. With another tool on, the Weights tool comes on with its overlay
static void act_overlaid(unsigned int at)
{
    (void)at;
    const ReddoSkeletonEditorShown shown = hotkey_view();
    const int tooled = shown.tool == REDDO_SKELETON_TOOL_WEIGHTS;
    if (!tooled)
    {
        EMBED_CALL(reddo_skeleton_editor.picked, ReddoSkeletonEditorCfg, .tool = REDDO_SKELETON_TOOL_WEIGHTS,
                   .axes = shown.axes);
    }
    if (tooled || ((shown.weights.checks & REDDO_SKELETON_WEIGHTS_OVERLAY) == 0u))
    {
        EMBED_CALL(reddo_skeleton_weights.checked, ReddoSkeletonEditorCfg, .at = HOTKEY_OVERLAY);
    }
}

// the Export dialog open with the settings of the format `at`
static void act_exported(unsigned int at)
{
    const ReddoSkeletonEditorShown shown = hotkey_view();
    EMBED_CALL(reddo_skeleton_exporter.formatted, ReddoSkeletonExporterCfg, .at = at);
    if (!shown.panes.pane[REDDO_SKELETON_PANE_EXPORT].open)
    {
        EMBED_CALL(reddo_skeleton_panes.turned, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_PANE_EXPORT);
    }
}

// the viewport turned over from left to right, or back
static void act_viewport_flipped(unsigned int at)
{
    (void)at;
    reddo_skeletonview_flipped();
}

// the filter `at` turned in the view on show at the foot, the Dopesheet or the Graph
static void act_filtered(unsigned int at)
{
    EMBED_CALL(reddo_skeleton_filter.picked, ReddoSkeletonEditorCfg, .at = at, .adds = 1);
}

// Key Shown Hold: the keys of Key shown, where an equal value holds from the key before
static void act_shown_held(unsigned int at)
{
    (void)at;
    (void)EMBED_CALL(reddo_skeleton_key.shown_hold, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
}

// Paste Keys Hold: the paste of the keys, where an equal value holds from one key to the next
static void act_pasted_held(unsigned int at)
{
    (void)at;
    (void)EMBED_CALL(reddo_skeleton_clip.pasted_hold, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
}

// the key before each selected key selected in its place
static void act_previous_selected(unsigned int at)
{
    (void)at;
    EMBED_CALL(reddo_skeleton_sheet.previous, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
}

// the visibility dot of each row of the tree in the selection turned
static void act_hidden(unsigned int at)
{
    (void)at;
    const ReddoSkeletonEditorShown shown = hotkey_view();
    // the lines of a row count from 1, and the line of the cursor from 0
    Position cursor = {0ULL, 0ULL};
    const unsigned long long lit =
        EMBED_CALL(reddo_text.cursor, ReddoTextCfg, .key = shown.key, .cursor = &cursor) ? (cursor.line + 1ULL) : 0ULL;
    for (unsigned int row = 0u; row < shown.rows; row += 1u)
    {
        if ((shown.tree[row].viewport != REDDO_SKELETON_TREE_DOT_NONE) && reddo_skeletonview_row_lit(&shown, row, lit))
        {
            EMBED_CALL(reddo_skeleton_hide.turned, ReddoSkeletonEditorCfg, .at = row);
        }
    }
}

// the frame on show moved by HOTKEY_JUMP frames the way `at`, and no lower than the first frame
static void act_jumped(unsigned int at)
{
    const ReddoSkeletonEditorShown shown = hotkey_view();
    const unsigned int back = (shown.at > HOTKEY_JUMP) ? (shown.at - HOTKEY_JUMP) : 0u;
    const unsigned int on = shown.at + HOTKEY_JUMP;
    const unsigned int most = (on < REDDO_SKELETON_FRAMES_MOST) ? on : REDDO_SKELETON_FRAMES_MOST;
    (void)EMBED_CALL(reddo_skeleton_sheet.framed, ReddoSkeletonEditorCfg, .at = (at == HOTKEY_FORWARD) ? most : back);
}

// The next key on show in the Dopesheet the way `at`, or the last one for HOTKEY_END. With no such key the frame stays
static void act_key_shown(unsigned int at)
{
    const ReddoSkeletonEditorShown shown = hotkey_view();
    const unsigned int now = (shown.at * REDDO2D_DOPESHEET_PARTS) + shown.part;
    unsigned int found = REDDO2D_NONE;
    for (unsigned int key = 0u; key < shown.key_count; key += 1u)
    {
        const unsigned int place = (shown.keys[key].frame * REDDO2D_DOPESHEET_PARTS) + shown.keys[key].part;
        const int past = (at == HOTKEY_FORWARD) ? (place > now) : ((at == HOTKEY_END) || (place < now));
        // the next key is the least one past the frame, and the previous key and the last key are the greatest ones
        const int nearer = (found == REDDO2D_NONE) || ((at == HOTKEY_FORWARD) ? (place < found) : (place > found));
        found = (past && nearer) ? place : found;
    }
    if (found != REDDO2D_NONE)
    {
        (void)EMBED_CALL(reddo_skeleton_sheet.framed, ReddoSkeletonEditorCfg, .at = found / REDDO2D_DOPESHEET_PARTS,
                         .part = found % REDDO2D_DOPESHEET_PARTS);
    }
}

static const Hotkey s_hotkeys[] = {
    {.command = "rotate-tool", .key = "C", .text = "c"},
    {.command = "translate-tool", .key = "V", .text = "v"},
    {.command = "scale-tool", .key = "X", .text = "x"},
    {.command = "shear-tool", .key = "Z", .text = "z"},
    {.command = "pose-tool", .key = "B", .text = "b"},
    {.command = "create-tool", .key = "N", .text = "n"},
    {.command = "weights-tool", .key = "G", .text = "g"},
    {.command = "set-parent", .key = "P", .text = "p"},
    {.command = "key-edited", .key = "K", .text = "k"},
    {.command = "key-shown", .key = "Mod+Shift+L"},
    {.command = "previous-selection", .key = "PageUp"},
    {.command = "next-selection", .key = "PageDown"},
    {.command = "row-before", .key = "Alt+Up"},
    {.command = "row-after", .key = "Alt+Down"},
    {.command = "collapse", .key = "Alt+Left"},
    {.command = "expand", .key = "Alt+Right"},
    {.command = "next-match", .key = "F3"},
    {.command = "previous-match", .key = "Shift+F3"},
    {.command = "show-all-bones-slots", .key = "Mod+H"},
    {.command = "zoom-whole", .key = "Mod+F"},
    {.command = "zoom-fit", .key = "Mod+Shift+F"},
    {.command = "flip-viewport", .act = act_viewport_flipped},
    {.command = "pan-move", .act = act_camera, .at = REDDO_SKELETONVIEW_PAN_MOVE},
    {.command = "zoom-move", .act = act_camera, .at = REDDO_SKELETONVIEW_ZOOM_MOVE},
    {.command = "zoom-move-horizontal", .act = act_camera, .at = REDDO_SKELETONVIEW_ZOOM_MOVE_HORIZONTAL},
    {.command = "zoom-drag-horizontal", .act = act_camera, .at = REDDO_SKELETONVIEW_ZOOM_DRAG_HORIZONTAL},
    {.command = "simulate", .act = act_checked, .at = REDDO_SKELETON_PHYSICS_SIMULATE},
    {.command = "deterministic", .act = act_checked, .at = REDDO_SKELETON_PHYSICS_DETERMINISTIC},
    {.command = "toggle-visibility", .act = act_hidden},
    {.command = "key-tool", .act = act_keyed, .animates = 1},
    {.command = "key-transforms", .act = act_keyed, .at = 1u, .animates = 1},
    {.command = "key-constrained", .act = act_constrained, .animates = 1},
    {.command = "scale-x-flip", .act = act_flipped},
    {.command = "scale-y-flip", .act = act_flipped, .at = 1u},
    {.command = "attachment-hover", .act = act_hovered},
    {.command = "bone-order-up", .act = act_bones_ordered},
    {.command = "bone-order-down", .act = act_bones_ordered, .at = 1u},
    {.command = "draw-order-top", .act = act_drawn},
    {.command = "draw-order-bottom", .act = act_drawn, .at = 1u},
    {.command = "region-mesh", .act = act_meshed},
    {.command = "sequence", .act = act_sequenced},
    {.command = "image-path", .act = act_pictured},
    {.command = "select-slider", .act = act_slider_selected},
    {.command = "new-slider", .act = act_slider_made},
    {.command = "local-axes", .act = act_axed, .at = REDDO2D_AXES_LOCAL},
    {.command = "parent-axes", .act = act_axed, .at = REDDO2D_AXES_PARENT},
    {.command = "world-axes", .act = act_axed, .at = REDDO2D_AXES_WORLD},
    {.command = "constrained-axes", .act = act_axed, .at = REDDO2D_AXES_CONSTRAINED},
    {.command = "weights-overlay", .act = act_overlaid},
    {.command = "weights-strength-up", .act = act_strengthened},
    {.command = "weights-strength-down", .act = act_strengthened, .at = 1u},
    {.command = "play-forward", .act = act_played, .at = REDDO_SKELETON_EDITOR_PLAY, .animates = 1},
    {.command = "play-backward", .act = act_played, .at = REDDO_SKELETON_EDITOR_REVERSE, .animates = 1},
    {.command = "first-frame", .act = act_played, .at = REDDO_SKELETON_EDITOR_FIRST, .animates = 1},
    {.command = "next-frame", .act = act_played, .at = REDDO_SKELETON_EDITOR_NEXT, .animates = 1},
    {.command = "previous-frame", .act = act_played, .at = REDDO_SKELETON_EDITOR_PREVIOUS, .animates = 1},
    {.command = "loop", .act = act_played, .at = REDDO_SKELETON_EDITOR_LOOP, .animates = 1},
    {.command = "frames-forward", .act = act_jumped, .at = HOTKEY_FORWARD, .animates = 1},
    {.command = "frames-backward", .act = act_jumped, .at = HOTKEY_BACKWARD, .animates = 1},
    {.command = "next-key", .act = act_key_shown, .at = HOTKEY_FORWARD, .animates = 1},
    {.command = "previous-key", .act = act_key_shown, .at = HOTKEY_BACKWARD, .animates = 1},
    {.command = "last-key", .act = act_key_shown, .at = HOTKEY_END, .animates = 1},
    {.command = "key-shown-hold", .act = act_shown_held, .animates = 1},
    {.command = "paste-keys-hold", .act = act_pasted_held, .animates = 1},
    {.command = "select-previous-keys", .act = act_previous_selected, .animates = 1},
    {.command = "filter-rotate", .act = act_filtered, .at = REDDO_SKELETON_FILTER_ROTATE, .animates = 1},
    {.command = "filter-translate", .act = act_filtered, .at = REDDO_SKELETON_FILTER_TRANSLATE, .animates = 1},
    {.command = "filter-translate-x", .act = act_filtered, .at = REDDO_SKELETON_FILTER_TRANSLATE_X, .animates = 1},
    {.command = "filter-translate-y", .act = act_filtered, .at = REDDO_SKELETON_FILTER_TRANSLATE_Y, .animates = 1},
    {.command = "filter-scale", .act = act_filtered, .at = REDDO_SKELETON_FILTER_SCALE, .animates = 1},
    {.command = "filter-scale-x", .act = act_filtered, .at = REDDO_SKELETON_FILTER_SCALE_X, .animates = 1},
    {.command = "filter-scale-y", .act = act_filtered, .at = REDDO_SKELETON_FILTER_SCALE_Y, .animates = 1},
    {.command = "filter-shear", .act = act_filtered, .at = REDDO_SKELETON_FILTER_SHEAR, .animates = 1},
    {.command = "filter-shear-x", .act = act_filtered, .at = REDDO_SKELETON_FILTER_SHEAR_X, .animates = 1},
    {.command = "filter-shear-y", .act = act_filtered, .at = REDDO_SKELETON_FILTER_SHEAR_Y, .animates = 1},
    {.command = "filter-current-tool", .act = act_filtered, .at = REDDO_SKELETON_FILTER_TOOL, .animates = 1},
    {.command = "filter-rgba", .act = act_filtered, .at = REDDO_SKELETON_FILTER_RGBA, .animates = 1},
    {.command = "filter-rgb", .act = act_filtered, .at = REDDO_SKELETON_FILTER_RGB, .animates = 1},
    {.command = "filter-alpha", .act = act_filtered, .at = REDDO_SKELETON_FILTER_ALPHA, .animates = 1},
    {.command = "filter-attach", .act = act_filtered, .at = REDDO_SKELETON_FILTER_ATTACH, .animates = 1},
    {.command = "filter-deform", .act = act_filtered, .at = REDDO_SKELETON_FILTER_DEFORM, .animates = 1},
    {.command = "filter-event", .act = act_filtered, .at = REDDO_SKELETON_FILTER_EVENT, .animates = 1},
    {.command = "filter-draw-order", .act = act_filtered, .at = REDDO_SKELETON_FILTER_DRAWORDER, .animates = 1},
    {.command = "filter-ik", .act = act_filtered, .at = REDDO_SKELETON_FILTER_IK, .animates = 1},
    {.command = "filter-transform", .act = act_filtered, .at = REDDO_SKELETON_FILTER_TRANSFORM, .animates = 1},
    {.command = "filter-path", .act = act_filtered, .at = REDDO_SKELETON_FILTER_PATH, .animates = 1},
    {.command = "filter-physics", .act = act_filtered, .at = REDDO_SKELETON_FILTER_PHYSICS, .animates = 1},
    {.command = "filter-slider", .act = act_filtered, .at = REDDO_SKELETON_FILTER_SLIDER, .animates = 1},
    {.command = "export-json", .act = act_exported, .at = REDDO2D_FORMAT_JSON},
    {.command = "export-binary", .act = act_exported, .at = REDDO2D_FORMAT_BINARY},
    {.command = "export-gif", .act = act_exported, .at = REDDO2D_FORMAT_GIF},
    {.command = "export-png", .act = act_exported, .at = REDDO2D_FORMAT_PNG},
    {.command = "export-apng", .act = act_exported, .at = REDDO2D_FORMAT_APNG},
    {.command = "export-webp", .act = act_exported, .at = REDDO2D_FORMAT_WEBP},
    {.command = "export-awebp", .act = act_exported, .at = REDDO2D_FORMAT_AWEBP},
    {.command = "export-psd", .act = act_exported, .at = REDDO2D_FORMAT_PSD},
    {.command = "export-jpeg", .act = act_exported, .at = REDDO2D_FORMAT_JPEG},
    {.command = "export-avi", .act = act_exported, .at = REDDO2D_FORMAT_AVI},
    {.command = "export-mov", .act = act_exported, .at = REDDO2D_FORMAT_MOV},
    {.command = "export-webm", .act = act_exported, .at = REDDO2D_FORMAT_WEBM},
    {.command = "export-mp4", .act = act_exported, .at = REDDO2D_FORMAT_MP4},
    {.command = "export-html", .act = act_exported, .at = REDDO2D_FORMAT_HTML},
    {.command = "cut", .key = "Mod+X", .shared = 1},
    {.command = "copy", .key = "Mod+C", .shared = 1},
    {.command = "paste", .key = "Mod+V", .shared = 1},
    {.command = "select-all", .key = "Mod+A", .shared = 1},
    {.command = "rename", .key = "F2", .shared = 1},
    {.command = "duplicate", .key = "Mod+D", .shared = 1},
    {.command = "delete", .key = "Delete", .shared = 1},
    {.command = "frame-selected", .key = "F", .shared = 1},
};
_Static_assert(REDDO_SKELETON_FILTERS == 23u, "reddo_hotkeys.c: each filter has a command");
#define HOTKEYS ((unsigned int)(EMBED_SIZEOF(s_hotkeys) / EMBED_SIZEOF(s_hotkeys[0])))

// the start of the name of a key that Shift is down for
#define HOTKEY_SHIFT "Shift+"

// the place of the hotkey whose command is `name`, HOTKEYS where none is
static unsigned int hotkey_commanded(const char *name)
{
    unsigned int at = 0u;
    while ((at < HOTKEYS) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = s_hotkeys[at].command, .cap = LABEL_MAX_LEN))
    {
        at += 1u;
    }
    return at;
}

// the place of the hotkey that the view knows by the key `name`, HOTKEYS where none is
static unsigned int hotkey_known(const char *name)
{
    unsigned int at = 0u;
    while ((at < HOTKEYS) &&
           ((s_hotkeys[at].key == EMBED_NULL) ||
            !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = s_hotkeys[at].key, .cap = LABEL_MAX_LEN)))
    {
        at += 1u;
    }
    return at;
}

// 1 where a field of the skeleton view is open
static int hotkey_typing(void)
{
    return hotkey_view().field_open;
}

// The hotkey of animate mode whose keys are `name`, HOTKEYS where none is or in setup mode. It goes before the commands
// of the menus with the same keys, as F is the previous frame in animate mode alone
static unsigned int hotkey_animating(const char *name)
{
    if (hotkey_view().mode != REDDO_SKELETON_EDITOR_ANIMATE)
    {
        return HOTKEYS;
    }
    unsigned int at = 0u;
    CommandLineItem item;
    while ((at < HOTKEYS) &&
           (!s_hotkeys[at].animates || !menus_named(&(MenusCfg){.name = s_hotkeys[at].command, .item = &item}) ||
            (item.keys == EMBED_NULL) || !menus_keys_name(&(MenusCfg){.keys = item.keys, .name = name})))
    {
        at += 1u;
    }
    return at;
}

// the hotkey `hotkey` given to the view of `reddo`. 1 where the view took it
static int hotkey_given(Reddo *reddo, const Hotkey *hotkey)
{
    reddo->owed = 1;
    if (hotkey->act != EMBED_NULL)
    {
        hotkey->act(hotkey->at);
        return 1;
    }
    if (hotkey->text == EMBED_NULL)
    {
        return EMBED_CALL(window_work.key, WorkCfg, .work = &reddo->work, .frame = &reddo->frame,
                          .name = hotkey->key) != (int)WORK_PASSED;
    }
    return !hotkey_typing() && (EMBED_CALL(window_work.text, WorkCfg, .work = &reddo->work, .frame = &reddo->frame,
                                           .text = hotkey->text, .length = 1ULL) != (int)WORK_PASSED);
}

int reddo_hotkey_barred(const Reddo *reddo, const char *command)
{
    const unsigned int at = hotkey_commanded(command);
    if (at == HOTKEYS)
    {
        return REACH_NONE;
    }
    if (reddo->work.open == reddo_skeletonview_work_table())
    {
        return s_hotkeys[at].animates && (hotkey_view().mode != REDDO_SKELETON_EDITOR_ANIMATE);
    }
    return s_hotkeys[at].shared ? REACH_NONE : 1;
}

int reddo_hotkey_run(const ReddoCfg *args)
{
    const unsigned int at = hotkey_commanded(args->text);
    if ((at == HOTKEYS) || (args->reddo->work.open != reddo_skeletonview_work_table()))
    {
        return REACH_NONE;
    }
    return hotkey_given(args->reddo, &s_hotkeys[at]);
}

int reddo_hotkey_keyed(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    if ((reddo->work.open != reddo_skeletonview_work_table()) || hotkey_typing())
    {
        return 0;
    }
    // the letter of a check of the dialog in front goes before the hotkey with the same keys, and the view takes it
    if (reddo_skeletonview_checked(args->text))
    {
        reddo->text_taken = 0;
        return 0;
    }
    CommandLineItem item;
    const unsigned int animating = hotkey_animating(args->text);
    const int keyed = (animating == HOTKEYS) && menus_keyed(&(MenusCfg){.name = args->text, .item = &item});
    const unsigned int at = keyed ? hotkey_commanded(item.command) : animating;
    // The text of the same press comes after the key. The view does not take it where the press is a hotkey, and Shift
    // with the letter of a hotkey is not that hotkey. A key with another modifier types nothing, and a longer name is
    // no character
    const int shifted =
        EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = args->text, .cap = LABEL_MAX_LEN, .other = HOTKEY_SHIFT);
    const char *const bare = args->text + (shifted ? (EMBED_SIZEOF(HOTKEY_SHIFT) - 1u) : 0u);
    const int letter = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = bare, .cap = LABEL_MAX_LEN) == 1u;
    reddo->text_taken = letter && ((at != HOTKEYS) || (hotkey_known(bare) != HOTKEYS));
    if ((at == HOTKEYS) && (hotkey_known(args->text) == HOTKEYS))
    {
        return 0;
    }
    if (at != HOTKEYS)
    {
        (void)hotkey_given(reddo, &s_hotkeys[at]);
        return 1;
    }
    // the key is that of another command now, or of none
    if (keyed)
    {
        (void)EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = item.command, .asking = 1);
    }
    return 1;
}
