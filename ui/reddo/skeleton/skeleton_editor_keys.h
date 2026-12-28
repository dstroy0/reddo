// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_editor_keys.h: the calls of the skeleton editor (skeleton_editor.h) for the Dopesheet, the Graph and the
// keys
#ifndef REDDO_SKELETON_EDITOR_KEYS_H
#define REDDO_SKELETON_EDITOR_KEYS_H
#include "skeleton_editor_bone.h"
#include "skeleton_shown.h"

// the calls of the Dopesheet of the skeleton editor
typedef struct
{
    int (*framed)(const ReddoSkeletonEditorCfg *args);
    void (*expanded)(const ReddoSkeletonEditorCfg *args);
    unsigned long long (*keyed)(const ReddoSkeletonEditorCfg *args);
    void (*scrolled)(const ReddoSkeletonEditorCfg *args);
    void (*all)(const ReddoSkeletonEditorCfg *args);
    int (*held)(const ReddoSkeletonEditorCfg *args);
    void (*boxed)(const ReddoSkeletonEditorCfg *args);
    int (*swept)(const ReddoSkeletonEditorCfg *args);
    int (*deleted)(const ReddoSkeletonEditorCfg *args);
    void (*shift_turned)(const ReddoSkeletonEditorCfg *args);
    void (*offset_turned)(const ReddoSkeletonEditorCfg *args);
    void (*adjust_turned)(const ReddoSkeletonEditorCfg *args);
    void (*zoomed)(const ReddoSkeletonEditorCfg *args);
    void (*pan_held)(const ReddoSkeletonEditorCfg *args);
    int (*panned)(const ReddoSkeletonEditorCfg *args);
    int (*stretched)(const ReddoSkeletonEditorCfg *args);
    void (*current_turned)(const ReddoSkeletonEditorCfg *args);
    void (*setting_turned)(const ReddoSkeletonEditorCfg *args);
    void (*setting_set)(const ReddoSkeletonEditorCfg *args);
    int (*setting)(const ReddoSkeletonEditorCfg *args);
    int (*edged)(const ReddoSkeletonEditorCfg *args);
    void (*previous)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonSheetNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSheetNs, framed, expanded, keyed, scrolled, all, held, boxed, swept, deleted,
                   shift_turned, offset_turned, adjust_turned, zoomed, pan_held, panned, stretched, current_turned,
                   setting_turned, setting_set, setting, edged, previous);
EMBED_TABLE_STORAGE ReddoSkeletonSheetNs reddo_skeleton_sheet EMBED_UNUSED = {
    .framed = reddo_skeleton_sheet_framed,
    .expanded = reddo_skeleton_sheet_expanded,
    .keyed = reddo_skeleton_sheet_keyed,
    .scrolled = reddo_skeleton_sheet_scrolled,
    .all = reddo_skeleton_sheet_all,
    .held = reddo_skeleton_sheet_held,
    .boxed = reddo_skeleton_sheet_boxed,
    .swept = reddo_skeleton_sheet_swept,
    .deleted = reddo_skeleton_sheet_deleted,
    .shift_turned = reddo_skeleton_sheet_shift_turned,
    .offset_turned = reddo_skeleton_sheet_offset_turned,
    .adjust_turned = reddo_skeleton_sheet_adjust_turned,
    .zoomed = reddo_skeleton_sheet_zoomed,
    .pan_held = reddo_skeleton_sheet_pan_held,
    .panned = reddo_skeleton_sheet_panned,
    .stretched = reddo_skeleton_sheet_stretched,
    .current_turned = reddo_skeleton_sheet_current_turned,
    .setting_turned = reddo_skeleton_sheet_setting_turned,
    .setting_set = reddo_skeleton_sheet_setting_set,
    .setting = reddo_skeleton_sheet_setting,
    .edged = reddo_skeleton_sheet_edged,
    .previous = reddo_skeleton_sheet_previous,
};

// Auto Key turned on where it is off, and off where it is on
void reddo_skeleton_key_automatic(const ReddoSkeletonEditorCfg *args);
// The key button of the tool `tool` used. The bone whose statement holds the cursor keys that tool at the frame on
// show, with its values there. With `every`, each transform tool takes a key. 1 where the text changed
int reddo_skeleton_key_set(const ReddoSkeletonEditorCfg *args);
// Key Constrained of Spine: a key of each selected bone at the frame on show, with its values after the constraints. A
// tool whose values no constraint changed takes no key. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_key_constrained(const ReddoSkeletonEditorCfg *args);
// K of Spine: a key of each change at the frame on show, as one step of undo. 1 where the text changed
int reddo_skeleton_key_changes(const ReddoSkeletonEditorCfg *args);
// Key shown of Spine: a key at the frame on show of each tool of a bone whose timeline has a key on show. The keys on
// show are those of the curves of the Graph, or of the rows of the Dopesheet. The keys are one step of undo. 1 where
// the text changed
int reddo_skeleton_key_shown(const ReddoSkeletonEditorCfg *args);
// Key Shown Hold of Spine: the keys of Key shown, where a new key can have the values of the key before it. The curve
// from that key is then linear, and thus the value holds between the two. All of it is one step of undo. 1 where the
// text changed
int reddo_skeleton_key_shown_hold(const ReddoSkeletonEditorCfg *args);
// The key button of the mesh, the path, the `boundingbox` or the clip of the row `at` of the tree used, as Spine keys a
// deform. Its change that no key holds takes the key, else its vertices at the frame on show. Its `slot` must show it
// there. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_key_deformed(const ReddoSkeletonEditorCfg *args);
// The key button of the bone of the row `at` of the tree used. Each change of its transform that no key holds takes a
// key. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_key_boned(const ReddoSkeletonEditorCfg *args);

// the calls of the keys of the skeleton editor
typedef struct
{
    void (*automatic)(const ReddoSkeletonEditorCfg *args);
    int (*set)(const ReddoSkeletonEditorCfg *args);
    int (*changes)(const ReddoSkeletonEditorCfg *args);
    int (*shown)(const ReddoSkeletonEditorCfg *args);
    int (*deformed)(const ReddoSkeletonEditorCfg *args);
    int (*boned)(const ReddoSkeletonEditorCfg *args);
    int (*constrained)(const ReddoSkeletonEditorCfg *args);
    int (*shown_hold)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonKeyNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonKeyNs, automatic, set, changes, shown, deformed, boned, constrained, shown_hold);
EMBED_TABLE_STORAGE ReddoSkeletonKeyNs reddo_skeleton_key EMBED_UNUSED = {
    .automatic = reddo_skeleton_key_automatic,
    .set = reddo_skeleton_key_set,
    .changes = reddo_skeleton_key_changes,
    .shown = reddo_skeleton_key_shown,
    .deformed = reddo_skeleton_key_deformed,
    .boned = reddo_skeleton_key_boned,
    .constrained = reddo_skeleton_key_constrained,
    .shown_hold = reddo_skeleton_key_shown_hold,
};

// The view `at` put on show at the foot, REDDO_SKELETON_EDITOR_DOPESHEET or REDDO_SKELETON_EDITOR_GRAPH. The Graph
// reads its rows from the text of the view
void reddo_skeleton_graph_tabbed(const ReddoSkeletonEditorCfg *args);
// The dot of the row `at` of the Graph turned on where it is off, and off where it is on. The dot of a record turns
// each of its curves, and the dot of the overview each curve of the Graph. With `every` at 1, each dot from the last
// one that a press turned to the row `at` goes on
void reddo_skeleton_graph_dotted(const ReddoSkeletonEditorCfg *args);
// Frame of Spine: the plot fitted to the selected keys of the curves whose dot is on. Where those curves hold no
// selected key, it fits them whole
void reddo_skeleton_graph_framed(const ReddoSkeletonEditorCfg *args);
// Auto turned on where it is off, and off where it is on. Auto fits the plot to the curves at each read
void reddo_skeleton_graph_automatic(const ReddoSkeletonEditorCfg *args);
// The arrow under frame 0 of the Graph: the plot moves a quarter of its frames to the right, so that more room
// stands before frame 0. Auto goes off
void reddo_skeleton_graph_before(const ReddoSkeletonEditorCfg *args);
// The axis `at` of a drag of keys turned on where it is off, and off where it is on. The axis is
// REDDO_SKELETON_GRAPH_LEFT_RIGHT or REDDO_SKELETON_GRAPH_UP_DOWN, as the axes buttons of Spine. One axis stays on at
// least
void reddo_skeleton_graph_axis_turned(const ReddoSkeletonEditorCfg *args);
// Snapping turned on where it is off, and off where it is on
void reddo_skeleton_graph_snapping_turned(const ReddoSkeletonEditorCfg *args);
// The handle mode of Spine set to `at`, 0 for Value and 1 for Shape. A move and a scale of keys keep the handles of
// each key by it. Another number changes nothing
void reddo_skeleton_graph_handle_moded(const ReddoSkeletonEditorCfg *args);
// Store of Spine: the body of the active animation and each of its curves kept. The Graph draws the kept curves
// behind the curves on show. Where the store holds, Store lets it go. 1, or 0 where no animation is active
int reddo_skeleton_graph_stored(const ReddoSkeletonEditorCfg *args);
// Swap of Spine: the body in the store put in place of the body of the active animation, as one step of undo. The
// store keeps the body that it replaced. 1 where the text changed, and 0 where the store holds no body of the active
// animation
int reddo_skeleton_graph_swapped(const ReddoSkeletonEditorCfg *args);
// A press of the Favor slider of Spine, which holds the selected keys of the curves on show for a drag. A press over
// other keys, or over keys that an edit moved, puts the slider at its middle first. 1 where the slider holds keys
int reddo_skeleton_favor_grabbed(const ReddoSkeletonEditorCfg *args);
// The Favor slider moved to `x`, -1 at its left end and 1 at its right end, with a place past an end as an overshoot.
// Each key of the slider takes its value at that place, and a drag is one step of undo. 1 where the text changed
int reddo_skeleton_favor_moved(const ReddoSkeletonEditorCfg *args);
// the mode of the Favor slider set to `at`, REDDO_SKELETON_FAVOR_*, with the slider at its middle
void reddo_skeleton_favor_moded(const ReddoSkeletonEditorCfg *args);
// The heart of Spine: the Favor slider at its middle, with the keys where they are. The next press takes them again
void reddo_skeleton_favor_centered(const ReddoSkeletonEditorCfg *args);
// Lock of Spine turned in the view on show at the foot. A lock keeps the records of that view while the cursor of the
// text moves. An unlock shows the records of the cursor again
void reddo_skeleton_rows_locked(const ReddoSkeletonEditorCfg *args);
// Refresh of Spine: the view on show at the foot shows the records of the cursor of the text, and a lock stays
void reddo_skeleton_rows_refreshed(const ReddoSkeletonEditorCfg *args);
// Select of Spine: the line from 1 of the statement of the first record on show in the view at the foot. The cursor
// of the text goes there. 0 where no record is on show
unsigned long long reddo_skeleton_rows_selected(const ReddoSkeletonEditorCfg *args);
// Ctrl+A in the Graph: the selection takes each key of the curve of the last press on a key or a handle. Where the
// selection holds each of them, or no curve on show has a press, the selection takes each key on show
void reddo_skeleton_rows_all(const ReddoSkeletonEditorCfg *args);
// A press on the name of the row `at` of the view at the foot, which holds the row for a drag as in Spine. 1 where the
// row is that of a bone, or 0 where it holds no row
int reddo_skeleton_rows_held(const ReddoSkeletonEditorCfg *args);
// The row of the hold moved with the pointer to `row_place`, in rows down from the first name on show. The bone takes
// the place under the pointer with each row of its own. 1, or 0 with no hold
int reddo_skeleton_rows_dragged(const ReddoSkeletonEditorCfg *args);
// The hold ended. The line of the statement of its bone, or 0 where the row moved or no row has a hold
unsigned int reddo_skeleton_rows_dropped(const ReddoSkeletonEditorCfg *args);
// the bits of the filter `at` of REDDO_SKELETON_FILTER_*, Filter and Reset of the menu after them with none
unsigned int reddo_skeleton_filter_bits(const ReddoSkeletonEditorCfg *args);
// the menu of the filters of the view on show at the foot opened, or closed where it is open
void reddo_skeleton_filter_opened(const ReddoSkeletonEditorCfg *args);
// the menu of the filters closed
void reddo_skeleton_filter_closed(const ReddoSkeletonEditorCfg *args);
// The filter `at` picked alone, or turned in the mask where `adds` is 1, as Ctrl or Shift does. The filters go on
void reddo_skeleton_filter_picked(const ReddoSkeletonEditorCfg *args);
// the filters of the view on show at the foot turned on or off
void reddo_skeleton_filter_turned(const ReddoSkeletonEditorCfg *args);
// Reset of Spine: each filter in the mask of the view on show at the foot
void reddo_skeleton_filter_reset(const ReddoSkeletonEditorCfg *args);
// The plot zoomed by `rows` turns of the wheel round the frame `x` and the value `y`, both axes by the same amount. A
// turn down zooms out
void reddo_skeleton_graph_zoomed(const ReddoSkeletonEditorCfg *args);
// the first row of the Graph on show set to `at`, no further than its last row
void reddo_skeleton_graph_scrolled(const ReddoSkeletonEditorCfg *args);
// A press of the right button at the place `x`, `y` begins a hold of the plot. A place is a share of the plot, across
// from its left and up from its foot. With `on`, the hold is that of the names, and `row_place` is the place down them
// in rows. The hold ends at the release of the editor (reddo_skeleton_editor.released)
void reddo_skeleton_graph_held(const ReddoSkeletonEditorCfg *args);
// The plot of the hold moved with the pointer to the place `x`, `y`, as the right drag of Spine pans it. A hold of the
// names moves the rows by whole rows to `row_place`. 1, or 0 with no hold
int reddo_skeleton_graph_panned(const ReddoSkeletonEditorCfg *args);
// The plot of the hold zoomed round the place of the press, as Alt with the right drag of Spine zooms it. Each axis
// zooms by the move of the pointer along it, and a move to the right or up zooms in. A hold of the names moves the rows
// as `panned` does. 1, or 0 with no hold
int reddo_skeleton_graph_stretched(const ReddoSkeletonEditorCfg *args);
// A press on the key `at` of the Graph. It selects the key and shows its frame, as a press in the Dopesheet does. With
// `adds` the key joins the selection, or leaves it. The answer is the line of its statement from 1, 0 for no key
unsigned long long reddo_skeleton_graph_keyed(const ReddoSkeletonEditorCfg *args);
// A drag of the selected keys begun at the frame `x` and the value `y` of the plot, on the key `at` of the Graph. Each
// curve on show of a selected key goes into the drag, and the key `at` takes its snaps. 1, or 0 where it takes none
int reddo_skeleton_graph_grabbed(const ReddoSkeletonEditorCfg *args);
// A drag of the handle `handle` of the bezier of the key `at` of the Graph, begun at the frame `x` and the value `y`.
// The handle 0 goes out of the key, and the handle 1 goes into the next key. A key outside the selection becomes the
// selection. The other handle of the same key turns into one line with the handle, unless that key is separate.
// With `separates`, as Alt gives it, that key becomes separate first. 1, or 0 where the key has no handles
int reddo_skeleton_graph_handled(const ReddoSkeletonEditorCfg *args);
// A drag of the edge `at` of the box of the selected keys of the Graph, begun at the frame `x`. The edge 0 is its
// left, and the edge 1 its right. The moves scale each selected key in time from the other edge, by whole frames of the
// edge unless free. An edge past the other edge puts the keys in the other order. 1, or 0 where the keys stand at one
// frame
int reddo_skeleton_graph_edged(const ReddoSkeletonEditorCfg *args);
// A box of the plot begun at the frame `x` and the value `y`. Without `adds` the selection starts empty
void reddo_skeleton_graph_boxed(const ReddoSkeletonEditorCfg *args);
// The pointer at the frame `x` and the value `y` of the plot. A box takes it as its second corner. A drag moves its
// keys by whole frames, or with the pointer where `free` is 1, and each curve by the rise of the pointer. A handle
// follows the pointer, and its key takes a bezier of its own. 1 where the text changed. The drag and the box end at the
// release of the editor (reddo_skeleton_editor.released)
int reddo_skeleton_graph_moved(const ReddoSkeletonEditorCfg *args);
// A curve button of Spine: each selected key with a curve takes the curve `curve`, REDDO2D_CURVE_LINEAR, _STEPPED or
// _BEZIER, as one step of undo. A bezier takes the handles of a line, and a bezier again resets them so. 1 where the
// text changed
int reddo_skeleton_graph_curved(const ReddoSkeletonEditorCfg *args);
// A preset button of Spine: each selected key with a curve takes the preset `preset`, REDDO2D_DOPESHEET_AUTOMATIC to
// _EASE_IN, as one step of undo (dopesheet.h). 1 where the text changed
int reddo_skeleton_graph_shaped(const ReddoSkeletonEditorCfg *args);

// The pointer over the plot with no press: `at` is the row of the curve under it, and a place past the rows is none.
// `x` and `y` are its frame and its value. The curve becomes the context curve, as in Spine 4.3, and with none under
// the pointer the last one stays
void reddo_skeleton_graph_hovered(const ReddoSkeletonEditorCfg *args);
// the key `at` of the Graph deleted alone, as one step of undo: 1 where the text changed
int reddo_skeleton_graph_deleted(const ReddoSkeletonEditorCfg *args);

// the calls of the Graph of the skeleton editor
typedef struct
{
    void (*tabbed)(const ReddoSkeletonEditorCfg *args);
    void (*dotted)(const ReddoSkeletonEditorCfg *args);
    void (*framed)(const ReddoSkeletonEditorCfg *args);
    void (*automatic)(const ReddoSkeletonEditorCfg *args);
    void (*before)(const ReddoSkeletonEditorCfg *args);
    void (*axis_turned)(const ReddoSkeletonEditorCfg *args);
    void (*snapping_turned)(const ReddoSkeletonEditorCfg *args);
    void (*handle_moded)(const ReddoSkeletonEditorCfg *args);
    int (*stored)(const ReddoSkeletonEditorCfg *args);
    int (*swapped)(const ReddoSkeletonEditorCfg *args);
    void (*zoomed)(const ReddoSkeletonEditorCfg *args);
    void (*scrolled)(const ReddoSkeletonEditorCfg *args);
    void (*held)(const ReddoSkeletonEditorCfg *args);
    int (*panned)(const ReddoSkeletonEditorCfg *args);
    int (*stretched)(const ReddoSkeletonEditorCfg *args);
    unsigned long long (*keyed)(const ReddoSkeletonEditorCfg *args);
    int (*grabbed)(const ReddoSkeletonEditorCfg *args);
    void (*boxed)(const ReddoSkeletonEditorCfg *args);
    int (*moved)(const ReddoSkeletonEditorCfg *args);
    int (*handled)(const ReddoSkeletonEditorCfg *args);
    int (*edged)(const ReddoSkeletonEditorCfg *args);
    int (*curved)(const ReddoSkeletonEditorCfg *args);
    int (*shaped)(const ReddoSkeletonEditorCfg *args);
    int (*deleted)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonGraphNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonGraphNs, tabbed, dotted, framed, automatic, before, axis_turned, snapping_turned,
                   handle_moded, stored, swapped, zoomed, scrolled, held, panned, stretched, keyed, grabbed, boxed,
                   moved, handled, edged, curved, shaped, deleted);
EMBED_TABLE_STORAGE ReddoSkeletonGraphNs reddo_skeleton_graph EMBED_UNUSED = {
    .tabbed = reddo_skeleton_graph_tabbed,
    .dotted = reddo_skeleton_graph_dotted,
    .framed = reddo_skeleton_graph_framed,
    .automatic = reddo_skeleton_graph_automatic,
    .before = reddo_skeleton_graph_before,
    .axis_turned = reddo_skeleton_graph_axis_turned,
    .snapping_turned = reddo_skeleton_graph_snapping_turned,
    .handle_moded = reddo_skeleton_graph_handle_moded,
    .stored = reddo_skeleton_graph_stored,
    .swapped = reddo_skeleton_graph_swapped,
    .zoomed = reddo_skeleton_graph_zoomed,
    .scrolled = reddo_skeleton_graph_scrolled,
    .held = reddo_skeleton_graph_held,
    .panned = reddo_skeleton_graph_panned,
    .stretched = reddo_skeleton_graph_stretched,
    .keyed = reddo_skeleton_graph_keyed,
    .grabbed = reddo_skeleton_graph_grabbed,
    .boxed = reddo_skeleton_graph_boxed,
    .moved = reddo_skeleton_graph_moved,
    .handled = reddo_skeleton_graph_handled,
    .edged = reddo_skeleton_graph_edged,
    .curved = reddo_skeleton_graph_curved,
    .shaped = reddo_skeleton_graph_shaped,
    .deleted = reddo_skeleton_graph_deleted,
};

// the Favor slider of the Graph
typedef struct
{
    int (*grabbed)(const ReddoSkeletonEditorCfg *args);
    int (*moved)(const ReddoSkeletonEditorCfg *args);
    void (*moded)(const ReddoSkeletonEditorCfg *args);
    void (*centered)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonFavorNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonFavorNs, grabbed, moved, moded, centered);
EMBED_TABLE_STORAGE ReddoSkeletonFavorNs reddo_skeleton_favor EMBED_UNUSED = {
    .grabbed = reddo_skeleton_favor_grabbed,
    .moved = reddo_skeleton_favor_moved,
    .moded = reddo_skeleton_favor_moded,
    .centered = reddo_skeleton_favor_centered,
};

// the buttons that choose the records of the Graph and of the Dopesheet
typedef struct
{
    void (*locked)(const ReddoSkeletonEditorCfg *args);
    void (*refreshed)(const ReddoSkeletonEditorCfg *args);
    unsigned long long (*selected)(const ReddoSkeletonEditorCfg *args);
    void (*all)(const ReddoSkeletonEditorCfg *args);
    int (*held)(const ReddoSkeletonEditorCfg *args);
    int (*dragged)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*dropped)(const ReddoSkeletonEditorCfg *args);
    void (*hovered)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonRowsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonRowsNs, locked, refreshed, selected, all, held, dragged, dropped, hovered);
EMBED_TABLE_STORAGE ReddoSkeletonRowsNs reddo_skeleton_rows EMBED_UNUSED = {
    .locked = reddo_skeleton_rows_locked,
    .refreshed = reddo_skeleton_rows_refreshed,
    .selected = reddo_skeleton_rows_selected,
    .all = reddo_skeleton_rows_all,
    .held = reddo_skeleton_rows_held,
    .dragged = reddo_skeleton_rows_dragged,
    .dropped = reddo_skeleton_rows_dropped,
    .hovered = reddo_skeleton_graph_hovered,
};

// the filters of the Graph and of the Dopesheet, and their menu
typedef struct
{
    unsigned int (*bits)(const ReddoSkeletonEditorCfg *args);
    void (*opened)(const ReddoSkeletonEditorCfg *args);
    void (*closed)(const ReddoSkeletonEditorCfg *args);
    void (*picked)(const ReddoSkeletonEditorCfg *args);
    void (*turned)(const ReddoSkeletonEditorCfg *args);
    void (*reset)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonFilterNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonFilterNs, bits, opened, closed, picked, turned, reset);
EMBED_TABLE_STORAGE ReddoSkeletonFilterNs reddo_skeleton_filter EMBED_UNUSED = {
    .bits = reddo_skeleton_filter_bits,
    .opened = reddo_skeleton_filter_opened,
    .closed = reddo_skeleton_filter_closed,
    .picked = reddo_skeleton_filter_picked,
    .turned = reddo_skeleton_filter_turned,
    .reset = reddo_skeleton_filter_reset,
};

// A press on a timeline, which holds `at`, REDDO_SKELETON_TIMELINE_*. A press on a ruler puts the frame on show at the
// column `place`. `control` is the floating pane of the press, for a press on one. 1 where a frame shows
// (skeleton_editor.c). The next calls are in that file too
int reddo_skeleton_timeline_held(const ReddoSkeletonEditorCfg *args);
// The frame on show at the column `place` in a scrub. With Repeat on, a scrub that began on a frame of the animation
// goes on from its first frame past its last one. 1 while a press holds
int reddo_skeleton_timeline_scrubbed(const ReddoSkeletonEditorCfg *args);
// the zoom of the columns from the share `place` of the slider in the pane `control`, round the middle of the ruler
void reddo_skeleton_timeline_slid(const ReddoSkeletonEditorCfg *args);
// Zoom Keys of Spine: the columns from the first key to the last one across the ruler
void reddo_skeleton_timeline_fitted(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*held)(const ReddoSkeletonEditorCfg *args);
    int (*scrubbed)(const ReddoSkeletonEditorCfg *args);
    void (*slid)(const ReddoSkeletonEditorCfg *args);
    void (*fitted)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonTimelineNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTimelineNs, held, scrubbed, slid, fitted);
EMBED_TABLE_STORAGE ReddoSkeletonTimelineNs reddo_skeleton_timeline EMBED_UNUSED = {
    .held = reddo_skeleton_timeline_held,
    .scrubbed = reddo_skeleton_timeline_scrubbed,
    .slid = reddo_skeleton_timeline_slid,
    .fitted = reddo_skeleton_timeline_fitted,
};

// The property `at` of each selected bone turned on or off, one of REDDO_SKELETON_BONE_*, as the bone of the cursor
// turns. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_bone_keys_turned(const ReddoSkeletonEditorCfg *args);

// Inherit of each selected bone keyed at the frame on show, as one step of undo. 1 where the text changed
// (skeleton_editor.c)
int reddo_skeleton_bone_keys_keyed(const ReddoSkeletonEditorCfg *args);

// Separate of the tool `tool` turned on or off for each selected bone, as the bone of the cursor turns. Its keys in the
// active animation change as one step of undo. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_bone_keys_separated(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    int (*turned)(const ReddoSkeletonEditorCfg *args);
    int (*keyed)(const ReddoSkeletonEditorCfg *args);
    int (*separated)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonBoneKeysNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonBoneKeysNs, turned, keyed, separated);
EMBED_TABLE_STORAGE ReddoSkeletonBoneKeysNs reddo_skeleton_bone_keys EMBED_UNUSED = {
    .turned = reddo_skeleton_bone_keys_turned,
    .keyed = reddo_skeleton_bone_keys_keyed,
    .separated = reddo_skeleton_bone_keys_separated,
};

// the clipboard of the keys
typedef struct
{
    int (*copied)(const ReddoSkeletonEditorCfg *args);
    int (*cut)(const ReddoSkeletonEditorCfg *args);
    int (*pasted)(const ReddoSkeletonEditorCfg *args);
    int (*pasted_hold)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonClipNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonClipNs, copied, cut, pasted, pasted_hold);
EMBED_TABLE_STORAGE ReddoSkeletonClipNs reddo_skeleton_clip EMBED_UNUSED = {
    .copied = reddo_skeleton_clip_copied,
    .cut = reddo_skeleton_clip_cut,
    .pasted = reddo_skeleton_clip_pasted,
    .pasted_hold = reddo_skeleton_clip_pasted_hold,
};

#endif
