// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_editor_mesh.h: the calls of the skeleton editor (skeleton_editor.h) for meshes, paths, vertices and weights
#ifndef REDDO_SKELETON_EDITOR_MESH_H
#define REDDO_SKELETON_EDITOR_MESH_H
#include "skeleton_editor_tree.h"
#include "skeleton_shown.h"

// The answer on the pane of the image resize for the view `key`: Yes for `at` 1, and No for 0. Yes scales the texture
// coordinates of the mesh. Its statement takes the new size of the image with each answer, as one step of undo. The
// line of the statement from 1, or 0 where the pane does not show (skeleton_editor.c)
unsigned int reddo_skeleton_resize_answered(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    unsigned int (*answered)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonResizeNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonResizeNs, answered);
EMBED_TABLE_STORAGE ReddoSkeletonResizeNs reddo_skeleton_resize EMBED_UNUSED = {
    .answered = reddo_skeleton_resize_answered,
};

// Mesh of Spine for the picked attachment of the view `key`, in setup mode. A region of an image becomes a mesh, and a
// mesh becomes a region, as one step of undo. The line of the attachment from 1, or 0 where the text does not change
// (skeleton_editor.c)
unsigned int reddo_skeleton_mesh_turned(const ReddoSkeletonEditorCfg *args);
// Edit Mesh of Spine turned on or off for the picked mesh. It goes on with the Modify tool and no selected vertex
// (skeleton_editor.c)
void reddo_skeleton_mesh_edited(const ReddoSkeletonEditorCfg *args);
// The word `at` of Edit Mesh pressed, from REDDO_SKELETON_MESH_MODIFY on. A tool becomes the tool, and an option turns.
// New begins a new hull, and closes it where it is on. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_mesh_picked(const ReddoSkeletonEditorCfg *args);
// the next tool of Edit Mesh, as the right press of Spine gives it. New ends
void reddo_skeleton_mesh_switched(const ReddoSkeletonEditorCfg *args);
// A press in Edit Mesh at `x`, `y` in the units of the pose, with `at` presses in a row. `adds` is 1 for Ctrl, and
// `keep` has REDDO2D_EDIT_ANGLE for Shift. The answer is a REDDO_SKELETON_PATH_* value
unsigned int reddo_skeleton_mesh_pressed(const ReddoSkeletonEditorCfg *args);
// the selected vertices of Edit Mesh deleted. 1 where the text changed
int reddo_skeleton_mesh_deleted(const ReddoSkeletonEditorCfg *args);
// Reset of the properties of a mesh: its vertices go where their UVs lie on the image, with no weights and no deform
// keys. 1 where the text changed
int reddo_skeleton_mesh_reset(const ReddoSkeletonEditorCfg *args);
// Freeze of the properties of a mesh: its rotation goes to 0 and its scale to 1, and its vertices stay. 1 where the
// text changed (skeleton_editor.c)
int reddo_skeleton_mesh_frozen(const ReddoSkeletonEditorCfg *args);
// Wireframe of the picked mesh turned. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_mesh_wired(const ReddoSkeletonEditorCfg *args);
// `New Linked Mesh` of Spine for the picked mesh or linked mesh of the view `key`, as one step of undo. The linked mesh
// is the selection. The line of its statement from 1, or 0 where the text does not change
// (skeleton_editor.c)
unsigned int reddo_skeleton_mesh_linked(const ReddoSkeletonEditorCfg *args);
// Inherit timelines of the picked linked mesh turned. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_mesh_inherited(const ReddoSkeletonEditorCfg *args);
// A press on the part `at` of the settings of Trace: a setting, or REDDO_SKELETON_TRACE_REFRESH. A press on a setting
// begins its drag at the share `place`, from 0 to 1. 1 where the text changed (skeleton_editor.c)
int reddo_skeleton_mesh_traced(const ReddoSkeletonEditorCfg *args);
// The setting of the drag moved to the share `place`, and the hull made again. 1 where the text changed
// (skeleton_editor.c)
int reddo_skeleton_mesh_valued(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    unsigned int (*turned)(const ReddoSkeletonEditorCfg *args);
    void (*edited)(const ReddoSkeletonEditorCfg *args);
    int (*picked)(const ReddoSkeletonEditorCfg *args);
    void (*switched)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*pressed)(const ReddoSkeletonEditorCfg *args);
    int (*deleted)(const ReddoSkeletonEditorCfg *args);
    int (*reset)(const ReddoSkeletonEditorCfg *args);
    int (*frozen)(const ReddoSkeletonEditorCfg *args);
    int (*wired)(const ReddoSkeletonEditorCfg *args);
    int (*traced)(const ReddoSkeletonEditorCfg *args);
    int (*valued)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*linked)(const ReddoSkeletonEditorCfg *args);
    int (*inherited)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonMeshNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonMeshNs, turned, edited, picked, switched, pressed, deleted, reset, frozen, wired,
                   traced, valued, linked, inherited);
EMBED_TABLE_STORAGE ReddoSkeletonMeshNs reddo_skeleton_mesh EMBED_UNUSED = {
    .turned = reddo_skeleton_mesh_turned,
    .edited = reddo_skeleton_mesh_edited,
    .picked = reddo_skeleton_mesh_picked,
    .switched = reddo_skeleton_mesh_switched,
    .pressed = reddo_skeleton_mesh_pressed,
    .deleted = reddo_skeleton_mesh_deleted,
    .reset = reddo_skeleton_mesh_reset,
    .frozen = reddo_skeleton_mesh_frozen,
    .wired = reddo_skeleton_mesh_wired,
    .traced = reddo_skeleton_mesh_traced,
    .valued = reddo_skeleton_mesh_valued,
    .linked = reddo_skeleton_mesh_linked,
    .inherited = reddo_skeleton_mesh_inherited,
};

typedef struct
{
    unsigned long long (*pressed)(const ReddoSkeletonEditorCfg *args);
    void (*shaped)(const ReddoSkeletonEditorCfg *args);
    int (*keyed)(const ReddoSkeletonEditorCfg *args);
    int (*tooled)(const ReddoSkeletonEditorCfg *args);
    int (*emptied)(const ReddoSkeletonEditorCfg *args);
    unsigned long long (*imaged)(const ReddoSkeletonEditorCfg *args);
    int (*alike)(const ReddoSkeletonEditorCfg *args);
    int (*reset)(const ReddoSkeletonEditorCfg *args);
    int (*all)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonVerticesNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonVerticesNs, pressed, shaped, keyed, tooled, emptied, imaged, alike, reset, all);
EMBED_TABLE_STORAGE ReddoSkeletonVerticesNs reddo_skeleton_vertices EMBED_UNUSED = {
    .pressed = reddo_skeleton_vertices_pressed,
    .shaped = reddo_skeleton_vertices_shaped,
    .keyed = reddo_skeleton_vertices_keyed,
    .tooled = reddo_skeleton_vertices_tooled,
    .emptied = reddo_skeleton_vertices_emptied,
    .imaged = reddo_skeleton_vertices_imaged,
    .alike = reddo_skeleton_vertices_alike,
    .reset = reddo_skeleton_vertices_reset,
    .all = reddo_skeleton_vertices_all,
};

// The tools of Edit Path of Spine. New makes the path again from new knots. Create puts a knot on a curve, and Delete
// deletes a knot
#define REDDO_SKELETON_PATH_NEW 0u
#define REDDO_SKELETON_PATH_CREATE 1u
#define REDDO_SKELETON_PATH_DELETE 2u
#define REDDO_SKELETON_PATH_TOOLS 3u

// The answers of a press in Edit Path. The press takes no vertex and no curve, it selects a vertex, or it changes the
// text. A press that the tool refuses does nothing
#define REDDO_SKELETON_PATH_PASSED 0u
#define REDDO_SKELETON_PATH_PICKED 1u
#define REDDO_SKELETON_PATH_EDITED 2u
#define REDDO_SKELETON_PATH_REFUSED 3u

// Edit Path of Spine turned on or off. It goes on only in setup mode, with a path as the selection, and with the
// Create tool (skeleton_editor.c)
void reddo_skeleton_paths_turned(const ReddoSkeletonEditorCfg *args);
// The tool `at` of REDDO_SKELETON_PATH_* picked in the view `key`. New deletes each vertex of the path, and its first
// knot stays in the editor until the second
void reddo_skeleton_paths_picked(const ReddoSkeletonEditorCfg *args);
// The tool of Edit Path changed from Create to Delete, or from Delete to Create, as the right press of Spine does. New
// goes to Create
void reddo_skeleton_paths_switched(const ReddoSkeletonEditorCfg *args);
// A press in Edit Path at `x`, `y` in the units of the pose, with `at` presses in a row. The answer is a
// REDDO_SKELETON_PATH_* value.
//
// A press on a vertex selects it, and with Ctrl in `adds` it goes into the selection or out of it. The Delete tool, or
// a double press, deletes the knot of the vertex. The Create tool puts a knot on a curve inside `grip` of the press,
// and begins its drag. The New tool puts a knot after the last, and a drag pulls its handles. A press of New on the
// first knot closes the path
unsigned int reddo_skeleton_paths_pressed(const ReddoSkeletonEditorCfg *args);
// `New Bounding Box`, `New Clipping`, `New Path` or `New Point` of Spine for the picked bone or `slot` of the view
// `key`, as one step of undo. `at` is the type of the attachment, a REDDO2D_ATTACHMENT_* value. A new outline is the
// selection, and its edit turns on with the New tool. The line of its statement from 1, or 0 where the text does not
// change (skeleton_editor.c)
unsigned int reddo_skeleton_paths_made(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*turned)(const ReddoSkeletonEditorCfg *args);
    void (*picked)(const ReddoSkeletonEditorCfg *args);
    void (*switched)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*pressed)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*made)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonPathsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPathsNs, turned, picked, switched, pressed, made);
EMBED_TABLE_STORAGE ReddoSkeletonPathsNs reddo_skeleton_paths EMBED_UNUSED = {
    .turned = reddo_skeleton_paths_turned,
    .picked = reddo_skeleton_paths_picked,
    .switched = reddo_skeleton_paths_switched,
    .pressed = reddo_skeleton_paths_pressed,
    .made = reddo_skeleton_paths_made,
};

// the check `at` of Mesh Tools turned, and its slider `at` put at the share `place` of its way (skeleton_editor.c)
void reddo_skeleton_soft_checked(const ReddoSkeletonEditorCfg *args);
void reddo_skeleton_soft_slid(const ReddoSkeletonEditorCfg *args);

typedef struct
{
    void (*checked)(const ReddoSkeletonEditorCfg *args);
    void (*slid)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonSoftNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSoftNs, checked, slid);
EMBED_TABLE_STORAGE ReddoSkeletonSoftNs reddo_skeleton_soft EMBED_UNUSED = {
    .checked = reddo_skeleton_soft_checked,
    .slid = reddo_skeleton_soft_slid,
};

// The action `at` of REDDO_SKELETON_WEIGHTS_* on the selection of the view `key`. Bind turns its mode, and Prune and
// Weld show their options. The answer of this call and of the others that answer an int is 1 where the text changed
int reddo_skeleton_weights_acted(const ReddoSkeletonEditorCfg *args);
// The option `at` of the open options. For Weld it is one of REDDO2D_WELD_*, and a press on an attachment then gives
// the weights. For Prune, 0 prunes and 1 closes the options
int reddo_skeleton_weights_opted(const ReddoSkeletonEditorCfg *args);
// The slider `at` put at the share `place`, from 0 to 1. Weight gives that weight to the selected bones on the selected
// vertices in the view `key`, and 1 where the text changed
int reddo_skeleton_weights_slid(const ReddoSkeletonEditorCfg *args);
// The bone `at` of the list picked alone, or turned in the picks with `adds`, and its lock turned. With `flips`, the
// release of a press on a picked bone leaves that bone alone, or takes it out where it is alone
void reddo_skeleton_weights_picked(const ReddoSkeletonEditorCfg *args);
void reddo_skeleton_weights_locked(const ReddoSkeletonEditorCfg *args);
// the selected bones of the list moved to the place `handle` with the bone `at`
int reddo_skeleton_weights_ordered(const ReddoSkeletonEditorCfg *args);
void reddo_skeleton_weights_scrolled(const ReddoSkeletonEditorCfg *args);
// The press of Bind or Weld on the statement at the line `line` from 1, a bone or an attachment on show
int reddo_skeleton_weights_pressed(const ReddoSkeletonEditorCfg *args);
// the mode `at` of the tool, one of REDDO_SKELETON_WEIGHTS_DIRECT to _REPLACE, and the check at the bit `at` turned
void reddo_skeleton_weights_moded(const ReddoSkeletonEditorCfg *args);
void reddo_skeleton_weights_checked(const ReddoSkeletonEditorCfg *args);
// Alt down where `flips` is 1: 1 where the pane shows the opposite brush, or its own again
int reddo_skeleton_weights_flipped(const ReddoSkeletonEditorCfg *args);
// each vertex with a weight on a selected bone of the list as the selection
void reddo_skeleton_weights_boned(const ReddoSkeletonEditorCfg *args);
// A press of the tool at `x`, `y`, with `adds` for Ctrl and `flips` for the opposite brush. REDDO2D_EDIT_ANGLE in
// `keep` is Shift: the press takes an edge loop, and a move of Direct gives a smaller part of the weight. Then come a
// move of it to `x`, `y` in the view `key`, one of STAYS, WRITES and BOXES, and its release. The release answers 1
// where a stroke, a vertex or a bone of the list took the press
void reddo_skeleton_weights_begun(const ReddoSkeletonEditorCfg *args);
unsigned int reddo_skeleton_weights_stroked(const ReddoSkeletonEditorCfg *args);
int reddo_skeleton_weights_clicked(const ReddoSkeletonEditorCfg *args);
// while the tool is on: the selected vertices out of the selection, 1 where there was one, and each vertex into it
int reddo_skeleton_weights_emptied(const ReddoSkeletonEditorCfg *args);
void reddo_skeleton_weights_all(const ReddoSkeletonEditorCfg *args);
// The weights of the selected vertices copied, or the selected bones of the list where the tool has no vertex. With
// `every`, a list with no selected bone gives each bone. 1 where there is a copy.
//
// Then the paste into the view `key`: the copied weights on as many selected vertices, or the copied bones bound to the
// attachment. 0 where there is no paste, 2 where the text changed, else 1
int reddo_skeleton_weights_copied(const ReddoSkeletonEditorCfg *args);
int reddo_skeleton_weights_pasted(const ReddoSkeletonEditorCfg *args);

// the Weights pane and the Weights tool
typedef struct
{
    int (*acted)(const ReddoSkeletonEditorCfg *args);
    int (*opted)(const ReddoSkeletonEditorCfg *args);
    int (*slid)(const ReddoSkeletonEditorCfg *args);
    void (*picked)(const ReddoSkeletonEditorCfg *args);
    void (*locked)(const ReddoSkeletonEditorCfg *args);
    int (*ordered)(const ReddoSkeletonEditorCfg *args);
    void (*scrolled)(const ReddoSkeletonEditorCfg *args);
    int (*pressed)(const ReddoSkeletonEditorCfg *args);
    void (*moded)(const ReddoSkeletonEditorCfg *args);
    void (*checked)(const ReddoSkeletonEditorCfg *args);
    void (*begun)(const ReddoSkeletonEditorCfg *args);
    unsigned int (*stroked)(const ReddoSkeletonEditorCfg *args);
    int (*clicked)(const ReddoSkeletonEditorCfg *args);
    int (*emptied)(const ReddoSkeletonEditorCfg *args);
    void (*all)(const ReddoSkeletonEditorCfg *args);
    int (*copied)(const ReddoSkeletonEditorCfg *args);
    int (*pasted)(const ReddoSkeletonEditorCfg *args);
    int (*flipped)(const ReddoSkeletonEditorCfg *args);
    void (*boned)(const ReddoSkeletonEditorCfg *args);
} ReddoSkeletonWeightsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonWeightsNs, acted, opted, slid, picked, locked, ordered, scrolled, pressed, moded,
                   checked, begun, stroked, clicked, emptied, all, copied, pasted, flipped, boned);
EMBED_TABLE_STORAGE ReddoSkeletonWeightsNs reddo_skeleton_weights EMBED_UNUSED = {

    .acted = reddo_skeleton_weights_acted,
    .opted = reddo_skeleton_weights_opted,
    .slid = reddo_skeleton_weights_slid,
    .picked = reddo_skeleton_weights_picked,
    .locked = reddo_skeleton_weights_locked,
    .ordered = reddo_skeleton_weights_ordered,
    .scrolled = reddo_skeleton_weights_scrolled,
    .pressed = reddo_skeleton_weights_pressed,
    .moded = reddo_skeleton_weights_moded,
    .checked = reddo_skeleton_weights_checked,
    .begun = reddo_skeleton_weights_begun,
    .stroked = reddo_skeleton_weights_stroked,
    .clicked = reddo_skeleton_weights_clicked,
    .emptied = reddo_skeleton_weights_emptied,
    .all = reddo_skeleton_weights_all,
    .copied = reddo_skeleton_weights_copied,
    .pasted = reddo_skeleton_weights_pasted,
    .flipped = reddo_skeleton_weights_flipped,
    .boned = reddo_skeleton_weights_boned,
};

#endif
