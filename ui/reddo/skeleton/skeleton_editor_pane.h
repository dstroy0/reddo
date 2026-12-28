// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_editor_pane.h: the calls of the skeleton editor (skeleton_editor.h) for the floating panes
#ifndef REDDO_SKELETON_EDITOR_PANE_H
#define REDDO_SKELETON_EDITOR_PANE_H
#include "skeleton_shown.h"

// Clean Up of the selected animations in the view `key`, and `Layered` of them turned on or off, each as one step of
// undo. Each selected animation takes the state that the lead one goes to. 1, or 0 where the text does not change
// (skeleton_editor.c)
int reddo_skeleton_animation_cleaned(const ReddoSkeletonEditorCfg *args);
int reddo_skeleton_animation_layered(const ReddoSkeletonEditorCfg *args);
// New Animation in the view `key`, as one step of undo. The new animation is the selection, and becomes the active one
// at the next sheet. The line of its statement from 1, or 0 where the text does not change (skeleton_editor.c)
unsigned int reddo_skeleton_animation_made(const ReddoSkeletonEditorCfg *args);
// The visibility dot of the animation of the row `at` pressed. The animation becomes the active one, and the active one
// leaves no animation active. 1, or 0 where the row is no animation (skeleton_editor.c)
int reddo_skeleton_animation_dotted(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*cleaned)(const ReddoSkeletonEditorCfg *args);
    int (*layered)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*made)(const ReddoSkeletonEditorCfg *args);
    int (*dotted)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonAnimationNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonAnimationNs, cleaned, layered, made, dotted);
EMBED_TABLE_STORAGE ReddoSkeletonAnimationNs reddo_skeleton_animation EMBED_UNUSED = {
    .cleaned = reddo_skeleton_animation_cleaned,
    .layered = reddo_skeleton_animation_layered,
    .made = reddo_skeleton_animation_made,
    .dotted = reddo_skeleton_animation_dotted,
};

// the rectangle of the viewport shown in the Outline pane for a moment from `now_ms` on (skeleton_editor.c)
void reddo_skeleton_outline_shone(const ReddoSkeletonEditorCfg *args);
// the ghosts of the Outline pane turned on or off (skeleton_editor.c)
void reddo_skeleton_outline_ghosted(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*shone)(const ReddoSkeletonEditorCfg *args);
    void (*ghosted)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonOutlineNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonOutlineNs, shone, ghosted);
EMBED_TABLE_STORAGE ReddoSkeletonOutlineNs reddo_skeleton_outline EMBED_UNUSED = {
    .shone = reddo_skeleton_outline_shone,
    .ghosted = reddo_skeleton_outline_ghosted,
};

// The skeleton of the view `key` exported by the settings of the Export pane, or by those of the last export where `on`
// is 1. The current animation, the current skins and the current pose are those of the viewport. 1, or 0 where a task
// of the pane runs (skeleton_editor.c)
int reddo_skeleton_exports_ran(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*ran)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonExportsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonExportsNs, ran);
EMBED_TABLE_STORAGE ReddoSkeletonExportsNs reddo_skeleton_exports EMBED_UNUSED = {
    .ran = reddo_skeleton_exports_ran,
};

// The pose on show drawn at the pixels of the window through the view `view_read`, whose size is that of the viewport.
// `now_ms` is the time now. The covered part goes into `frame_out`, and the row of the editor reads its pixels. 1, or 0
// where the frame of the store shows: with Pixel grid on, and in a play or a drag whose frames take too long
// (skeleton_editor.c)
int reddo_skeleton_sharp_drawn(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*drawn)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonSharpNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSharpNs, drawn);
EMBED_TABLE_STORAGE ReddoSkeletonSharpNs reddo_skeleton_sharp EMBED_UNUSED = {
    .drawn = reddo_skeleton_sharp_drawn,
};

// The floating pane `at` of REDDO_SKELETON_PANE_* opened over the other panes, or closed. A close of the Preview ends
// its pose bake, and the tracks keep their animations (skeleton_editor.c)
void reddo_skeleton_panes_turned(const ReddoSkeletonEditorCfg *args);
// the pane `at` put over the other panes (skeleton_editor.c)
void reddo_skeleton_panes_raised(const ReddoSkeletonEditorCfg *args);
// A drag of the title of the pane `at` begun, with the press at `x`, `y` in the pane. A closed pane begins no drag
void reddo_skeleton_panes_held(const ReddoSkeletonEditorCfg *args);
// The pane of the drag placed at `x`, `y` from the top left of the view. 1, or 0 with no drag (skeleton_editor.c)
int reddo_skeleton_panes_placed(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*turned)(const ReddoSkeletonEditorCfg *args);
    void (*raised)(const ReddoSkeletonEditorCfg *args);
    void (*held)(const ReddoSkeletonEditorCfg *args);
    int (*placed)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonPanesNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPanesNs, turned, raised, held, placed);
EMBED_TABLE_STORAGE ReddoSkeletonPanesNs reddo_skeleton_panes EMBED_UNUSED = {
    .turned = reddo_skeleton_panes_turned,
    .raised = reddo_skeleton_panes_raised,
    .held = reddo_skeleton_panes_held,
    .placed = reddo_skeleton_panes_placed,
};

// The list `at` of REDDO_SKELETON_LIST_* moved by `rows` rows, from its first entry to its last (skeleton_editor.c)
void reddo_skeleton_lists_scrolled(const ReddoSkeletonEditorCfg *args);
// The skin of the row `at` of the tree made the active skin, or no skin active where it is the active one. The skin
// `default` makes no skin active. 1, or 0 where the row is no skin (skeleton_editor.c)
int reddo_skeleton_lists_skinned(const ReddoSkeletonEditorCfg *args);
// The pin of the skin of the row `at` of the tree put on over the other pins, or taken off. A folder pins each of its
// skins, or takes their pins off where each one has a pin. 1, or 0 where the row is neither, or is the skin `default`
// (skeleton_editor.c)
int reddo_skeleton_lists_pinned(const ReddoSkeletonEditorCfg *args);
// a drag of the pin `at` begun, the top pin 0 (skeleton_editor.c)
void reddo_skeleton_lists_held(const ReddoSkeletonEditorCfg *args);
// the pin of the drag moved to the place `at` among the pins. 1 where a drag holds one (skeleton_editor.c)
int reddo_skeleton_lists_moved(const ReddoSkeletonEditorCfg *args);

// the lists of the Animations view and of the Skins view
typedef struct
{
    void (*scrolled)(const ReddoSkeletonEditorCfg *args);
    int (*skinned)(const ReddoSkeletonEditorCfg *args);
    int (*pinned)(const ReddoSkeletonEditorCfg *args);
    void (*held)(const ReddoSkeletonEditorCfg *args);
    int (*moved)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonListsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonListsNs, scrolled, skinned, pinned, held, moved);
EMBED_TABLE_STORAGE ReddoSkeletonListsNs reddo_skeleton_lists EMBED_UNUSED = {
    .scrolled = reddo_skeleton_lists_scrolled,
    .skinned = reddo_skeleton_lists_skinned,
    .pinned = reddo_skeleton_lists_pinned,
    .held = reddo_skeleton_lists_held,
    .moved = reddo_skeleton_lists_moved,
};

// the channel `at` on the bar of Slot Color, and its numbers shown or hidden (skeleton_editor.c)
void reddo_skeleton_tint_channeled(const ReddoSkeletonEditorCfg *args);
void reddo_skeleton_tint_sized(const ReddoSkeletonEditorCfg *args);
// A press on the part `at` of Slot Color, one of REDDO_SKELETON_TINT_HELD_*. The next call takes its drag to the place
// `x`, `y` of the part, from 0 to 1. The color goes to each selected `slot`, as one step of undo. 1 where the text
// changed (skeleton_editor.c)
void reddo_skeleton_tint_pressed(const ReddoSkeletonEditorCfg *args);
int reddo_skeleton_tint_dragged(const ReddoSkeletonEditorCfg *args);
// what the press holds, one of REDDO_SKELETON_TINT_HELD_*, or REDDO2D_NONE (skeleton_editor.c)
unsigned int reddo_skeleton_tint_held(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*channeled)(const ReddoSkeletonEditorCfg *args);
    void (*sized)(const ReddoSkeletonEditorCfg *args);
    void (*pressed)(const ReddoSkeletonEditorCfg *args);
    int (*dragged)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*held)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonTintNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTintNs, channeled, sized, pressed, dragged, held);
EMBED_TABLE_STORAGE ReddoSkeletonTintNs reddo_skeleton_tint EMBED_UNUSED = {
    .channeled = reddo_skeleton_tint_channeled,
    .sized = reddo_skeleton_tint_sized,
    .pressed = reddo_skeleton_tint_pressed,
    .dragged = reddo_skeleton_tint_dragged,
    .held = reddo_skeleton_tint_held,
};

// The slider `at` of Playback put at the number `to` for a drag. Speed takes it at once, and the text takes Timeline
// FPS at the end of the drag (skeleton_editor.c)
void reddo_skeleton_playback_slid(const ReddoSkeletonEditorCfg *args);
// The end of the drag of a slider of Playback. The text of the view `key` takes the new Timeline FPS as one step of
// undo, and each key stays on its frame. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_playback_released(const ReddoSkeletonEditorCfg *args);
// the check `at` of Playback turned (skeleton_editor.c)
void reddo_skeleton_playback_checked(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*slid)(const ReddoSkeletonEditorCfg *args);
    int (*released)(const ReddoSkeletonEditorCfg *args);
    void (*checked)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonPlaybackNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPlaybackNs, slid, released, checked);
EMBED_TABLE_STORAGE ReddoSkeletonPlaybackNs reddo_skeleton_playback EMBED_UNUSED = {
    .slid = reddo_skeleton_playback_slid,
    .released = reddo_skeleton_playback_released,
    .checked = reddo_skeleton_playback_checked,
};

// The check `at` of the section `to` of `Ghosting` turned, and the section `to` folded or unfolded (skeleton_editor.c).
// The next calls are in that file too
void reddo_skeleton_ghosts_checked(const ReddoSkeletonEditorCfg *args);
void reddo_skeleton_ghosts_folded(const ReddoSkeletonEditorCfg *args);
// the select `at` put at the way `to`
void reddo_skeleton_ghosts_looked(const ReddoSkeletonEditorCfg *args);
// the slider `at` put at the share `place`, from 0 to 1
void reddo_skeleton_ghosts_slid(const ReddoSkeletonEditorCfg *args);
// the option `at` turned
void reddo_skeleton_ghosts_optioned(const ReddoSkeletonEditorCfg *args);
// The button `at` of the bones pressed. The first gives ghosts to the selected bones alone, or to each bone. The next
// one locks those bones, and the last takes the bones that are the selection now
void reddo_skeleton_ghosts_buttoned(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*checked)(const ReddoSkeletonEditorCfg *args);
    void (*folded)(const ReddoSkeletonEditorCfg *args);
    void (*looked)(const ReddoSkeletonEditorCfg *args);
    void (*slid)(const ReddoSkeletonEditorCfg *args);
    void (*optioned)(const ReddoSkeletonEditorCfg *args);
    void (*buttoned)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonGhostsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonGhostsNs, checked, folded, looked, slid, optioned, buttoned);
EMBED_TABLE_STORAGE ReddoSkeletonGhostsNs reddo_skeleton_ghosts EMBED_UNUSED = {
    .checked = reddo_skeleton_ghosts_checked,
    .folded = reddo_skeleton_ghosts_folded,
    .looked = reddo_skeleton_ghosts_looked,
    .slid = reddo_skeleton_ghosts_slid,
    .optioned = reddo_skeleton_ghosts_optioned,
    .buttoned = reddo_skeleton_ghosts_buttoned,
};

// The Problems view of Spine 4.3. The first call gives the row of the tree of the problem `at` of the list,
// REDDO2D_NONE for none. It makes the skin of an attachment the active one where the tree does not have the attachment.
// In animate mode a problem of a folder gives no row, as in Spine (skeleton_editor.c)
unsigned int reddo_skeleton_problems_found(const ReddoSkeletonEditorCfg *args);
// The fix of the problem `at` in the view `key`, and then the fix of each problem that has one, each as one step of
// undo. 1 where the text changed
int reddo_skeleton_problems_fixed(const ReddoSkeletonEditorCfg *args);
int reddo_skeleton_problems_mended(const ReddoSkeletonEditorCfg *args);
// the list moved by `rows` rows, from its first problem to its last
void reddo_skeleton_problems_scrolled(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    unsigned int (*found)(const ReddoSkeletonEditorCfg *args);
    int (*fixed)(const ReddoSkeletonEditorCfg *args);
    int (*mended)(const ReddoSkeletonEditorCfg *args);
    void (*scrolled)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonProblemsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonProblemsNs, found, fixed, mended, scrolled);
EMBED_TABLE_STORAGE ReddoSkeletonProblemsNs reddo_skeleton_problems EMBED_UNUSED = {
    .found = reddo_skeleton_problems_found,
    .fixed = reddo_skeleton_problems_fixed,
    .mended = reddo_skeleton_problems_mended,
    .scrolled = reddo_skeleton_problems_scrolled,
};

// the track `at` made the active track of the Preview
void reddo_skeleton_preview_tracked(const ReddoSkeletonEditorCfg *args);
// The animation `at` set on the active track, or the track emptied where it plays that animation. 1, or 0 where the
// Preview does not read or the animation is past the table
int reddo_skeleton_preview_animated(const ReddoSkeletonEditorCfg *args);
// the track `at` emptied over its Mix. 1, or 0 for a track past the table
int reddo_skeleton_preview_cleared(const ReddoSkeletonEditorCfg *args);
// The slider `at` of the active track put at `place`, inside its range, and kept for a drag. 1, or 0 for a slider
// past the table
int reddo_skeleton_preview_valued(const ReddoSkeletonEditorCfg *args);
// the switch `at` of the active track turned on or off
void reddo_skeleton_preview_switched(const ReddoSkeletonEditorCfg *args);
// the list of animations of the Preview moved by `rows` rows, from its first animation to its last
void reddo_skeleton_preview_scrolled(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*tracked)(const ReddoSkeletonEditorCfg *args);
    int (*animated)(const ReddoSkeletonEditorCfg *args);
    int (*cleared)(const ReddoSkeletonEditorCfg *args);
    int (*valued)(const ReddoSkeletonEditorCfg *args);
    void (*switched)(const ReddoSkeletonEditorCfg *args);
    void (*scrolled)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonPreviewNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPreviewNs, tracked, animated, cleared, valued, switched, scrolled);
EMBED_TABLE_STORAGE ReddoSkeletonPreviewNs reddo_skeleton_preview EMBED_UNUSED = {

    .tracked = reddo_skeleton_preview_tracked,
    .animated = reddo_skeleton_preview_animated,
    .cleared = reddo_skeleton_preview_cleared,
    .valued = reddo_skeleton_preview_valued,
    .switched = reddo_skeleton_preview_switched,
    .scrolled = reddo_skeleton_preview_scrolled,
};

#endif
