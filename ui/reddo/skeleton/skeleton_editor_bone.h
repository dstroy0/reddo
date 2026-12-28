// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_editor_bone.h: the calls of the skeleton editor (skeleton_editor.h) for the tools on bones, slots, events
// and constraints
#ifndef REDDO_SKELETON_EDITOR_BONE_H
#define REDDO_SKELETON_EDITOR_BONE_H
#include "skeleton_shown.h"

// Each option of Compensation that the bits `at` of REDDO2D_COMPENSATE_* name turned on or off
// (skeleton_editor.c)
void reddo_skeleton_compensate_turned(const ReddoSkeletonEditorCfg *args);

// the call of Compensation
typedef struct
{
    void (*turned)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonCompensateNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonCompensateNs, turned);
EMBED_TABLE_STORAGE ReddoSkeletonCompensateNs reddo_skeleton_compensate EMBED_UNUSED = {
    .turned = reddo_skeleton_compensate_turned,
};

// Copy of Spine: the clipboard keeps the selected keys of the active animation, each with its statement and its
// curve. The text stays. 1, or 0 where the selection holds no key or the clipboard has no room
int reddo_skeleton_clip_copied(const ReddoSkeletonEditorCfg *args);
// Cut of Spine: a copy of the selected keys, then their delete as one step of undo. 1 where the text changed
int reddo_skeleton_clip_cut(const ReddoSkeletonEditorCfg *args);
// Paste of Spine: the keys of the clipboard put into the active animation at the frame on show. Each keeps its time
// from the first of them, and a key of the same timeline at that time goes. The pasted keys become the selection,
// as one step of undo. 1 where the text changed
int reddo_skeleton_clip_pasted(const ReddoSkeletonEditorCfg *args);
// Paste Keys Hold of Spine: the same paste. The curve from a key to a pasted key after it is then linear, where the two
// have one value. All of it is one step of undo. 1 where the text changed
int reddo_skeleton_clip_pasted_hold(const ReddoSkeletonEditorCfg *args);

// The field `at`, REDDO_SKELETON_FIELD_*, opened with its number selected. A box opens empty where the range has no
// such end
void reddo_skeleton_field_opened(const ReddoSkeletonEditorCfg *args);
// The `length` bytes of `text` typed into the open field. Digits go over the selection, or after the digits. Another
// byte, or digits past the room of the field, change nothing. 1 where a field is open, else 0
int reddo_skeleton_field_typed(const ReddoSkeletonEditorCfg *args);
// The key `name` pressed in the open field. Backspace erases, Enter or Tab puts the number, and Escape closes the
// field. The frame field shows its frame, and a box sets its end, or clears it where it is empty. A field of a tool
// puts its value, and an arrow key steps it. 0 where no field is open, 2 where a value changed, and else 1
int reddo_skeleton_field_key(const ReddoSkeletonEditorCfg *args);
// the open field closed with no change
void reddo_skeleton_field_closed(const ReddoSkeletonEditorCfg *args);
// Loop Start of Spine for `at` 0, and End for 1. The end goes to the frame on show, or clears where the range holds it
void reddo_skeleton_loop_set(const ReddoSkeletonEditorCfg *args);

// the fields of the bar of the Dopesheet and the ends of the loop range
typedef struct
{
    void (*opened)(const ReddoSkeletonEditorCfg *args);
    int (*typed)(const ReddoSkeletonEditorCfg *args);
    int (*key)(const ReddoSkeletonEditorCfg *args);
    void (*closed)(const ReddoSkeletonEditorCfg *args);
    void (*loop_set)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonFieldNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonFieldNs, opened, typed, key, closed, loop_set);
EMBED_TABLE_STORAGE ReddoSkeletonFieldNs reddo_skeleton_field EMBED_UNUSED = {
    .opened = reddo_skeleton_field_opened,
    .typed = reddo_skeleton_field_typed,
    .key = reddo_skeleton_field_key,
    .closed = reddo_skeleton_field_closed,
    .loop_set = reddo_skeleton_loop_set,
};

// A press on the number field `at` of the transform tools, at the height `y` in pixels. It opens the field, and a drag
// can begin there (skeleton_editor.c)
void reddo_skeleton_value_pressed(const ReddoSkeletonEditorCfg *args);
// 1 while a press holds a number field
int reddo_skeleton_value_held(const ReddoSkeletonEditorCfg *args);
// The drag of that field to the height `y` in pixels. Up makes the value greater. REDDO2D_EDIT_ANGLE in `keep`, for
// Shift, makes the steps smaller. The writes of one drag undo as one step. 1 where the bone changed
int reddo_skeleton_value_dragged(const ReddoSkeletonEditorCfg *args);
// The wheel turned `rows` rows over the field `at`, one step for a turn, with `keep` as for the drag. 1 where the bone
// changed
int reddo_skeleton_value_turned(const ReddoSkeletonEditorCfg *args);
// The key `name` with no field open. An arrow key steps the value of the picked tool. Left and Right take
// the first number, and Up and Down the second. Shift makes the step smaller. Up moves the bone up the screen.
//
// 0 for another key, with no bone as the selection or with the Pose tool. 2 where the bone changed, and else 1
int reddo_skeleton_value_keyed(const ReddoSkeletonEditorCfg *args);
// Scale X Flip of Spine 4.3 for `at` 0, and Scale Y Flip for 1. The scale of each selected bone or attachment takes the
// other sign. 1 where the selection changed
int reddo_skeleton_value_flipped(const ReddoSkeletonEditorCfg *args);
// Bone Order Up of Spine 4.3 for `at` 0, and Bone Order Down for 1, in setup mode. Each selected bone draws one place
// later or earlier. 1 where the text changed
int reddo_skeleton_value_ordered(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*pressed)(const ReddoSkeletonEditorCfg *args);
    int (*held)(const ReddoSkeletonEditorCfg *args);
    int (*dragged)(const ReddoSkeletonEditorCfg *args);
    int (*turned)(const ReddoSkeletonEditorCfg *args);
    int (*keyed)(const ReddoSkeletonEditorCfg *args);
    int (*flipped)(const ReddoSkeletonEditorCfg *args);
    int (*ordered)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonValueNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonValueNs, pressed, held, dragged, turned, keyed, flipped, ordered);
EMBED_TABLE_STORAGE ReddoSkeletonValueNs reddo_skeleton_value EMBED_UNUSED = {
    .pressed = reddo_skeleton_value_pressed,
    .held = reddo_skeleton_value_held,
    .dragged = reddo_skeleton_value_dragged,
    .turned = reddo_skeleton_value_turned,
    .keyed = reddo_skeleton_value_keyed,
    .flipped = reddo_skeleton_value_flipped,
    .ordered = reddo_skeleton_value_ordered,
};

// The camera `at`, REDDO_SKELETON_CAMERA_*, at the zoom `zoom`, with the place `x`, `y` of the frame at its middle. A
// zoom of 0 fits the whole frame. A move of a pan gives its time `now_ms`, and each other call ends the momentum of the
// pan before (skeleton_editor.c)
void reddo_skeleton_camera_placed(const ReddoSkeletonEditorCfg *args);
// The pan released at the time `now_ms`. With Pan momentum on, a fast pan goes on for a moment. The time 0 is that of a
// new press, which ends the momentum (skeleton_editor.c)
void reddo_skeleton_camera_released(const ReddoSkeletonEditorCfg *args);
// the rulers of the viewport turned on or off (skeleton_editor.c)
void reddo_skeleton_camera_ruled(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*placed)(const ReddoSkeletonEditorCfg *args);
    void (*released)(const ReddoSkeletonEditorCfg *args);
    void (*ruled)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonCameraNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonCameraNs, placed, released, ruled);
EMBED_TABLE_STORAGE ReddoSkeletonCameraNs reddo_skeleton_camera EMBED_UNUSED = {
    .placed = reddo_skeleton_camera_placed,
    .released = reddo_skeleton_camera_released,
    .ruled = reddo_skeleton_camera_ruled,
};

// The viewport option `at` turned on or off: a kind times REDDO_SKELETON_OPTION_COLUMNS, and then the column
// (skeleton_editor.c)
void reddo_skeleton_options_turned(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*turned)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonOptionsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonOptionsNs, turned);
EMBED_TABLE_STORAGE ReddoSkeletonOptionsNs reddo_skeleton_options EMBED_UNUSED = {
    .turned = reddo_skeleton_options_turned,
};

// The part `at` of the color of the picked `slot` keyed at the frame on show, REDDO_SKELETON_SLOT_COLOR or _ALPHA. With
// Separate off, one key holds both. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_slot_keyed(const ReddoSkeletonEditorCfg *args);
// Tint Black of each selected `slot` turned on or off, with its color keys in each animation, as one step of undo. 1
// where the text changed (skeleton_editor.c)
int reddo_skeleton_slot_tinted(const ReddoSkeletonEditorCfg *args);
// The blend `at` of REDDO2D_BLEND_* given to each selected `slot`. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_slot_blended(const ReddoSkeletonEditorCfg *args);
// Separate of the color and the alpha of each selected `slot` turned on or off, for the active animation. 1 where the
// text changed (skeleton_editor.c)
int reddo_skeleton_slot_separated(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*keyed)(const ReddoSkeletonEditorCfg *args);
    int (*tinted)(const ReddoSkeletonEditorCfg *args);
    int (*blended)(const ReddoSkeletonEditorCfg *args);
    int (*separated)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonSlotNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSlotNs, keyed, tinted, blended, separated);
EMBED_TABLE_STORAGE ReddoSkeletonSlotNs reddo_skeleton_slot EMBED_UNUSED = {
    .keyed = reddo_skeleton_slot_keyed,
    .tinted = reddo_skeleton_slot_tinted,
    .blended = reddo_skeleton_slot_blended,
    .separated = reddo_skeleton_slot_separated,
};

// New Event of Spine in the text of the view `key`, as one step of undo. The new event becomes the pick. With a file
// under Audio as the pick, the event takes the name and the path of the file. The answer is the line of its statement
// from 1, or 0 where the text does not change (skeleton_editor.c)
unsigned int reddo_skeleton_event_made(const ReddoSkeletonEditorCfg *args);
// The event of the row `at` of the tree keyed at the frame on show with its values on show. 1 where the text changed
// (skeleton_editor.c)
int reddo_skeleton_event_keyed(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    unsigned int (*made)(const ReddoSkeletonEditorCfg *args);
    int (*keyed)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonEventNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonEventNs, made, keyed);
EMBED_TABLE_STORAGE ReddoSkeletonEventNs reddo_skeleton_event EMBED_UNUSED = {
    .made = reddo_skeleton_event_made,
    .keyed = reddo_skeleton_event_keyed,
};

// A press on the row `at` of the properties of the picked constraint: a check, the word `to` of a choice, Match, or
// Link sliders. Reset and Reset All bring the physics of the viewport and of the Preview to rest. Simulate and
// Deterministic turn how the viewport takes the physics. 1 where the text changed (skeleton_editor.c). The next three
// are in that file too
int reddo_skeleton_constraint_pressed(const ReddoSkeletonEditorCfg *args);
// The check `at` of the physics of the viewport turned, REDDO_SKELETON_PHYSICS_SIMULATE or
// REDDO_SKELETON_PHYSICS_DETERMINISTIC
void reddo_skeleton_constraint_switched(const ReddoSkeletonEditorCfg *args);
// The bones or the target of the name in the row `at`. The bones become the selection. The answer is the line of the
// first one from 1, 0 for none
unsigned long long reddo_skeleton_constraint_named(const ReddoSkeletonEditorCfg *args);
// The timeline of the row `at` keyed at the frame on show with its values on show. 1 where the text changed
int reddo_skeleton_constraint_keyed(const ReddoSkeletonEditorCfg *args);
// Global of the row `at` turned in the statement. 1 where the text changed
int reddo_skeleton_constraint_globaled(const ReddoSkeletonEditorCfg *args);
// A wire of the grid of the picked transform constraint turned on or off, in setup mode. It goes from the
// property `at` of the target to the property `to` of the bones. 1 where the text changed (skeleton_step_grid.c)
int reddo_skeleton_constraint_mapped(const ReddoSkeletonEditorCfg *args);
// The constraint of the row `at` under Constraints put into the gap over the row `to`, in setup mode. The row after the
// last one of the group is the end of the list. The constraint goes into the folder of the gap, and `part` is the depth
// of the pointer there (skeleton_folder.h). 1 where the text changed (skeleton_editor.c). The next one is Reset, in
// that file too. With a folder as the pick, Reset takes the constraints of the folder alone
int reddo_skeleton_constraint_ordered(const ReddoSkeletonEditorCfg *args);
int reddo_skeleton_constraint_settled(const ReddoSkeletonEditorCfg *args);
// Copy of the settings of the picked constraint, 1 where there is one. With `on` 0 the copy goes, as another copy is
// newer. The paste gives them to each selected constraint of the same kind, with its bones, its target and its order
// kept. The answer is one of REDDO_SKELETON_PASTE_*: NONE with nothing copied, or whether the text changed
int reddo_skeleton_constraint_copied(const ReddoSkeletonEditorCfg *args);
#define REDDO_SKELETON_PASTE_NONE 0u
#define REDDO_SKELETON_PASTE_TAKEN 1u
#define REDDO_SKELETON_PASTE_WRITTEN 2u
unsigned int reddo_skeleton_constraint_pasted(const ReddoSkeletonEditorCfg *args);
// The row under Constraints of the annotation `to` of the row `at`, the count of the rows for none
// (skeleton_editor.c)
unsigned int reddo_skeleton_constraint_noted(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*pressed)(const ReddoSkeletonEditorCfg *args);
    void (*switched)(const ReddoSkeletonEditorCfg *args);
    unsigned long long (*named)(const ReddoSkeletonEditorCfg *args);
    int (*keyed)(const ReddoSkeletonEditorCfg *args);
    int (*globaled)(const ReddoSkeletonEditorCfg *args);
    int (*mapped)(const ReddoSkeletonEditorCfg *args);
    int (*ordered)(const ReddoSkeletonEditorCfg *args);
    int (*settled)(const ReddoSkeletonEditorCfg *args);
    int (*copied)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*pasted)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*noted)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonConstraintNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonConstraintNs, pressed, switched, named, keyed, globaled, mapped, ordered, settled,
                   copied, pasted, noted);
EMBED_TABLE_STORAGE ReddoSkeletonConstraintNs reddo_skeleton_constraint EMBED_UNUSED = {
    .pressed = reddo_skeleton_constraint_pressed,
    .switched = reddo_skeleton_constraint_switched,
    .named = reddo_skeleton_constraint_named,
    .keyed = reddo_skeleton_constraint_keyed,
    .globaled = reddo_skeleton_constraint_globaled,
    .mapped = reddo_skeleton_constraint_mapped,
    .ordered = reddo_skeleton_constraint_ordered,
    .settled = reddo_skeleton_constraint_settled,
    .copied = reddo_skeleton_constraint_copied,
    .pasted = reddo_skeleton_constraint_pasted,
    .noted = reddo_skeleton_constraint_noted,

};

// The `slot` of the row `at` under Draw Order put into the gap over the row `to`. The row after the last one is the end
// of the list. Setup mode
// writes the new order. Animate mode holds it as a change, or keys it with Auto Key. 1 where the text changed
// (skeleton_editor.c). The next three are in that file too
int reddo_skeleton_draw_order_placed(const ReddoSkeletonEditorCfg *args);
// 1 where the selection has a `slot`: the picked `slot`, or that of the picked attachment
int reddo_skeleton_draw_order_offered(const ReddoSkeletonEditorCfg *args);
// that `slot` moved by `steps` places toward the front, or toward the back below 0, as far as the list goes
int reddo_skeleton_draw_order_stepped(const ReddoSkeletonEditorCfg *args);
// The draw order on show keyed at the frame on show. With the row `at` a folder of slots, the key has the slots of the
// folder alone. 1 where the text changed
int reddo_skeleton_draw_order_keyed(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*placed)(const ReddoSkeletonEditorCfg *args);
    int (*offered)(const ReddoSkeletonEditorCfg *args);
    int (*stepped)(const ReddoSkeletonEditorCfg *args);
    int (*keyed)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonDrawOrderNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonDrawOrderNs, placed, offered, stepped, keyed);
EMBED_TABLE_STORAGE ReddoSkeletonDrawOrderNs reddo_skeleton_draw_order EMBED_UNUSED = {
    .placed = reddo_skeleton_draw_order_placed,
    .offered = reddo_skeleton_draw_order_offered,
    .stepped = reddo_skeleton_draw_order_stepped,
    .keyed = reddo_skeleton_draw_order_keyed,
};

// The pane `at` of REDDO_SKELETON_BONE_PANE_* opened, or closed where it is open (skeleton_editor.c). The next
// calls are in that file too
void reddo_skeleton_bone_color_opened(const ReddoSkeletonEditorCfg *args);
// The icon `name` given to each selected bone, empty for the shape of a bone. 1 where the text changed
int reddo_skeleton_bone_color_iconed(const ReddoSkeletonEditorCfg *args);
// A press on the part `at` of the picker, whether a press holds a part, and the move to the place `x`, `y` of the part.
// The place goes from 0 to 1 on each side. A press on the button of Icon holds the turn of the icon, and `x` is then
// the degrees since the press. The move answers 1 where the text changed
void reddo_skeleton_bone_color_pressed(const ReddoSkeletonEditorCfg *args);
int reddo_skeleton_bone_color_held(const ReddoSkeletonEditorCfg *args);
int reddo_skeleton_bone_color_dragged(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*opened)(const ReddoSkeletonEditorCfg *args);
    int (*iconed)(const ReddoSkeletonEditorCfg *args);
    void (*pressed)(const ReddoSkeletonEditorCfg *args);
    int (*held)(const ReddoSkeletonEditorCfg *args);
    int (*dragged)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonBoneColorNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonBoneColorNs, opened, iconed, pressed, held, dragged);
EMBED_TABLE_STORAGE ReddoSkeletonBoneColorNs reddo_skeleton_bone_color EMBED_UNUSED = {
    .opened = reddo_skeleton_bone_color_opened,
    .iconed = reddo_skeleton_bone_color_iconed,
    .pressed = reddo_skeleton_bone_color_pressed,
    .held = reddo_skeleton_bone_color_held,
    .dragged = reddo_skeleton_bone_color_dragged,
};

// The pane of Split of Spine opened for the selected bones, or closed (skeleton_editor.c). The next calls
// are in that file too
void reddo_skeleton_split_opened(const ReddoSkeletonEditorCfg *args);
void reddo_skeleton_split_closed(const ReddoSkeletonEditorCfg *args);
// the option `at` of REDDO2D_SPLIT_* turned on or off
void reddo_skeleton_split_turned(const ReddoSkeletonEditorCfg *args);
// The number `at` of REDDO_SKELETON_SPLIT_* at the share `place` of its slider, which the press then holds. A move goes
// to the slider of the press. The next answers 1 while a press holds one
void reddo_skeleton_split_slid(const ReddoSkeletonEditorCfg *args);
int reddo_skeleton_split_held(const ReddoSkeletonEditorCfg *args);
// The selected bones of the view `key` split as the pane has it, as one step of undo, and the pane closed. They stay
// the selection. The line of the bone on show from 1, or 0 where the text does not change
unsigned int reddo_skeleton_split_put(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*opened)(const ReddoSkeletonEditorCfg *args);
    void (*closed)(const ReddoSkeletonEditorCfg *args);
    void (*turned)(const ReddoSkeletonEditorCfg *args);
    void (*slid)(const ReddoSkeletonEditorCfg *args);
    int (*held)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*put)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonSplitNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSplitNs, opened, closed, turned, slid, held, put);
EMBED_TABLE_STORAGE ReddoSkeletonSplitNs reddo_skeleton_split EMBED_UNUSED = {
    .opened = reddo_skeleton_split_opened,
    .closed = reddo_skeleton_split_closed,
    .turned = reddo_skeleton_split_turned,
    .slid = reddo_skeleton_split_slid,
    .held = reddo_skeleton_split_held,
    .put = reddo_skeleton_split_put,
};

// Pixels of Spine turned on or off. While it is on, a tool puts a region at whole and half pixels alone
// (skeleton_editor.c)
void reddo_skeleton_pixels_turned(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*turned)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonPixelsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPixelsNs, turned);
EMBED_TABLE_STORAGE ReddoSkeletonPixelsNs reddo_skeleton_pixels EMBED_UNUSED = {
    .turned = reddo_skeleton_pixels_turned,
};

// Copy of Spine for the selection of the view `key`. The selected vertices go first, else the bones and the
// attachments, each with its values and its place in the world. 1, or 0 where the selection has none of them
// (skeleton_editor.c). The next three are in that file too
int reddo_skeleton_transform_copied(const ReddoSkeletonEditorCfg *args);
// The paste asked for. The pane of World and Local shows where the copy can go onto the selection. 1, or 0 where the
// last copy was of keys
int reddo_skeleton_transform_asked(const ReddoSkeletonEditorCfg *args);
// The copy put onto the selection of the view `key` in the axes `axes`, World or Local, and the pane closed. 1 where
// the selection changed
int reddo_skeleton_transform_pasted(const ReddoSkeletonEditorCfg *args);
// the pane of the paste closed with no paste
void reddo_skeleton_transform_closed(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*copied)(const ReddoSkeletonEditorCfg *args);
    int (*asked)(const ReddoSkeletonEditorCfg *args);
    int (*pasted)(const ReddoSkeletonEditorCfg *args);
    void (*closed)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonTransformNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTransformNs, copied, asked, pasted, closed);
EMBED_TABLE_STORAGE ReddoSkeletonTransformNs reddo_skeleton_transform EMBED_UNUSED = {
    .copied = reddo_skeleton_transform_copied,
    .asked = reddo_skeleton_transform_asked,
    .pasted = reddo_skeleton_transform_pasted,
    .closed = reddo_skeleton_transform_closed,
};

// The bone of the statement at the line `line`, from 1, selected (skeleton_editor.c). An attachment that its
// `slot` shows goes the same way. Where `adds` is 1, as Ctrl gives, it goes into the selection or out of it.
// Else one outside the selection becomes the whole selection, and a selected one keeps the selection.
//
// The answer is the line from 1 that the cursor of the text takes, and that is the line of the statement. Where the
// thing went out, it is the line of the first one in the selection, or 0 where the selection is empty
unsigned long long reddo_skeleton_bones_picked(const ReddoSkeletonEditorCfg *args);
// the selection of the bones ended
void reddo_skeleton_bones_cleared(const ReddoSkeletonEditorCfg *args);
// A box begun at `x`, `y` in the units of the pose. At the release it takes each bone whose origin is in it, and each
// attachment whose outline meets it. Where `adds` is 1, they join the selection. Else they become the whole selection.
// A box that did not go as far as `grip` takes nothing
void reddo_skeleton_bones_boxed(const ReddoSkeletonEditorCfg *args);
// the far corner of the box of the bones moved to `x`, `y`. 1, or 0 with no box
int reddo_skeleton_bones_swept(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    unsigned long long (*picked)(const ReddoSkeletonEditorCfg *args);
    void (*cleared)(const ReddoSkeletonEditorCfg *args);
    void (*boxed)(const ReddoSkeletonEditorCfg *args);
    int (*swept)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonBonesNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonBonesNs, picked, cleared, boxed, swept);
EMBED_TABLE_STORAGE ReddoSkeletonBonesNs reddo_skeleton_bones EMBED_UNUSED = {
    .picked = reddo_skeleton_bones_picked,
    .cleared = reddo_skeleton_bones_cleared,
    .boxed = reddo_skeleton_bones_boxed,
    .swept = reddo_skeleton_bones_swept,
};

// A press at `x`, `y` on the crosshair of the origin of Rotate and Scale, inside `grip` of it. A drag then moves the
// origin. 1, or 0 where the press is not on it (skeleton_editor.c)
int reddo_skeleton_origin_pressed(const ReddoSkeletonEditorCfg *args);
// The pointer moved to `x`, `y` with no press, and `at` is 1 where it is on the viewport (skeleton_editor.c)
void reddo_skeleton_origin_pointed(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*pressed)(const ReddoSkeletonEditorCfg *args);
    void (*pointed)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonOriginNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonOriginNs, pressed, pointed);
EMBED_TABLE_STORAGE ReddoSkeletonOriginNs reddo_skeleton_origin EMBED_UNUSED = {
    .pressed = reddo_skeleton_origin_pressed,
    .pointed = reddo_skeleton_origin_pointed,
};

// The numbers of the handles of Translate, Scale and Shear: the origin, the way of X and the way of Y, each x and y
#define REDDO_SKELETON_HANDLE_NUMBERS 6u

// A press on the handle `at`, 1 for X and 2 for Y. The tool that begins next follows the line of the handle until the
// release. 1, or 0 where no handles show (skeleton_editor.c)
int reddo_skeleton_handle_pressed(const ReddoSkeletonEditorCfg *args);
// the pointer moved onto the handle `at` with no press, or off the handles for 0 (skeleton_editor.c)
void reddo_skeleton_handle_pointed(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*pressed)(const ReddoSkeletonEditorCfg *args);
    void (*pointed)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonHandleNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonHandleNs, pressed, pointed);
EMBED_TABLE_STORAGE ReddoSkeletonHandleNs reddo_skeleton_handle EMBED_UNUSED = {
    .pressed = reddo_skeleton_handle_pressed,
    .pointed = reddo_skeleton_handle_pointed,
};

// The keys of a press of the Create tool. Alt of Spine puts the selected bone in a new place, and Shift keeps the
// parent as the selection
#define REDDO_SKELETON_CREATE_AGAIN 1u
#define REDDO_SKELETON_CREATE_KEEPS 2u

// A press of the Create tool at `x`, `y` in the view `key`, with the keys `keep`. It makes a bone under the selected
// bone, and the moves of the drag point the bone and give its length. The slots of the selected attachments go to the
// new bone, which takes the name of the first.
//
// The answer is the line from 1 of the selection.
// It is 0 in animate mode, or where the selection is no bone (skeleton_editor.c). The next two are in that file
// too
unsigned long long reddo_skeleton_bone_created(const ReddoSkeletonEditorCfg *args);
// A press at `x`, `y` on the tip of a selected bone, inside `grip` of it, in setup mode with Rotate, Translate or
// Scale. The drag then changes the length of each selected bone. 1, or 0 where the press is on none
int reddo_skeleton_bone_tipped(const ReddoSkeletonEditorCfg *args);
// the pointer moved to `x`, `y` with no press, and `at` is 1 where it is on the viewport
void reddo_skeleton_bone_pointed(const ReddoSkeletonEditorCfg *args);
// Attachment Hover of Spine 4.3 down for `on` 1, and up for 0. While it is down, the pointer takes attachments with
// bones as the selection. 1 where that changed (skeleton_editor.c)
int reddo_skeleton_bone_hovers(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    unsigned long long (*created)(const ReddoSkeletonEditorCfg *args);
    int (*tipped)(const ReddoSkeletonEditorCfg *args);
    void (*pointed)(const ReddoSkeletonEditorCfg *args);
    int (*hovers)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonBoneNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonBoneNs, created, tipped, pointed, hovers);
EMBED_TABLE_STORAGE ReddoSkeletonBoneNs reddo_skeleton_bone EMBED_UNUSED = {
    .created = reddo_skeleton_bone_created,
    .tipped = reddo_skeleton_bone_tipped,
    .pointed = reddo_skeleton_bone_pointed,
    .hovers = reddo_skeleton_bone_hovers,
};

// A press at `x`, `y` on a position handle of the selected path, inside `grip` of it. The drag then moves the position
// of its constraint along the path. 1, or 0 where the press is on none (skeleton_editor.c)
int reddo_skeleton_position_pressed(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*pressed)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonPositionNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPositionNs, pressed);
EMBED_TABLE_STORAGE ReddoSkeletonPositionNs reddo_skeleton_position EMBED_UNUSED = {
    .pressed = reddo_skeleton_position_pressed,
};

#endif
