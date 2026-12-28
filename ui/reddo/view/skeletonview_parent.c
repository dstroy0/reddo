// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_parent.c: a drag of a row of the tree onto another row, as in Spine. A bone that drops on another bone
// goes under it, and a `slot` goes to the bone. An attachment goes to the `slot`, the bone or the skin placeholder that
// it drops on.
//
// An attachment that drops on another attachment gives it its transform.
// The copy and the paste of the transforms do that, and the paste asks for World or Local (skeletonview_paste.c). The
// row under the pointer has a frame until the release.
//
// An audio file drops on an event. An image drops on a bone, a `slot`, an attachment or a skin placeholder, and on the
// viewport, which then has the frame. The selected files go together (skeleton_editor.c).
//
// A skin, an event, an animation and a folder drop on a folder of their group, or on a record in it. A drop on the
// group takes them out of each folder. A bone drops on a skin, and a skin on a bone, a constraint or a folder of
// constraints. The skin then takes the record.
//
// The names of the open Skins pane are rows of the tree too. A drag can begin on one of them, and it can drop there
//
// While Set Parent is on, a press on a bone in the viewport gives the new parent. A press on no bone does nothing
// (skeleton_editor.c)
#include "../skeleton/skeleton_tree_find.h"
#include "skeletonview_internal.h"

// how far the pointer goes from the press before a drag begins
#define PARENT_GRIP 4

// The drag. It holds whether a press on a row is down, the place of the press, and whether the drag began. Then comes
// the row of the press, and the row under the pointer that takes the drop, REDDO2D_NONE for none. Then come whether the
// viewport under the pointer takes it, and that place in the world. Last is the identity of the row of a
// press in the Skins pane, 0 for another press
typedef struct
{
    int held;
    int x;
    int y;
    int moved;
    unsigned int from;
    unsigned int over;
    int viewed;
    SkeletonviewPlace place;
    unsigned long long listed;
} SkeletonviewParent;

static SkeletonviewParent s_parent = {.over = REDDO2D_NONE};

void skeletonview_parent_pressed(const SkeletonviewCtx *args)
{
    s_parent = (SkeletonviewParent){
        .held = 1, .x = args->work->x, .y = args->work->y, .from = args->at, .over = REDDO2D_NONE, .listed = args->lit};
    skeletonview_tree_drag_begun();
}

void skeletonview_parent_dropped(void)
{
    s_parent = (SkeletonviewParent){.over = REDDO2D_NONE};
    skeletonview_tree_drag_ended();
}

// 1 where a row of the kind `kind` takes the drop of a file, an image with `image`
static int parent_file_taken(unsigned int kind, int image)
{
    const int taken = (kind == REDDO2D_TREE_BONE) || (kind == REDDO2D_TREE_SLOT) || (kind == REDDO2D_TREE_DRAWN) ||
                      (kind == REDDO2D_TREE_ATTACHMENT) || (kind == REDDO2D_TREE_PLACEHOLDER) ||
                      (kind == REDDO2D_TREE_VACANT);
    return image ? taken : (kind == REDDO2D_TREE_EVENT);
}

// The kind of the records of the group of the row `row`, for a record, a folder or the group. REDDO2D_NONE for a row
// that no folder takes
static unsigned int parent_records(const ReddoSkeletonTreeRow *row)
{
    const int record = (row->kind == REDDO2D_TREE_SKIN) || (row->kind == REDDO2D_TREE_EVENT) ||
                       (row->kind == REDDO2D_TREE_ANIMATION) || (row->kind == REDDO2D_TREE_CONSTRAINT);
    return record ? row->kind : row->records;
}

// 1 where one of the rows `from` and `row` is a skin, and the other is a bone, a constraint or a folder of constraints.
// The skin `default` has no visibility dot, and it takes no bone and no constraint
static int parent_skinned(const ReddoSkeletonTreeRow *from, const ReddoSkeletonTreeRow *row)
{
    const int leads = from->kind == REDDO2D_TREE_SKIN;
    const ReddoSkeletonTreeRow *const skin = leads ? from : row;
    const ReddoSkeletonTreeRow *const record = leads ? row : from;
    return (skin->kind == REDDO2D_TREE_SKIN) && (skin->dot != REDDO_SKELETON_TREE_DOT_NONE) &&
           ((record->kind == REDDO2D_TREE_BONE) || (record->kind == REDDO2D_TREE_CONSTRAINT) ||
            ((record->kind == REDDO2D_TREE_FOLDER) && (record->records == REDDO2D_TREE_CONSTRAINT)));
}

// 1 where the row `row` is a skin that takes copies from the row `from`, another skin or a skin placeholder. The skin
// `default` has no visibility dot, and it gives and takes none
static int parent_merged(const ReddoSkeletonTreeRow *from, const ReddoSkeletonTreeRow *row)
{
    const int gives = (from->kind == REDDO2D_TREE_PLACEHOLDER) ||
                      ((from->kind == REDDO2D_TREE_SKIN) && (from->dot != REDDO_SKELETON_TREE_DOT_NONE));
    return gives && (from != row) && (row->kind == REDDO2D_TREE_SKIN) && (row->dot != REDDO_SKELETON_TREE_DOT_NONE);
}

unsigned int skeletonview_skin_row_found(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const unsigned int row =
        EMBED_CALL(skeletonview_pointer_row, SkeletonviewCtx, .work = args->work, .shown = shown, .laid = args->laid);
    const int takes = (row < shown->rows) && (args->at < shown->rows) && (shown->mode == REDDO_SKELETON_EDITOR_SETUP) &&
                      parent_skinned(&shown->tree[args->at], &shown->tree[row]);
    return takes ? row : REDDO2D_NONE;
}

unsigned int skeletonview_parent_over(void)
{
    return s_parent.over;
}

unsigned int skeletonview_pointer_row(const SkeletonviewCtx *args)
{
    const SkeletonviewLaid *const laid = args->laid;
    // a pane floats over the tree, and so it has the pointer first
    const unsigned int listed =
        EMBED_CALL(skeletonview_list_row, SkeletonviewCtx, .work = args->work, .shown = args->shown, .laid = laid);
    if (listed != REDDO2D_NONE)
    {
        return listed;
    }
    if (!EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = laid->tree, .x = args->work->x,
                    .y = args->work->y))
    {
        return args->shown->rows;
    }
    // the pointer is inside the tree, and thus its row is not below 0
    const unsigned int place = laid->first + (unsigned int)((args->work->y - laid->tree.y) / laid->row);
    return (place < args->shown->seen) ? args->shown->tree_seen[place] : args->shown->rows;
}

// The row under the pointer that takes the drop, or REDDO2D_NONE. A bone takes a bone, and an attachment that its
// `slot` shows takes another one. A file goes to the rows of parent_file_taken
static unsigned int parent_row_found(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const unsigned int row = skeletonview_pointer_row(args);
    if ((row >= shown->rows) || (s_parent.from >= shown->rows))
    {
        return REDDO2D_NONE;
    }
    const ReddoSkeletonTreeRow *const from = &shown->tree[s_parent.from];
    if (from->media != 0u)
    {
        const int takes = parent_file_taken(shown->tree[row].kind, from->kind == REDDO2D_TREE_IMAGE) &&
                          (shown->mode == REDDO_SKELETON_EDITOR_SETUP);
        return takes ? row : REDDO2D_NONE;
    }
    if (parent_skinned(from, &shown->tree[row]) || parent_merged(from, &shown->tree[row]))
    {
        return (shown->mode == REDDO_SKELETON_EDITOR_SETUP) ? row : REDDO2D_NONE;
    }
    if (from->kind == REDDO2D_TREE_SLOT)
    {
        return (shown->tree[row].kind == REDDO2D_TREE_BONE) ? row : REDDO2D_NONE;
    }
    if (parent_records(from) != REDDO2D_NONE)
    {
        // a constraint under a skin has the depth of a record under its group, and it takes no folder
        return ((row != s_parent.from) && (parent_records(&shown->tree[row]) == parent_records(from))) ? row
                                                                                                       : REDDO2D_NONE;
    }
    const unsigned int kind = shown->tree[row].kind;
    if (from->kind == REDDO2D_TREE_PLACEHOLDER)
    {
        return REDDO2D_NONE;
    }
    if ((from->kind == REDDO2D_TREE_ATTACHMENT) && (kind != REDDO2D_TREE_ATTACHMENT))
    {
        const int slots = (kind == REDDO2D_TREE_SLOT) || (kind == REDDO2D_TREE_DRAWN) || (kind == REDDO2D_TREE_BONE);
        const int holds =
            ((kind == REDDO2D_TREE_PLACEHOLDER) || (kind == REDDO2D_TREE_VACANT)) && (shown->parent_offered != 0u);
        return ((slots || holds) && (shown->mode == REDDO_SKELETON_EDITOR_SETUP)) ? row : REDDO2D_NONE;
    }
    if (kind != from->kind)
    {
        return REDDO2D_NONE;
    }
    const int bone = kind == REDDO2D_TREE_BONE;
    // the paste of a transform needs two attachments that their slots show
    const int item = (row != s_parent.from) && (shown->tree[row].clip == REDDO_SKELETON_TREE_CLIP_ON) &&
                     (from->clip == REDDO_SKELETON_TREE_CLIP_ON);
    return (bone || item) ? row : REDDO2D_NONE;
}

// The transform of the selected attachment copied, and the paste asked for the attachment of the row `at`, which
// becomes the selection
static void parent_transform_dropped(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    if (!EMBED_CALL(reddo_skeleton_transform.copied, ReddoSkeletonEditorCfg, .key = shown->key))
    {
        return;
    }
    const unsigned long long line = shown->tree[args->at].line;
    EMBED_CALL(reddo_skeleton_editor.tree_picked, ReddoSkeletonEditorCfg, .at = args->at);
    EMBED_CALL(reddo_skeleton_bones.cleared, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
    (void)EMBED_CALL(reddo_skeleton_bones.picked, ReddoSkeletonEditorCfg, .line = line);
    EMBED_CALL(skeletonview_cursor_put, SkeletonviewCtx, .key = shown->key, .line = line);
    EMBED_CALL(reddo_skeleton_vertices.shaped, ReddoSkeletonEditorCfg, .key = shown->key, .line = line);
    (void)EMBED_CALL(reddo_skeleton_transform.asked, ReddoSkeletonEditorCfg, .key = shown->key);
}

// The row of a press in the Skins pane found again. That press makes its skin the active one, and the tree can then
// have other rows before it
static void parent_row_followed(const ReddoSkeletonEditorShown *shown)
{
    if (s_parent.listed != 0ULL)
    {
        s_parent.from = EMBED_CALL(reddo_skeleton_tree_find.identified, ReddoSkeletonTreeFindCfg,
                                   .rows_read = shown->tree, .count = shown->rows, .id = s_parent.listed);
    }
}

int skeletonview_parent_moved(const SkeletonviewCtx *args)
{
    if (!s_parent.held)
    {
        return 0;
    }
    parent_row_followed(args->shown);
    const int grip = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = PARENT_GRIP);
    const int across = args->work->x - s_parent.x;
    const int down = args->work->y - s_parent.y;
    const int far = ((across * across) + (down * down)) > (grip * grip);
    s_parent.moved = s_parent.moved || (far && skeletonview_tree_drag_ready());
    EMBED_CALL(skeletonview_tree_drag_followed, SkeletonviewCtx, .work = args->work, .shown = args->shown,
               .laid = args->laid, .at = (s_parent.moved != 0) ? 1u : 0u, .start = far);
    s_parent.over = s_parent.moved ? parent_row_found(args) : REDDO2D_NONE;
    const int image = (s_parent.from < args->shown->rows) &&
                      (args->shown->tree[s_parent.from].kind == REDDO2D_TREE_IMAGE) &&
                      (args->shown->mode == REDDO_SKELETON_EDITOR_SETUP);
    s_parent.viewed = s_parent.moved && image &&
                      EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->viewport,
                                 .x = args->work->x, .y = args->work->y);
    s_parent.place = EMBED_CALL(skeletonview_place, SkeletonviewCtx, .work = args->work, .laid = args->laid);
    return 1;
}

// The drop of the files of the drag `drag`. A press with no drag on a selected file selects it alone
static void parent_files_dropped(const SkeletonviewCtx *args, const SkeletonviewParent *drag)
{
    const char *const key = args->shown->key;
    if (!drag->moved)
    {
        EMBED_CALL(reddo_skeleton_editor.tree_picked, ReddoSkeletonEditorCfg, .at = drag->from);
    }
    else if (drag->viewed)
    {
        (void)EMBED_CALL(reddo_skeleton_files.placed, ReddoSkeletonEditorCfg, .key = key, .x = drag->place.x,
                         .y = drag->place.y);
    }
    else if (drag->over != REDDO2D_NONE)
    {
        (void)EMBED_CALL(reddo_skeleton_files.dropped, ReddoSkeletonEditorCfg, .key = key, .at = drag->over);
    }
}

int skeletonview_parent_released(const SkeletonviewCtx *args)
{
    parent_row_followed(args->shown);
    const SkeletonviewParent drag = s_parent;
    skeletonview_parent_dropped();
    if (drag.held && (drag.from < args->shown->rows) && (args->shown->tree[drag.from].media != 0u))
    {
        parent_files_dropped(args, &drag);
        return drag.held;
    }
    const int both = (drag.over < args->shown->rows) && (drag.from < args->shown->rows);
    if (both && parent_skinned(&args->shown->tree[drag.from], &args->shown->tree[drag.over]))
    {
        (void)EMBED_CALL(reddo_skeleton_tree.skinned, ReddoSkeletonEditorCfg, .key = args->shown->key, .at = drag.from,
                         .to = drag.over);
    }
    else if (both && parent_merged(&args->shown->tree[drag.from], &args->shown->tree[drag.over]))
    {
        (void)EMBED_CALL(reddo_skeleton_duplicate.merged, ReddoSkeletonEditorCfg, .key = args->shown->key,
                         .at = drag.from, .to = drag.over);
    }
    else if (both && (parent_records(&args->shown->tree[drag.from]) != REDDO2D_NONE))
    {
        if (drag.listed != 0ULL)
        {
            // a press in the Skins pane selects nothing in the tree, and this drop takes the selection
            (void)EMBED_CALL(skeletonview_list_picked, SkeletonviewCtx, .work = args->work, .shown = args->shown,
                             .at = drag.from);
        }
        (void)EMBED_CALL(reddo_skeleton_tree.dropped, ReddoSkeletonEditorCfg, .key = args->shown->key, .at = drag.from,
                         .to = drag.over);
    }
    else if ((drag.over < args->shown->rows) && (args->shown->tree[drag.over].kind == REDDO2D_TREE_ATTACHMENT))
    {
        EMBED_CALL(parent_transform_dropped, SkeletonviewCtx, .shown = args->shown, .at = drag.over);
    }
    else if (both && (args->shown->tree[drag.from].kind == REDDO2D_TREE_ATTACHMENT))
    {
        const unsigned int line = EMBED_CALL(reddo_skeleton_parent.attachment_put, ReddoSkeletonEditorCfg,
                                             .key = args->shown->key, .at = drag.over);
        if (line != 0u)
        {
            EMBED_CALL(skeletonview_cursor_put, SkeletonviewCtx, .key = args->shown->key, .line = line);
        }
    }
    else if (drag.over != REDDO2D_NONE)
    {
        const int slots = (drag.from < args->shown->rows) && (args->shown->tree[drag.from].kind == REDDO2D_TREE_SLOT);
        unsigned int (*const put)(const ReddoSkeletonEditorCfg *) =
            slots ? reddo_skeleton_parent.slots_put : reddo_skeleton_parent.bone_put;
        (void)EMBED_CALL(put, ReddoSkeletonEditorCfg, .key = args->shown->key, .at = drag.over);
    }
    return drag.held;
}

unsigned int skeletonview_parent_viewport_press(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    if (shown->parenting == 0u)
    {
        return WORK_PASSED;
    }
    const SkeletonviewPlace place =
        EMBED_CALL(skeletonview_place, SkeletonviewCtx, .work = args->work, .laid = args->laid);
    const unsigned long long line = EMBED_CALL(reddo_skeleton_editor.press, ReddoSkeletonEditorCfg, .x = place.x,
                                               .y = place.y, .grip = place.bone_grip);
    unsigned int row = 0u;
    while ((row < shown->rows) &&
           ((shown->tree[row].kind != REDDO2D_TREE_BONE) || ((unsigned long long)shown->tree[row].line != line)))
    {
        row += 1u;
    }
    return (EMBED_CALL(reddo_skeleton_parent.put, ReddoSkeletonEditorCfg, .key = shown->key, .at = row) != 0u)
               ? WORK_EDITED
               : WORK_TAKEN;
}

// the frame of `args->rect`, inside `inside`
static void parent_frame_draw(const SkeletonviewCtx *args, Rect inside)
{
    const Rect row = args->rect;
    const Rect sides[4] = {{row.x, row.y, row.width, 1},
                           {row.x, row.y + row.height - 1, row.width, 1},
                           {row.x, row.y, 1, row.height},
                           {row.x + row.width - 1, row.y, 1, row.height}};
    for (unsigned int side = 0u; side < 4u; side += 1u)
    {
        EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = args->work,
                   .rect = EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = sides[side], .other = inside),
                   .color = args->work->palette->signal);
    }
}

void skeletonview_drop_draw(const SkeletonviewCtx *args)
{
    parent_frame_draw(args, args->rect);
}

void skeletonview_parent_draw(const SkeletonviewCtx *args)
{
    if (s_parent.viewed)
    {
        const SkeletonviewCtx viewport = {.work = args->work, .rect = args->laid->viewport};
        parent_frame_draw(&viewport, args->laid->viewport);
        return;
    }
    EMBED_CALL(skeletonview_row_frame_draw, SkeletonviewCtx, .work = args->work, .shown = args->shown,
               .laid = args->laid, .at = s_parent.over);
}

void skeletonview_row_frame_draw(const SkeletonviewCtx *args)
{
    const SkeletonviewLaid *const laid = args->laid;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    unsigned int place = laid->first;
    while ((args->at != REDDO2D_NONE) && (place < shown->seen) && (shown->tree_seen[place] != args->at))
    {
        place += 1u;
    }
    if ((args->at == REDDO2D_NONE) || (place >= shown->seen))
    {
        return;
    }
    // a row that the foot of the Hierarchy cuts stays inside it
    WorkCfg hierarchy = *args->work;
    hierarchy.rect = laid->tree;
    const SkeletonviewCtx row = {.work = &hierarchy,
                                 .rect = EMBED_CALL(skeletonview_row_rect, SkeletonviewCtx, .laid = laid, .at = place)};
    parent_frame_draw(&row, laid->tree);
}
