// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_step_view.c: the changes of the view and its fields
#include "skeleton_held.h"
#include "skeleton_step.h"

int skeleton_step_adjusted(const SkeletonStepCfg *args)
{
    const SkeletonEditor *const editor = args->state->editor;
    ReddoSkeletonTake *const take =
        skeleton_work_keys_take(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
    SkeletonAdjustMove move = {args->set, args->drag == REDDO_TEXT_BEGUN, 0};
    if ((args->state->dopesheet->sheet_adjust == 0) || (args->state->tools->tool >= REDDO2D_TOOL_SHEAR) ||
        (editor->mode != REDDO_SKELETON_EDITOR_ANIMATE) || (args->state->play->span.frames == 0u) ||
        (args->owns->key_picks->selections == 0u) || (!move.begun && (args->owns->adjust_kept->count == 0u)))
    {
        return 0;
    }
    if (move.begun)
    {
        args->owns->adjust_kept->count = 0u;
        if (!skeleton_call_keys_taken(&(SkeletonCallCfg){.state = args->state, .owns = args->owns}))
        {
            return 0;
        }
        EMBED_CALL(reddo_skeleton_take.kept, ReddoSkeletonTakeCfg, .take_read = take, .kept = args->owns->adjust_kept);
    }
    skeleton_text_used(&(SkeletonTextCfg){
        .key = editor->key,
        .use = skeleton_text_use,
        .context = &(SkeletonTextUse){skeleton_call_adjust_skeleton_used_used,
                                      &(SkeletonCallCfg){.state = args->state, .owns = args->owns}, &move}});
    return move.adjusted && skeleton_step_keys_written(&(SkeletonStepCfg){.state = args->state,
                                                                          .owns = args->owns,
                                                                          .write = REDDO2D_DOPESHEET_MOVED,
                                                                          .shift = 0.0,
                                                                          .drag = args->drag});
}

// The keys of the frame of the slider `constraint` deleted, in the step of undo of the bone that it took. A slider with
// a bone takes its frame from the bone, as in Spine
static void choose_slider_unframed(const SkeletonStepCfg *args, unsigned int constraint)
{
    const unsigned int node = REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_CONSTRAINT, constraint);
    ReddoSkeletonChangeNodes read = {.run = {.drag = REDDO_TEXT_JOINED}, .nodes = &node, .count = 1u, .lead = node};
    skeleton_text_used(&(SkeletonTextCfg){
        .key = args->key, .use = reddo_skeleton_change.unframed, .context = &read, .run = &read.run, .lined = 1});
    (void)skeleton_read_run_put(&(SkeletonReadCfg){.state = args->state, .key = args->key, .run = &read.run});
    // the lines of the selected keys move with the text
    args->owns->key_picks->selections = 0u;
}

unsigned int skeleton_step_choose_put(const SkeletonStepCfg *args)
{
    skeleton_text_used(&(SkeletonTextCfg){
        .key = args->key,
        .use = skeleton_text_use,
        .context = &(SkeletonTextUse){skeleton_call_choose_skeleton_read_used,
                                      &(SkeletonCallCfg){.state = args->state, .owns = args->owns}, args->read_out},
        .run = &args->read_out->run,
        .setup = 1});
    ReddoSkeletonChooseRead next =
        skeleton_work_choose_read_begun(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
    if (args->read_out->grows)
    {
        args->read_out->run.drag = REDDO_TEXT_BEGUN;
        next.line = skeleton_read_run_put(
            &(SkeletonReadCfg){.state = args->state, .key = args->key, .run = &args->read_out->run});
        if (next.line == 0u)
        {
            return 0u;
        }
        skeleton_text_used(&(SkeletonTextCfg){
            .key = args->key,
            .use = skeleton_text_use,
            .context = &(SkeletonTextUse){skeleton_call_choose_skeleton_read_used,
                                          &(SkeletonCallCfg){.state = args->state, .owns = args->owns}, &next},
            .run = &next.run,
            .setup = 1});
        next.run.drag = REDDO_TEXT_JOINED;
    }
    const int boned =
        (args->read_out->mode == REDDO_SKELETON_CHOOSE_BONES) && (args->read_out->kind == REDDO2D_CONSTRAINT_SLIDER);
    args->read_out->run.drag = boned ? REDDO_TEXT_BEGUN : args->read_out->run.drag;
    const unsigned int line = skeleton_read_run_put(&(SkeletonReadCfg){
        .state = args->state, .key = args->key, .run = args->read_out->grows ? &next.run : &args->read_out->run});
    if (line == 0u)
    {
        return 0u;
    }
    if (boned)
    {
        choose_slider_unframed(args, args->read_out->constraint);
    }
    // the pencil of the bones of a transform or of a path stays on for the next bone
    const unsigned int kind = args->read_out->grows ? next.kind : args->read_out->kind;
    const int lists = (args->owns->choose->mode == REDDO_SKELETON_CHOOSE_BONES) &&
                      ((kind == REDDO2D_CONSTRAINT_TRANSFORM) || (kind == REDDO2D_CONSTRAINT_PATH));
    skeleton_work_cursor_placed(&(SkeletonWorkCfg){.state = args->state, .key = args->key, .line_u64 = line});
    job_ring_run(args->state->jobs->ring, args->state->jobs->tree_read, EMBED_NULL);
    // the pick of a row ends the mode
    job_ring_run(
        args->state->jobs->ring, args->state->jobs->tree_picked,
        &(ReddoSkeletonEditorCfg){
            .at = skeleton_call_tree_row_lined(&(SkeletonCallCfg){
                .state = args->state, .kinds = REDDO_SKELETON_TREE_KIND(REDDO2D_TREE_CONSTRAINT), .line_u64 = line})});
    args->owns->choose->mode = lists ? REDDO_SKELETON_CHOOSE_BONES : REDDO_SKELETON_CHOOSE_NONE;
    return line;
}

// New Slider: a slider constraint of the picked animation, with no press on a target
static unsigned int choose_slider_made(const SkeletonStepCfg *args)
{
    const unsigned int row =
        skeleton_call_animation_row_led(&(SkeletonCallCfg){.state = args->state, .owns = args->owns});
    if (row >= args->state->tree->rows)
    {
        return 0u;
    }
    args->owns->choose->mode = REDDO_SKELETON_CHOOSE_NEW;
    args->owns->choose->kind = REDDO2D_CONSTRAINT_SLIDER;
    args->owns->choose->list.count = 0u;
    ReddoSkeletonChooseRead read =
        skeleton_work_choose_read_begun(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
    read.line = args->state->tree->tree[row].line;
    const unsigned int line = skeleton_step_choose_put(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .key = args->args->key, .read_out = &read});
    args->owns->choose->mode = REDDO_SKELETON_CHOOSE_NONE;
    return line;
}

unsigned int skeleton_step_choose_begun_called(const SkeletonStepCfg *args)
{
    if (args->args->at == REDDO2D_CONSTRAINT_SLIDER)
    {
        return choose_slider_made(args);
    }
    const int again =
        (args->owns->choose->mode == REDDO_SKELETON_CHOOSE_NEW) && (args->owns->choose->kind == args->args->at);
    args->owns->choose->mode = REDDO_SKELETON_CHOOSE_NONE;
    if (again || (args->args->at > REDDO2D_CONSTRAINT_PHYSICS) ||
        (((skeleton_edit_choose_offered(&(SkeletonEditCfg){.state = args->state, .owns = args->owns}) >>
           args->args->at) &
          1u) == 0u))
    {
        return 0u;
    }
    args->owns->choose->kind = args->args->at;
    args->owns->choose->list.count = 0u;
    skeleton_text_used(&(SkeletonTextCfg){
        .key = args->args->key,
        .use = skeleton_text_use,
        .context = &(SkeletonTextUse){skeleton_edit_choose_selection_read_used,
                                      &(SkeletonEditCfg){.state = args->state, .owns = args->owns}, EMBED_NULL}});
    if (args->owns->choose->list.count == 0u)
    {
        return 0u;
    }
    args->owns->choose->mode = REDDO_SKELETON_CHOOSE_NEW;
    if (args->args->at != REDDO2D_CONSTRAINT_PHYSICS)
    {
        return 0u;
    }
    // the constraints go in the order of the bones, a parent before its children, as one step of undo
    unsigned int line = 0u;
    for (unsigned int at = 0u; at < args->owns->choose->list.count; at += 1u)
    {
        args->owns->choose->mode = REDDO_SKELETON_CHOOSE_NEW;
        ReddoSkeletonChooseRead read =
            skeleton_work_choose_read_begun(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
        read.single = at;
        read.run.drag = (line != 0u) ? REDDO_TEXT_JOINED : REDDO_TEXT_BEGUN;
        const unsigned int own = skeleton_step_choose_put(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .key = args->args->key, .read_out = &read});
        line = (own != 0u) ? own : line;
    }
    args->owns->choose->mode = REDDO_SKELETON_CHOOSE_NONE;
    return line;
}

unsigned int skeleton_step_choose_turned_called(const SkeletonStepCfg *args)
{
    if (skeleton_call_sequence_offered(&(SkeletonCallCfg){.state = args->state, .owns = args->owns}))
    {
        // the pencil of the path of an image opens the file dialog
        if (skeleton_read_sequence_path_row(&(SkeletonReadCfg){.state = args->state, .at = args->args->at}))
        {
            (void)skeleton_call_files_picturing_called(&(SkeletonCallCfg){.state = args->state, .owns = args->owns});
        }
        return 0u;
    }
    const unsigned int mode =
        skeleton_call_constraint_choice(&(SkeletonCallCfg){.state = args->state, .at = args->args->at});
    const int again = args->owns->choose->mode == mode;
    args->owns->choose->mode = REDDO_SKELETON_CHOOSE_NONE;
    if (again || (mode == REDDO_SKELETON_CHOOSE_NONE) || (args->state->editor->mode != REDDO_SKELETON_EDITOR_SETUP))
    {
        return 0u;
    }
    args->owns->choose->list.count = 0u;
    args->owns->choose->mode = args->args->on ? REDDO_SKELETON_CHOOSE_CLEARED : mode;
    if (!args->args->on)
    {
        return 0u;
    }
    ReddoSkeletonChooseRead read =
        skeleton_work_choose_read_begun(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
    const unsigned int line = skeleton_step_choose_put(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .key = args->args->key, .read_out = &read});
    args->owns->choose->mode = REDDO_SKELETON_CHOOSE_NONE;
    return line;
}

unsigned int skeleton_step_choose_put_called(const SkeletonStepCfg *args)
{
    if (skeleton_read_choosing(&(SkeletonReadCfg){.state = args->state}) == REDDO_SKELETON_CHOOSE_NONE)
    {
        return 0u;
    }
    ReddoSkeletonChooseRead read =
        skeleton_work_choose_read_begun(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
    // the count of the lines of a text under REDDO2D_FILE_BYTES fits an unsigned int
    read.line = (unsigned int)args->args->line;
    read.placed = args->args->on;
    read.x = args->args->x;
    read.y = args->args->y;
    return skeleton_step_choose_put(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .key = args->args->key, .read_out = &read});
}

int skeleton_step_clip_pasted_called(const SkeletonStepCfg *args)
{
    (void)args->args;
    const SkeletonEditor *const editor = args->state->editor;
    if ((args->state->clipboard->count == 0u) || (editor->mode != REDDO_SKELETON_EDITOR_ANIMATE) ||
        (args->state->play->span.frames == 0u))
    {
        return 0;
    }
    ClipPasteRead read = {.call = &(SkeletonCallCfg){.state = args->state, .owns = args->owns}};
    unsigned int *const nodes = skeleton_step_tree_nodes_taken(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .count_out = &read.count});
    if (nodes == EMBED_NULL)
    {
        return 0;
    }
    read.nodes = nodes;
    double fps = 0.0;
    args->owns->sheet_drag->held = 0;
    const unsigned int made = EMBED_CALL(reddo_skeleton_held.given, ReddoSkeletonHeldCfg, .key = editor->key,
                                         .animation = args->state->play->span.name, .fps_out = &fps,
                                         .fill = skeleton_call_clip_filled, .context = &read);
    g_platform_guard->buf_release(nodes, g_skeleton_owner);
    // a frame of an animation is far inside the places of a double
    const double start = (double)skeleton_read_place(&(SkeletonReadCfg){.state = args->state}) /
                         ((double)REDDO2D_DOPESHEET_PARTS * ((fps > 0.0) ? fps : 1.0));
    // the selection has a line for each new key
    const int written = (made != 0u) && (made <= REDDO_SKELETON_EDITOR_SHEET_KEYS) &&
                        skeleton_step_keys_edited(&(SkeletonStepCfg){.state = args->state,
                                                                     .owns = args->owns,
                                                                     .write = REDDO2D_DOPESHEET_MOVED,
                                                                     .shift = start - args->state->clipboard->first,
                                                                     .factor = 1.0});
    reddo_skeleton_held.released();
    // the toast counts the keys that went in
    skeleton_call_toasted(
        &(SkeletonCallCfg){.state = args->state,
                           .owns = args->owns,
                           .toast = &(ReddoSkeletonToast){.action = "skeleton.toast.paste",
                                                          .things = {"skeleton.toast.keys", EMBED_NULL},
                                                          .counts = {written ? made : 0u, 0u}}});
    return written;
}

int skeleton_step_ordered_put(const SkeletonStepCfg *args)
{
    const int answer =
        skeleton_act_ordered_put(&(SkeletonActCfg){.state = args->state, .key = args->key, .ordered = args->ordered});
    return answer;
}

int skeleton_step_draw_order_placed_called(const SkeletonStepCfg *args)
{
    const int folder = skeleton_read_drawn_foldered(&(SkeletonReadCfg){.state = args->state, .row = args->args->at});
    const int drawn = folder || ((args->args->at < args->owns->tree->rows) &&
                                 (args->owns->tree->tree[args->args->at].kind == REDDO2D_TREE_DRAWN));
    if (!drawn || (args->owns->drawn->row >= args->owns->tree->rows) || (args->args->to <= args->owns->drawn->row) ||
        (args->args->to > skeleton_read_drawn_rows_end(&(SkeletonReadCfg){.state = args->state})))
    {
        return 0;
    }
    const ReddoSkeletonDrawnRun run =
        skeleton_read_drawn_run_read(&(SkeletonReadCfg){.state = args->state, .row = args->args->at});
    const unsigned int from = run.from;
    const unsigned int count = run.count;
    ReddoSkeletonDrawnRowCfg over = skeleton_read_drawn_rows_read(&(SkeletonReadCfg){.state = args->state});
    over.row = args->args->to;
    const unsigned int gap = reddo_skeleton_drawn_row.before(&over);
    if ((count == 0u) || ((gap > from) && (gap < (from + count))))
    {
        return 0;
    }
    // the slots below the gap move up where the drag comes from above it
    const unsigned int to = (gap > from) ? (gap - count) : gap;
    const unsigned int place = args->owns->drawn->slots - to - count;
    // the folders come from the rows before the move. With the bones out, Draw Order is not on show and gives none
    const int shown = args->owns->tree->tree[args->args->at].out == 0u;
    char path[REDDO2D_CHAIN_BYTES];
    skeleton_read_folder_gap_read(&(SkeletonReadCfg){.state = args->state, .args = args->args, .path_out = path});
    char own[REDDO2D_CHAIN_BYTES] = "";
    if (folder)
    {
        skeleton_read_folder_path(&(SkeletonReadCfg){.state = args->state, .row = args->args->at, .path_out = own});
    }
    const int moved = skeleton_step_drawn_moved(
        &(SkeletonStepCfg){.state = args->state,
                           .owns = args->owns,
                           .slot = args->owns->tree->tree_places[skeleton_read_drawn_row_at(
                               &(SkeletonReadCfg){.state = args->state, .place = from + count - 1u})],
                           .count = count,
                           .place = place});
    // in setup mode the place of a `slot` is its number
    unsigned int nodes[REDDO2D_SLOTS];
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        nodes[at] = REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_SLOT, place + at);
    }
    return (shown && skeleton_step_folder_dragged(&(SkeletonStepCfg){.state = args->state,
                                                                     .owns = args->owns,
                                                                     .key = args->args->key,
                                                                     .nodes = nodes,
                                                                     .count = count,
                                                                     .from = own,
                                                                     .to_read = path,
                                                                     .moved = moved})) ||
           moved;
}

int skeleton_step_draw_order_stepped_called(const SkeletonStepCfg *args)
{
    // a folder moves with each `slot` in it
    const unsigned int folder = skeleton_read_drawn_folder_picked(&(SkeletonReadCfg){.state = args->state});
    const unsigned int row =
        (folder < args->state->tree->rows)
            ? folder
            : skeleton_read_tree_row_placed(&(SkeletonReadCfg){
                  .state = args->state,
                  .kind = REDDO2D_TREE_DRAWN,
                  .place = skeleton_read_drawn_slot_picked(&(SkeletonReadCfg){.state = args->state})});
    const ReddoSkeletonDrawnRun run =
        (row < args->state->tree->rows)
            ? skeleton_read_drawn_run_read(&(SkeletonReadCfg){.state = args->state, .row = row})
            : (ReddoSkeletonDrawnRun){0u, 0u};
    const unsigned int from = run.from;
    const unsigned int count = run.count;
    if (count == 0u)
    {
        return 0;
    }
    const long long last = (long long)args->owns->drawn->slots - (long long)count;
    const long long steps = last - (long long)from + (long long)args->args->steps;
    const long long place = (steps < 0LL) ? 0LL : ((steps > last) ? last : steps);
    // the place is from 0 to the last place
    return skeleton_step_drawn_moved(
        &(SkeletonStepCfg){.state = args->state,
                           .owns = args->owns,
                           .slot = args->state->tree->tree_places[skeleton_read_drawn_row_at(
                               &(SkeletonReadCfg){.state = args->state, .place = from + count - 1u})],
                           .count = count,
                           .place = (unsigned int)place});
}

const char *skeleton_step_field_text_shown(const SkeletonStepCfg *args)
{
    switch (args->own.owner)
    {
    case REDDO_SKELETON_FIELD_OF_COLOR:
        return skeleton_read_bone_color_text(&(SkeletonReadCfg){.state = args->state});
    case REDDO_SKELETON_FIELD_OF_LENGTH:
        return skeleton_work_bone_length_text(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
    case REDDO_SKELETON_FIELD_OF_SPLIT:
        return skeleton_work_split_text(
            &(SkeletonWorkCfg){.state = args->state, .owns = args->owns, .field = args->own.at});
    case REDDO_SKELETON_FIELD_OF_RENAME:
        return skeleton_read_tree_name_text(&(SkeletonReadCfg){.state = args->state});
    case REDDO_SKELETON_FIELD_OF_SEARCH:
        return args->owns->tree->search_text;
    case REDDO_SKELETON_FIELD_OF_REPLACE:
        return skeleton_read_replace_text(
            &(SkeletonReadCfg){.state = args->state, .field = REDDO_SKELETON_FIELD_FIND + args->own.at});
    case REDDO_SKELETON_FIELD_OF_TINT:
        return skeleton_step_tint_text(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .field = args->own.at});
    case REDDO_SKELETON_FIELD_OF_EVENT:
        return skeleton_call_event_text(
            &(SkeletonCallCfg){.state = args->state, .owns = args->owns, .field = args->own.at});
    case REDDO_SKELETON_FIELD_OF_CONSTRAINT:
        return skeleton_call_constraint_text(
            &(SkeletonCallCfg){.state = args->state, .owns = args->owns, .at = args->own.at});
    case REDDO_SKELETON_FIELD_OF_GRID:
        return skeleton_call_grid_text(
            &(SkeletonCallCfg){.state = args->state, .owns = args->owns, .at = args->own.at});
    case REDDO_SKELETON_FIELD_OF_EXPORT:
        return skeleton_read_field_export_text(&(SkeletonReadCfg){.state = args->state, .at = args->own.at});
    case REDDO_SKELETON_FIELD_OF_SLIDER:
        return skeleton_step_slider_text(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .at = args->own.at});
    default:
        return skeleton_read_value_text(&(SkeletonReadCfg){.state = args->state, .at = args->own.at});
    }
}

void skeleton_step_field_value_opened(const SkeletonStepCfg *args)
{
    const ReddoSkeletonFieldCfg read =
        skeleton_read_field_read(&(SkeletonReadCfg){.state = args->state, .field = args->field});
    const char *const text = skeleton_step_field_text_shown(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .own = reddo_skeleton_field_rule.owner(&read)});
    args->owns->field->field_open = text != EMBED_NULL;
    if (text != EMBED_NULL)
    {
        args->owns->field->field = args->field;
        // the text is shorter than REDDO_SKELETON_FIELD_LONG, far inside an unsigned int
        args->owns->field->field_length =
            (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO_SKELETON_FIELD_LONG);
        EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = args->owns->field->field_text, .src = text,
                   .cap = REDDO_SKELETON_FIELD_LONG);
        args->owns->field->field_selected = 1;
    }
}

void skeleton_step_field_opened_called(const SkeletonStepCfg *args)
{
    const SkeletonEditor *const editor = args->state->editor;
    if (args->args->at >= REDDO_SKELETON_FIELD_VALUES)
    {
        skeleton_step_field_value_opened(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .field = args->args->at});
        return;
    }
    if (editor->mode != REDDO_SKELETON_EDITOR_ANIMATE)
    {
        return;
    }
    const unsigned int number =
        skeleton_read_field_number(&(SkeletonReadCfg){.state = args->state, .field = args->args->at});
    VerbaLinea line = {
        args->owns->field->field_text, EMBED_SIZEOF(args->owns->field->field_text), 0u, EMBED_NULL, EMBED_NULL, 0u};
    if (number != REDDO2D_NONE)
    {
        const unsigned int part = (args->args->at == REDDO_SKELETON_FIELD_FRAME)
                                      ? skeleton_read_part(&(SkeletonReadCfg){.state = args->state})
                                      : 0u;
        reddo_skeleton_frames_put(&line, number, part);
    }
    args->owns->field->field = args->args->at;
    args->owns->field->field_open = 1;
    // a frame has a few digits at most, far inside an unsigned int
    args->owns->field->field_length = (unsigned int)line.at;
    args->owns->field->field_selected = 1;
}

int skeleton_step_field_typed_called(const SkeletonStepCfg *args)
{
    if (!args->owns->field->field_open)
    {
        return 0;
    }
    ReddoSkeletonFieldCfg put =
        skeleton_read_field_read(&(SkeletonReadCfg){.state = args->state, .field = args->owns->field->field});
    // a color has its own count of digits
    put.digits = (reddo_skeleton_field_rule.owner(&put).owner == REDDO_SKELETON_FIELD_OF_TINT)
                     ? COLOR_DIGITS_ALPHA
                     : skeleton_read_bone_color_digits(&(SkeletonReadCfg){.state = args->state});
    put.text = args->args->text;
    put.length = args->args->length;
    put.kept = args->owns->field->field_selected ? 0u : args->owns->field->field_length;
    put.text_out = args->owns->field->field_text;
    const unsigned int length = reddo_skeleton_field_rule.put(&put);
    // a text that the field does not take changes nothing
    if (length == REDDO2D_NONE)
    {
        return 1;
    }
    args->owns->field->field_length = length;
    args->owns->field->field_selected = 0;
    skeleton_edit_tree_search_typed(&(SkeletonEditCfg){.state = args->state, .owns = args->owns});
    skeleton_step_replace_typed(&(SkeletonStepCfg){.state = args->state, .owns = args->owns});
    return 1;
}

void skeleton_step_field_bar_put(const SkeletonStepCfg *args)
{
    skeleton_act_field_bar_put(&(SkeletonActCfg){.state = args->state, .owns = args->owns, .field = args->field});
}

void skeleton_step_line_chosen(const SkeletonStepCfg *args)
{
    skeleton_act_line_chosen(
        &(SkeletonActCfg){.state = args->state, .owns = args->owns, .line = args->line, .adds = args->adds});
}

// the hull of the mesh at `line` made again from its image. Its new line, 0 where nothing changed
static unsigned int trace_put(const SkeletonActCfg *args)
{
    Raster image = {0};
    EMBED_CALL(reddo2d_bake.image, Reddo2dBakeCfg, .pose_bake = &args->owns->viewport->pose_sheet.pose_bake,
               .attachment = args->at, .image_out = &image);
    const Reddo2dEditCfg edits = {
        .image_read = &image, .trace_read = &args->state->mesh_edit->trace, .owner = g_skeleton_owner};
    SkeletonActCfg own = *args;
    own.change_out = reddo2d_edit_mesh.traced;
    own.args_read = &edits;
    return skeleton_act_mesh_line_changed(&own);
}

int skeleton_step_trace_made(const SkeletonStepCfg *args)
{
    const SkeletonEditor *const editor = args->state->editor;
    SkeletonMeshEdit *const edit = args->owns->mesh_edit;
    const int several = skeleton_read_mesh_tracing(&(SkeletonReadCfg){.state = args->state});
    if (several && (args->drag != REDDO_TEXT_JOINED))
    {
        // an open pose bake can come from a text where the meshes are regions still, and it then has no image of them
        skeleton_edit_pose_sheet_ended(&(SkeletonEditCfg){.state = args->state, .owns = args->owns});
    }
    if (args->owns->viewport->pose_sheet.pose_bake.cell == EMBED_NULL)
    {
        // with Deformed on, the viewport shows the frame of the store, and no pose bake is open
        skeleton_act_mesh_pose_begun(&(SkeletonActCfg){.state = args->state, .owns = args->owns});
        args->owns->viewport->posed_puts = editor->head.puts;
    }
    if (args->owns->viewport->pose_sheet.pose_bake.cell == EMBED_NULL)
    {
        return 0;
    }
    if (several)
    {
        return skeleton_act_meshes_changed(
                   &(SkeletonActCfg){.state = args->state, .owns = args->owns, .drag = args->drag}, trace_put) != 0u;
    }
    Raster image = {0};
    EMBED_CALL(reddo2d_bake.image, Reddo2dBakeCfg, .pose_bake = &args->owns->viewport->pose_sheet.pose_bake,
               .attachment = edit->mesh.set.attachment, .image_out = &image);
    const Reddo2dEditCfg edits = {.image_read = &image, .trace_read = &edit->trace, .owner = g_skeleton_owner};
    const int made = skeleton_act_mesh_changed(&(SkeletonActCfg){.state = args->state,
                                                                 .owns = args->owns,
                                                                 .change_out = reddo2d_edit_mesh.traced,
                                                                 .args_read = &edits,
                                                                 .drag = args->drag});
    if (made)
    {
        // the bits name vertices of another list
        EMBED_CALL(memor.set, MemoriaCfg, .dst = edit->picks, .val = 0, .bytes = EMBED_SIZEOF(edit->picks));
    }
    return made;
}

void skeleton_step_plot_swept(const SkeletonStepCfg *args)
{
    args->owns->graph->plot_box[2] = args->frame;
    args->owns->graph->plot_box[3] = args->value_f32;
    // the values of the Graph go up, and `top` of the box is thus its least value
    const Reddo2dSelectBox box =
        skeleton_work_box(&(SkeletonWorkCfg){.state = args->state, .drag_read = args->owns->graph->plot_box});
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = args->owns->key_picks->selection, .src = args->owns->key_picks->base,
               .bytes = (embed_word)args->owns->key_picks->bases * EMBED_SIZEOF(unsigned int));
    // the sort keeps each line once
    args->owns->key_picks->selections =
        EMBED_CALL(reddo_skeleton_plot.inside, ReddoSkeletonPlotCfg, .rows = args->owns->graph->graph,
                   .rows_count = args->owns->graph->graph_rows, .keys = args->owns->graph->graph_keys, .box = box,
                   .lines_out = args->owns->key_picks->selection, .count = args->owns->key_picks->bases,
                   .room = REDDO_SKELETON_EDITOR_SHEET_KEYS);
    job_ring_run(args->state->jobs->ring, args->state->jobs->selection_sorted, EMBED_NULL);
}

void skeleton_step_select_put_called(const SkeletonStepCfg *args)
{
    (void)args->args;
    const SkeletonEditor *const editor = args->state->editor;
    const SkeletonSelect *const again = args->owns->selects->again;
    args->owns->selects->again = EMBED_NULL;
    if (again == EMBED_NULL)
    {
        return;
    }
    // the bits of the bones hold while the skeleton keeps the count of its bones
    if ((again->bones != 0ULL) && (again->bones == (unsigned long long)editor->head.bones))
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = args->owns->picks->bone_picks, .src = again->bone_picks,
                   .bytes = EMBED_SIZEOF(args->owns->picks->bone_picks));
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = args->owns->picks->slot_picks, .src = again->slot_picks,
                   .bytes = EMBED_SIZEOF(args->owns->picks->slot_picks));
        // the first is the place of a `slot`, or REDDO2D_NONE
        args->owns->picks->slot_first = (unsigned int)again->first;
        args->owns->picks->pick_bones = editor->head.bones;
        // the cursor is on the row that the view selected, and its line counts from 1
        args->owns->picks->pick_cursor = skeleton_read_cursor_line(&(SkeletonReadCfg){.state = args->state}) - 1ULL;
    }
    if (args->owns->shape->shape != 0u)
    {
        args->owns->weights_others->vertex_count = 0u;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = args->owns->shape->vertex_picks, .src = again->vertex_picks,
                   .bytes = EMBED_SIZEOF(args->owns->shape->vertex_picks));
    }
}

int skeleton_step_transform_pasted_called(const SkeletonStepCfg *args)
{
    SkeletonTransforms *const transforms = args->owns->transforms;
    if (!transforms->asks)
    {
        return 0;
    }
    transforms->asks = 0;
    if (transforms->holds == TRANSFORMS_VERTICES)
    {
        skeleton_call_order_followed(&(SkeletonCallCfg){.state = args->state, .owns = args->owns});
        const ReddoSkeletonVertexOrder *const order = args->owns->transforms_order;
        if ((order->count != transforms->vertices) || (order->shape == 0u))
        {
            return 0;
        }
        const int world = args->args->axes == REDDO2D_AXES_WORLD;
        skeleton_call_transforms_toasted(
            &(SkeletonCallCfg){.state = args->state, .owns = args->owns, .action = "skeleton.toast.paste"});
        return skeleton_step_vertices_pasted(&(SkeletonStepCfg){
            .state = args->state,
            .owns = args->owns,
            .key = args->args->key,
            .paste = &(ReddoSkeletonVertexPaste){.vertex = order->vertex,
                                                 .count = order->count,
                                                 .places = world ? transforms->world : transforms->local,
                                                 .world = world}});
    }
    args->owns->transforms_set->count = 0u;
    args->owns->transforms_set->items = 0u;
    ReddoSkeletonVertexRead read = {.called = skeleton_act_transforms_pasted_used,
                                    .call = &(SkeletonActCfg){.state = args->state, .owns = args->owns},
                                    .at = args->args->axes};
    skeleton_act_vertices_each(
        &(SkeletonActCfg){.state = args->state, .key = args->args->key, .read_vertex_read = &read});
    if ((args->owns->transforms_set->count == 0u) && (args->owns->transforms_set->items == 0u))
    {
        return 0;
    }
    skeleton_call_toasted(&(SkeletonCallCfg){
        .state = args->state,
        .owns = args->owns,
        .toast =
            &(ReddoSkeletonToast){.action = "skeleton.toast.paste",
                                  .things = {"skeleton.toast.bones", "skeleton.toast.attachments"},
                                  .counts = {args->owns->transforms_set->count, args->owns->transforms_set->items}}});
    const int changed = skeleton_step_bones_changed(&(SkeletonStepCfg){.state = args->state,
                                                                       .owns = args->owns,
                                                                       .key = args->args->key,
                                                                       .set = args->owns->transforms_set,
                                                                       .drag = REDDO_TEXT_ALONE});
    skeleton_work_compensate_released(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
    // the bones on show follow the change of animate mode, also where no key takes it
    return changed || (args->state->editor->mode == REDDO_SKELETON_EDITOR_ANIMATE);
}

int skeleton_step_run_stayed(const SkeletonStepCfg *args)
{
    Position cursor = {0ULL, 0ULL};
    const int held = EMBED_CALL(reddo_text.cursor, ReddoTextCfg, .key = args->key, .cursor = &cursor);
    skeleton_text_used(&(SkeletonTextCfg){.key = args->key,
                                          .use = args->use,
                                          .context = args->context,
                                          .run = args->run,
                                          .setup = args->setup,
                                          .lined = args->lined});
    if (skeleton_read_run_put(&(SkeletonReadCfg){.state = args->state, .key = args->key, .run = args->run}) == 0u)
    {
        return 0;
    }
    if (held)
    {
        // the statement keeps its line, and so does each statement after it
        (void)EMBED_CALL(reddo_text.placed, ReddoTextCfg, .key = args->key, .from = {cursor.line, 0ULL});
    }
    job_ring_run(args->state->jobs->ring, args->state->jobs->tree_read, EMBED_NULL);
    if (held && (args->state->picked->attachment_row != REDDO2D_NONE))
    {
        // the picked attachment is the selection of the viewport only while its slot shows it
        skeleton_act_vertices_shaped_called(
            &(SkeletonActCfg){.state = args->state,
                              .owns = args->owns,
                              .args = &(ReddoSkeletonEditorCfg){.key = args->key, .line = cursor.line + 1ULL}});
    }
    return 1;
}

int skeleton_step_line_word_put(const SkeletonStepCfg *args)
{
    ReddoSkeletonChangeWord read = {.run = {.drag = args->drag},
                                    .slot = REDDO2D_NONE,
                                    .attachment = REDDO2D_NONE,
                                    .key_word = args->key_word,
                                    .word = args->word,
                                    .line = args->line};
    if (args->line == 0u)
    {
        return 0;
    }
    return skeleton_step_visible_written(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .key = args->key, .read_change_word = &read});
}

const char *skeleton_step_slider_text(const SkeletonStepCfg *args)
{
    unsigned int place = 0u;
    const unsigned int pane =
        skeleton_call_slider_pane(&(SkeletonCallCfg){.state = args->state, .at = args->at, .place_out = &place});
    if (pane == REDDO_SKELETON_PANES)
    {
        return EMBED_NULL;
    }
    VerbaLinea line = mmgr_line_over(args->owns->slider_text, REDDO_SKELETON_FIELD_BYTES);
    // two places after the point hold each number of a slider
    const double hundredths = (double)arith_round_f32(
        100.0f * skeleton_read_slider_number(&(SkeletonReadCfg){.state = args->state, .pane = pane, .at = place}));
    mmgr_line_general(&line, (hundredths / 100.0) + 0.0, 15u, 0u, EMBED_FALSE);
    (void)mmgr_line_finish(&line);
    return args->owns->slider_text;
}
