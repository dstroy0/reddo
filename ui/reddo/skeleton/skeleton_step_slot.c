// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_step_slot.c: the changes of the slots, the constraints and the events
#include "skeleton_step.h"

void skeleton_step_drawn_followed(const SkeletonStepCfg *args)
{
    SkeletonDrawn *const drawn = args->owns->drawn;
    unsigned int places[REDDO2D_SLOTS];
    if (EMBED_CALL(reddo_skeleton_slot_order.renumbered, ReddoSkeletonSlotOrderCfg, .skeleton_read = args->skeleton,
                   .names_read = (const char (*)[REDDO2D_CHAIN_BYTES])drawn->names, .slots = drawn->slots,
                   .order_out = places))
    {
        args->owns->picked->slot_picked = (args->owns->picked->slot_picked < drawn->slots)
                                              ? places[args->owns->picked->slot_picked]
                                              : args->owns->picked->slot_picked;
        args->owns->picks->slot_first = (args->owns->picks->slot_first < drawn->slots)
                                            ? places[args->owns->picks->slot_first]
                                            : args->owns->picks->slot_first;
        EMBED_CALL(reddo_skeleton_bits.moved, ReddoSkeletonBitsCfg, .bits = args->owns->picks->slot_picks,
                   .words = REDDO_SKELETON_SLOT_WORDS, .places_read = places, .count = drawn->slots);
        skeleton_work_selects_slots_moved(
            &(SkeletonWorkCfg){.state = args->state, .owns = args->owns, .places = places, .count = drawn->slots});
    }
    drawn->slots = args->skeleton->count.slots;
    for (unsigned int slot = 0u; slot < drawn->slots; slot += 1u)
    {
        EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = drawn->names[slot], .src = args->skeleton->slots[slot].name,
                   .cap = REDDO2D_CHAIN_BYTES);
    }
}

// the state of the key button of each folder under Draw Order. `animates` is 1 where the frame on show can take a key
static void step_drawn_folder_states(const SkeletonStepCfg *args, int animates)
{
    const SkeletonDrawn *const drawn = args->state->drawn;
    const SkeletonReadCfg read = {.state = args->state};
    const unsigned int end = skeleton_read_drawn_rows_end(&read);
    unsigned int shown[REDDO2D_SLOTS] = {0u};
    skeleton_read_drawn_order_shown(&(SkeletonReadCfg){.state = args->state, .order = shown});
    for (unsigned int row = drawn->row; row < end; row += 1u)
    {
        if (!skeleton_read_drawn_foldered(&(SkeletonReadCfg){.state = args->state, .row = row}))
        {
            continue;
        }
        unsigned long long bits[REDDO_SKELETON_SLOT_ORDER_WORDS];
        unsigned int keys[REDDO2D_SLOTS] = {0u};
        skeleton_read_drawn_folder_slots(&(SkeletonReadCfg){.state = args->state, .row = row, .bits_out = bits});
        skeleton_read_drawn_order_keyed(&(SkeletonReadCfg){.state = args->state, .order = keys});
        const int changed =
            drawn->changed && EMBED_CALL(reddo_skeleton_slot_order.joined, ReddoSkeletonSlotOrderCfg, .order_out = keys,
                                         .slots = drawn->slots, .bits_read = bits, .order_read = shown);
        const int keyed =
            EMBED_CALL(reddo_skeleton_slot_order.keyed, ReddoSkeletonSlotOrderCfg, .moves_read = drawn->moves,
                       .count = drawn->move_count, .place = skeleton_read_place(&read), .bits_read = bits);
        const unsigned int held = keyed ? REDDO_SKELETON_EDITOR_KEY_KEYED : REDDO_SKELETON_EDITOR_KEY_NONE;
        args->owns->tree->tree[row].key_state =
            !animates ? REDDO_SKELETON_EDITOR_KEY_OFF : (changed ? REDDO_SKELETON_EDITOR_KEY_CHANGED : held);
    }
}

void skeleton_step_drawn_states(const SkeletonStepCfg *args)
{
    const SkeletonDrawn *const drawn = args->state->drawn;
    if (drawn->row >= args->owns->tree->rows)
    {
        return;
    }
    const int own = args->owns->picked->slot_drawn && (args->owns->picked->slot_picked < drawn->slots);
    args->owns->picked->slot_row =
        own ? skeleton_read_tree_row_kept(&(SkeletonReadCfg){
                  .state = args->state,
                  .row = skeleton_read_tree_row_placed(&(SkeletonReadCfg){
                      .state = args->state, .kind = REDDO2D_TREE_DRAWN, .place = args->owns->picked->slot_picked})})
            : args->owns->picked->slot_row;
    const unsigned int keyed = (skeleton_read_drawn_key_frame(&(SkeletonReadCfg){.state = args->state}) ==
                                skeleton_read_place(&(SkeletonReadCfg){.state = args->state}))
                                   ? REDDO_SKELETON_EDITOR_KEY_KEYED
                                   : REDDO_SKELETON_EDITOR_KEY_NONE;
    const unsigned int state = drawn->changed ? REDDO_SKELETON_EDITOR_KEY_CHANGED : keyed;
    // a skeleton with no `slot` has no order to key
    const int animates =
        skeleton_read_inherit_animates(&(SkeletonReadCfg){.state = args->state}) && (drawn->slots != 0u);
    args->owns->tree->tree[drawn->row].key_state = animates ? state : REDDO_SKELETON_EDITOR_KEY_OFF;
    step_drawn_folder_states(args, animates);
}

int skeleton_step_drawn_folder_keyed(const SkeletonStepCfg *args)
{
    SkeletonDrawn *const drawn = args->owns->drawn;
    unsigned int order[REDDO2D_SLOTS] = {0u};
    unsigned int keys[REDDO2D_SLOTS] = {0u};
    skeleton_read_drawn_order_shown(&(SkeletonReadCfg){.state = args->state, .order = order});
    skeleton_read_drawn_order_keyed(&(SkeletonReadCfg){.state = args->state, .order = keys});
    skeleton_read_drawn_folder_slots(
        &(SkeletonReadCfg){.state = args->state, .row = args->at, .bits_out = drawn->folder});
    // the order that the keys show with the new key of the folder
    (void)EMBED_CALL(reddo_skeleton_slot_order.joined, ReddoSkeletonSlotOrderCfg, .order_out = keys,
                     .slots = drawn->slots, .bits_read = drawn->folder, .order_read = order);
    drawn->left = EMBED_CALL(memor.cmp, MemoriaCfg, .src = keys, .other = order,
                             .bytes = (embed_word)drawn->slots * EMBED_SIZEOF(order[0])) != 0;
    args->owns->changes->change_at = skeleton_read_place(&(SkeletonReadCfg){.state = args->state});
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = drawn->change, .src = order, .bytes = EMBED_SIZEOF(drawn->change));
    drawn->changed = 1;
    drawn->keying = REDDO_SKELETON_SLOT_ORDER_FOLDER;
    return skeleton_step_visible_key(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = REDDO_TEXT_ALONE});
}

int skeleton_step_drawn_changed(const SkeletonStepCfg *args)
{
    // a change of another frame went with that frame
    args->owns->changes->change_at = skeleton_read_place(&(SkeletonReadCfg){.state = args->state});
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = args->owns->drawn->change, .src = args->order,
               .bytes = EMBED_SIZEOF(args->owns->drawn->change));
    args->owns->drawn->changed = 1;
    if (args->keys || (args->state->tools->auto_key != 0))
    {
        args->owns->drawn->keying = args->keys ? REDDO_SKELETON_SLOT_ORDER_WHOLE : REDDO_SKELETON_SLOT_ORDER_NEEDED;
        return skeleton_step_visible_key(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = REDDO_TEXT_ALONE});
    }
    job_ring_run(args->state->jobs->ring, args->state->jobs->frame_read, EMBED_NULL);
    return 0;
}

int skeleton_step_drawn_moved(const SkeletonStepCfg *args)
{
    const SkeletonEditor *const editor = args->state->editor;
    unsigned int order[REDDO2D_SLOTS] = {0u};
    skeleton_read_drawn_order_shown(&(SkeletonReadCfg){.state = args->state, .order = order});
    if (!EMBED_CALL(reddo_skeleton_slot_order.moved, ReddoSkeletonSlotOrderCfg, .order_out = order,
                    .slots = args->owns->drawn->slots, .slot = args->slot, .count = args->count, .place = args->place))
    {
        return 0;
    }
    if (editor->mode != REDDO_SKELETON_EDITOR_SETUP)
    {
        return skeleton_read_inherit_animates(&(SkeletonReadCfg){.state = args->state}) &&
               skeleton_step_drawn_changed(
                   &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .order = order, .keys = 0});
    }
    // The cursor stays on the `slot`, or on the picked attachment. In setup mode the place of a `slot` is its number,
    // and thus its statement goes to the line of the `slot` at the new place
    const int drags = (args->state->picked->slot_picked != REDDO2D_NONE) ||
                      skeleton_read_folder_picked(&(SkeletonReadCfg){.state = args->state});
    const unsigned int own = drags ? skeleton_read_drawn_row_at(&(SkeletonReadCfg){
                                         .state = args->state, .place = args->owns->drawn->slots - 1u - args->place})
                                   : args->state->picked->attachment_row;
    ReddoSkeletonChangeDrawn setup = {.run = {.drag = REDDO_TEXT_BEGUN},
                                      .slots = args->owns->drawn->slots,
                                      .order = order,
                                      .line = (own < args->state->tree->rows) ? args->state->tree->tree[own].line : 0u};
    if (setup.line == 0u)
    {
        return 0;
    }
    skeleton_text_used(&(SkeletonTextCfg){
        .key = editor->key, .use = reddo_skeleton_change.drawn, .context = &setup, .run = &setup.run, .lined = 1});
    const unsigned int line =
        skeleton_read_run_put(&(SkeletonReadCfg){.state = args->state, .key = editor->key, .run = &setup.run});
    if (line == 0u)
    {
        return 0;
    }
    skeleton_work_cursor_placed(&(SkeletonWorkCfg){.state = args->state, .key = editor->key, .line_u64 = line});
    job_ring_run(args->state->jobs->ring, args->state->jobs->tree_read, EMBED_NULL);
    return 1;
}

int skeleton_step_event_changed(const SkeletonStepCfg *args)
{
    ReddoSkeletonEventChange *change = skeleton_work_event_change_found(
        &(SkeletonWorkCfg){.state = args->state, .owns = args->owns, .event = args->event});
    if ((change == EMBED_NULL) && (args->owns->event->change_count < EVENT_CHANGES))
    {
        change = &args->owns->event->changes[args->owns->event->change_count];
        args->owns->event->change_count += 1u;
    }
    if (change == EMBED_NULL)
    {
        return 0;
    }
    *change = (ReddoSkeletonEventChange){args->event, 0u, *args->values};
    // a change of another frame went with that frame
    args->owns->changes->change_at = skeleton_read_place(&(SkeletonReadCfg){.state = args->state});
    args->owns->event->serial += 1ULL;
    if (args->keys || (args->state->tools->auto_key != 0))
    {
        change->keying = 1u;
        return skeleton_step_visible_key(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = REDDO_TEXT_ALONE});
    }
    job_ring_run(args->state->jobs->ring, args->state->jobs->frame_read, EMBED_NULL);
    return 0;
}

int skeleton_step_event_put(const SkeletonStepCfg *args)
{
    const ReddoSkeletonEventRead *const read = &args->owns->event->read;
    const unsigned int amount =
        skeleton_read_event_amount(&(SkeletonReadCfg){.state = args->state, .field = args->field});
    const int numbered = amount < REDDO2D_EVENT_VALUES;
    const double kept = numbered ? EMBED_CALL(reddo_skeleton_event_field.kept, ReddoSkeletonEventFieldCfg,
                                              .field = args->field, .number = args->number)
                                 : args->number;
    // a number past a bound can give the value on show, which changes nothing
    if (numbered && (kept == read->values.amounts[amount]))
    {
        return 0;
    }
    if (args->state->editor->mode == REDDO_SKELETON_EDITOR_ANIMATE)
    {
        ReddoSkeletonEventValues values = read->values;
        if (numbered)
        {
            values.amounts[amount] = kept;
        }
        else
        {
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = values.string, .src = args->text,
                       .bytes = (embed_word)args->length);
            values.string[args->length] = '\0';
        }
        return skeleton_step_event_changed(&(SkeletonStepCfg){
            .state = args->state, .owns = args->owns, .event = read->event, .values = &values, .keys = 0});
    }
    char word[REDDO_SKELETON_EVENT_WORD];
    const ReddoSkeletonEventFieldCfg stated = {
        .field = args->field, .number = kept, .text = args->text, .length = args->length, .word_out = word};
    return skeleton_step_line_word_put(&(SkeletonStepCfg){.state = args->state,
                                                          .owns = args->owns,
                                                          .key = args->state->editor->key,
                                                          .line = read->line,
                                                          .key_word = reddo_skeleton_event_field.key(&stated),
                                                          .word = reddo_skeleton_event_field.word(&stated),
                                                          .drag = REDDO_TEXT_ALONE});
}

int skeleton_step_event_typed(const SkeletonStepCfg *args)
{
    if (skeleton_call_event_text(&(SkeletonCallCfg){.state = args->state, .owns = args->owns, .field = args->field}) ==
        EMBED_NULL)
    {
        return 0;
    }
    const unsigned int amount =
        skeleton_read_event_amount(&(SkeletonReadCfg){.state = args->state, .field = args->field});
    if (amount >= REDDO2D_EVENT_VALUES)
    {
        // a text that is the text on show changes nothing
        const int same = EMBED_CALL(
            cellul.eq, CatenaFinitaCfg,
            .src = skeleton_read_event_field_text(&(SkeletonReadCfg){.state = args->state, .field = args->field}),
            .other = args->text, .cap = REDDO_SKELETON_FIELD_LONG);
        return !same && skeleton_step_event_put(&(SkeletonStepCfg){.state = args->state,
                                                                   .owns = args->owns,
                                                                   .field = args->field,
                                                                   .number = 0.0,
                                                                   .text = args->text,
                                                                   .length = args->length});
    }
    double number = 0.0;
    return EMBED_CALL(reddo_skeleton_event_field.typed, ReddoSkeletonEventFieldCfg, .field = args->field,
                      .number = args->owns->event->read.values.amounts[amount], .text = args->text,
                      .length = args->length, .number_out = &number) &&
           skeleton_step_event_put(&(SkeletonStepCfg){.state = args->state,
                                                      .owns = args->owns,
                                                      .field = args->field,
                                                      .number = number,
                                                      .text = EMBED_NULL,
                                                      .length = 0ULL});
}

int skeleton_step_event_stepped(const SkeletonStepCfg *args)
{
    const unsigned int amount =
        (skeleton_call_event_text(&(SkeletonCallCfg){.state = args->state, .owns = args->owns, .field = args->field}) !=
         EMBED_NULL)
            ? skeleton_read_event_amount(&(SkeletonReadCfg){.state = args->state, .field = args->field})
            : REDDO2D_EVENT_VALUES;
    if (amount >= REDDO2D_EVENT_VALUES)
    {
        return 0;
    }
    return skeleton_step_event_put(&(SkeletonStepCfg){
        .state = args->state,
        .owns = args->owns,
        .field = args->field,
        .number = EMBED_CALL(reddo_skeleton_event_field.stepped, ReddoSkeletonEventFieldCfg, .field = args->field,
                             .number = args->owns->event->read.values.amounts[amount], .steps = args->steps),
        .text = EMBED_NULL,
        .length = 0ULL});
}

int skeleton_step_event_keyed_called(const SkeletonStepCfg *args)
{
    if ((args->args->at >= args->state->tree->rows) ||
        (args->state->tree->tree[args->args->at].kind != REDDO2D_TREE_EVENT) ||
        !skeleton_read_inherit_animates(&(SkeletonReadCfg){.state = args->state}))
    {
        return 0;
    }
    ReddoSkeletonEventRead read;
    const int taken =
        skeleton_call_event_taken(&(SkeletonCallCfg){.state = args->state,
                                                     .owns = args->owns,
                                                     .event = args->state->tree->tree_places[args->args->at],
                                                     .read_out_out = &read}) &&
        read.values.whole;
    return taken &&
           skeleton_step_event_changed(&(SkeletonStepCfg){
               .state = args->state, .owns = args->owns, .event = read.event, .values = &read.values, .keys = 1});
}

unsigned int skeleton_step_event_made_called(const SkeletonStepCfg *args)
{
    const unsigned int line = skeleton_step_event_written(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .key = args->args->key});
    if (line == 0u)
    {
        return 0u;
    }
    job_ring_run(args->state->jobs->ring, args->state->jobs->tree_read, EMBED_NULL);
    // the new event becomes the pick, and its properties show
    job_ring_run(
        args->state->jobs->ring, args->state->jobs->tree_picked,
        &(ReddoSkeletonEditorCfg){
            .at = skeleton_call_tree_row_lined(&(SkeletonCallCfg){
                .state = args->state, .kinds = REDDO_SKELETON_TREE_KIND(REDDO2D_TREE_EVENT), .line_u64 = line})});
    return line;
}

int skeleton_step_inherit_changed(const SkeletonStepCfg *args)
{
    if (!skeleton_read_inherit_animates(&(SkeletonReadCfg){.state = args->state}))
    {
        return 0;
    }
    // a change of another frame went with that frame
    args->owns->changes->change_at = skeleton_read_place(&(SkeletonReadCfg){.state = args->state});
    const int keying = args->keys || (args->state->tools->auto_key != 0);
    for (unsigned int bone = 0u; bone < REDDO2D_BONES; bone += 1u)
    {
        if (EMBED_CALL(reddo_skeleton_bits.held, ReddoSkeletonBitsCfg, .bits_read = args->picks,
                       .words = REDDO2D_POSE_BONE_WORDS, .at = bone))
        {
            const unsigned long long bit = 1ULL << (bone % 64u);
            args->owns->inherit->change[bone] = args->codes[bone];
            args->owns->inherit->changed[bone / 64u] |= bit;
            args->owns->inherit->keying[bone / 64u] |= keying ? bit : 0ULL;
        }
    }
    if (keying)
    {
        return skeleton_step_visible_key(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = REDDO_TEXT_ALONE});
    }
    job_ring_run(args->state->jobs->ring, args->state->jobs->frame_read, EMBED_NULL);
    return 0;
}

int skeleton_step_deform_automatic(const SkeletonStepCfg *args)
{
    int written = 0;
    if (args->state->tools->auto_key != 0)
    {
        skeleton_work_deform_keying(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
        written =
            skeleton_step_visible_key(&(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = args->drag});
    }
    skeleton_act_pose_bones_posed(&(SkeletonActCfg){.state = args->state, .owns = args->owns});
    return written;
}

int skeleton_step_deform_reset_called(const SkeletonStepCfg *args)
{
    if (args->state->editor->mode != REDDO_SKELETON_EDITOR_ANIMATE)
    {
        return 0;
    }
    ReddoSkeletonVertexRead read = {.called = skeleton_edit_deform_reset_used,
                                    .call = &(SkeletonEditCfg){.state = args->state, .owns = args->owns}};
    skeleton_act_vertices_each(
        &(SkeletonActCfg){.state = args->state, .key = args->args->key, .read_vertex_read = &read});
    if (read.answer != 0u)
    {
        (void)skeleton_step_deform_automatic(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = REDDO_TEXT_ALONE});
    }
    return read.answer != 0u;
}

int skeleton_step_visible_key(const SkeletonStepCfg *args)
{
    unsigned int tools[REDDO2D_BONES] = {0u};
    return skeleton_step_pose_keyed(&(SkeletonStepCfg){.state = args->state,
                                                       .owns = args->owns,
                                                       .timelines = tools,
                                                       .lines = EMBED_NULL,
                                                       .lines_count = 0u,
                                                       .drag = args->drag});
}

int skeleton_step_separate_written(const SkeletonStepCfg *args)
{
    if (!skeleton_call_keys_picked(&(SkeletonCallCfg){.state = args->state,
                                                      .owns = args->owns,
                                                      .every = 1,
                                                      .kept = skeleton_call_separate_kept,
                                                      .context = args->press_out}))
    {
        return 0;
    }
    skeleton_text_used(&(SkeletonTextCfg){
        .key = args->state->editor->key,
        .use = skeleton_text_use,
        .context = &(SkeletonTextUse){skeleton_call_separate_skeleton_used_used,
                                      &(SkeletonCallCfg){.state = args->state, .owns = args->owns}, args->press_out}});
    return args->press_out->changed && skeleton_step_keys_written(&(SkeletonStepCfg){.state = args->state,
                                                                                     .owns = args->owns,
                                                                                     .write = REDDO2D_DOPESHEET_MOVED,
                                                                                     .shift = 0.0,
                                                                                     .drag = REDDO_TEXT_ALONE});
}

int skeleton_step_slot_separated_called(const SkeletonStepCfg *args)
{
    (void)args->args;
    const unsigned int slot = args->state->picked->slot_picked;
    if ((slot >= REDDO2D_SLOTS) || !skeleton_read_inherit_animates(&(SkeletonReadCfg){.state = args->state}))
    {
        return 0;
    }
    // each selected `slot` takes the state that the `slot` on show goes to
    SeparatePress press = {.separate = (args->owns->separate->faded[slot] == 0u) ? 1u : 0u};
    (void)skeleton_step_tint_picked(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .picks_out = press.slots});
    const int written = skeleton_step_separate_written(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .press_out = &press});
    // a write that the view refuses leaves the checks as they were
    for (unsigned int at = 0u; (written || !press.changed) && (at < args->state->slot->count); at += 1u)
    {
        args->owns->separate->faded[at] =
            skeleton_read_slot_among(&(SkeletonReadCfg){.state = args->state, .picks = press.slots, .slot = at})
                ? press.separate
                : args->owns->separate->faded[at];
    }
    return written;
}

int skeleton_step_sequence_written(const SkeletonStepCfg *args)
{
    // a write with no line is for the attachment of the properties, as one step of undo
    args->write_out_out->line =
        (args->write_out_out->line != 0u) ? args->write_out_out->line : args->state->sequence->read.row_line;
    return skeleton_step_run_stayed(&(SkeletonStepCfg){.state = args->state,
                                                       .owns = args->owns,
                                                       .key = args->state->editor->key,
                                                       .run = &args->write_out_out->run,
                                                       .lined = 1,
                                                       .use = reddo_skeleton_sequence_made,
                                                       .context = args->write_out_out});
}

// The sequence of the attachment at the line `line` made from its image where `turns_on` is 1, else taken out. `drag`
// is the step of undo. 1 where the text changed, and 0 for an attachment that has that state
static int sequence_one_turned(const SkeletonStepCfg *args, unsigned int line, int turns_on, unsigned int drag)
{
    ReddoSkeletonSequenceRead read = {.row_line = line, .keyer = REDDO2D_NONE};
    skeleton_text_used(
        &(SkeletonTextCfg){.key = args->state->editor->key,
                           .use = skeleton_text_use,
                           .context = &(SkeletonTextUse){skeleton_call_sequence_read_used,
                                                         &(SkeletonCallCfg){.state = args->state}, &read}});
    if (!read.found || ((read.sequence.count == 0u) != turns_on))
    {
        return 0;
    }
    char path[PATH_MAX_LEN];
    ReddoSkeletonSequenceWrite write = {.line = line, .finds = turns_on, .run = {.drag = drag}};
    if (turns_on)
    {
        skeleton_read_folder(&(SkeletonReadCfg){.state = args->state, .folder = path});
        write.folder = path;
    }
    else if (!EMBED_CALL(reddo_skeleton_sequence.path, ReddoSkeletonSequenceCfg, .read = &read, .text_out = path))
    {
        return 0;
    }
    write.path = turns_on ? EMBED_NULL : path;
    return skeleton_step_sequence_written(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .write_out_out = &write});
}

// the first of the `count` lines at `lines` before the line `before` from the end of the text, 0 for none
static unsigned int sequence_line_before(const unsigned int *lines, unsigned int count, unsigned int before)
{
    unsigned int line = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        line = ((lines[at] < before) && (lines[at] > line)) ? lines[at] : line;
    }
    return line;
}

int skeleton_step_sequence_turned(const SkeletonStepCfg *args)
{
    const ReddoSkeletonSequenceRead *const read = &args->state->sequence->read;
    const int turns_on = read->sequence.count == 0u;
    unsigned int count = 0u;
    unsigned int *const lines = skeleton_step_tree_nodes_taken(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .count_out = &count});
    if (lines == EMBED_NULL)
    {
        return sequence_one_turned(args, read->row_line, turns_on, REDDO_TEXT_ALONE);
    }
    // each node of an attachment gives way to its line, and each other node to 0
    unsigned int attachments = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int row = SKELETON_READ_FOUND(reddo_skeleton_tree_find.noded, .node = lines[at]);
        const int own =
            (REDDO2D_SKELETON_KIND(lines[at]) == REDDO2D_NODE_ATTACHMENT) && (row < args->state->tree->rows);
        lines[at] = own ? args->state->tree->tree[row].line : 0u;
        attachments += own ? 1u : 0u;
    }
    // A change of an attachment moves the lines after it alone. Thus the last attachment of the text goes first
    int changed = 0;
    unsigned int line = sequence_line_before(lines, count, ~0u);
    while (line != 0u)
    {
        const unsigned int drag =
            (attachments < 2u) ? REDDO_TEXT_ALONE : (changed ? REDDO_TEXT_JOINED : REDDO_TEXT_BEGUN);
        changed = sequence_one_turned(args, line, turns_on, drag) || changed;
        line = sequence_line_before(lines, count, line);
    }
    g_platform_guard->buf_release(lines, g_skeleton_owner);
    return changed;
}

int skeleton_step_sequence_ranged(const SkeletonStepCfg *args)
{
    ReddoSkeletonSequenceWrite write = {.path = EMBED_NULL};
    return EMBED_CALL(reddo_skeleton_sequence.ranged, ReddoSkeletonSequenceCfg, .read = &args->state->sequence->read,
                      .text = args->text, .length = args->length, .sequence_out = &write.sequence) &&
           skeleton_step_sequence_written(
               &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .write_out_out = &write});
}

int skeleton_step_sequence_changed(const SkeletonStepCfg *args)
{
    const ReddoSkeletonSequenceRead *const read = &args->owns->sequence->read;
    if (!skeleton_read_inherit_animates(&(SkeletonReadCfg){.state = args->state}) ||
        (read->keyer >= REDDO2D_ATTACHMENTS))
    {
        return 0;
    }
    EMBED_CALL(reddo_skeleton_sequence.amounts, ReddoSkeletonSequenceCfg, .read = read, .row = args->amount,
               .number = args->value, .amounts_out = args->owns->sequence->change[read->keyer]);
    const unsigned long long bit = 1ULL << (read->keyer % 64u);
    // a change of another frame went with that frame
    args->owns->changes->change_at = skeleton_read_place(&(SkeletonReadCfg){.state = args->state});
    args->owns->sequence->changed[read->keyer / 64u] |= bit;
    args->owns->sequence->serial += 1ULL;
    if (args->keys || (args->state->tools->auto_key != 0))
    {
        args->owns->sequence->keying[read->keyer / 64u] |= bit;
        return skeleton_step_visible_key(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = REDDO_TEXT_ALONE});
    }
    job_ring_run(args->state->jobs->ring, args->state->jobs->frame_read, EMBED_NULL);
    return 0;
}

int skeleton_step_sequence_number_given(const SkeletonStepCfg *args)
{
    const ReddoSkeletonSequenceRead *const read = &args->owns->sequence->read;
    const double kept = EMBED_CALL(reddo_skeleton_sequence.ended, ReddoSkeletonSequenceCfg, .read = read,
                                   .row = args->row, .number = args->number);
    if (kept == skeleton_read_sequence_number_held(&(SkeletonReadCfg){.state = args->state, .row = args->row}))
    {
        return 0;
    }
    if (args->row == REDDO_SKELETON_SEQUENCE_FPS)
    {
        return skeleton_step_sequence_changed(&(SkeletonStepCfg){.state = args->state,
                                                                 .owns = args->owns,
                                                                 .amount = REDDO2D_SEQUENCE_DELAY,
                                                                 .value = 1.0 / kept,
                                                                 .keys = 0});
    }
    if (skeleton_read_sequence_animates(&(SkeletonReadCfg){.state = args->state}))
    {
        return skeleton_step_sequence_changed(&(SkeletonStepCfg){
            .state = args->state, .owns = args->owns, .amount = REDDO2D_SEQUENCE_INDEX, .value = kept, .keys = 0});
    }
    ReddoSkeletonSequenceWrite write = {.sequence = read->sequence};
    // the bounds keep the frame a whole number under REDDO2D_SEQUENCE_IMAGES
    write.sequence.setup = (unsigned int)kept;
    return skeleton_step_sequence_written(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .write_out_out = &write});
}

int skeleton_step_sequence_typed(const SkeletonStepCfg *args)
{
    if (skeleton_read_sequence_text(&(SkeletonReadCfg){.state = args->state, .at = args->at}) == EMBED_NULL)
    {
        return 0;
    }
    const unsigned int row = args->owns->sequence->rows[args->at];
    char act = '=';
    float operand = 0.0f;
    ReddoSkeletonMath math;
    if (row == REDDO_SKELETON_SEQUENCE_PATH)
    {
        return (args->length < REDDO2D_CHAIN_BYTES) &&
               skeleton_step_image_path_put(&(SkeletonStepCfg){
                   .state = args->state, .owns = args->owns, .key = args->state->editor->key, .path = args->text});
    }
    if (row == REDDO_SKELETON_SEQUENCE_RANGE)
    {
        return skeleton_step_sequence_ranged(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .text = args->text, .length = args->length});
    }
    // a number of a row is far inside the range of a float
    return EMBED_CALL(reddo_skeleton_number.read, ReddoSkeletonNumberCfg, .text = args->text, .length = args->length,
                      .math_out = &math, .act_out = &act, .number_out = &operand) &&
           skeleton_step_sequence_number_given(&(SkeletonStepCfg){
               .state = args->state,
               .owns = args->owns,
               .row = row,
               .number = (double)EMBED_CALL(reddo_skeleton_number.acted, ReddoSkeletonNumberCfg, .act = act,
                                            .number = (float)skeleton_read_sequence_number_held(
                                                &(SkeletonReadCfg){.state = args->state, .row = row}),
                                            .operand = operand, .math = &math)});
}

int skeleton_step_sequence_stepped(const SkeletonStepCfg *args)
{
    if ((skeleton_read_sequence_text(&(SkeletonReadCfg){.state = args->state, .at = args->at}) == EMBED_NULL) ||
        (args->owns->sequence->rows[args->at] == REDDO_SKELETON_SEQUENCE_RANGE) ||
        (args->owns->sequence->rows[args->at] == REDDO_SKELETON_SEQUENCE_PATH))
    {
        return 0;
    }
    const unsigned int row = args->owns->sequence->rows[args->at];
    // a step of a frame is a whole one, also a fine step
    const double whole = (args->steps > 0.0f) ? 1.0 : -1.0;
    return skeleton_step_sequence_number_given(&(SkeletonStepCfg){
        .state = args->state,
        .owns = args->owns,
        .row = row,
        .number = skeleton_read_sequence_number_held(&(SkeletonReadCfg){.state = args->state, .row = row}) +
                  ((row == REDDO_SKELETON_SEQUENCE_FPS) ? (double)args->steps : whole)});
}

int skeleton_step_sequence_pressed(const SkeletonStepCfg *args)
{
    const unsigned int row = (args->at < args->owns->sequence->row_count) ? args->owns->sequence->rows[args->at]
                                                                          : REDDO_SKELETON_SEQUENCE_RANGE;
    if (skeleton_read_sequence_locked(&(SkeletonReadCfg){.state = args->state, .row = row}))
    {
        return 0;
    }
    if (row == REDDO_SKELETON_SEQUENCE_CHECK)
    {
        return skeleton_step_sequence_turned(&(SkeletonStepCfg){.state = args->state, .owns = args->owns});
    }
    const unsigned int moded =
        EMBED_CALL(reddo_skeleton_sequence.moded, ReddoSkeletonSequenceCfg, .row = row, .word = args->word_u32);
    const double mode = (double)moded;
    return (moded != REDDO2D_NONE) && (mode != args->owns->sequence->read.amounts[REDDO2D_SEQUENCE_MODE]) &&
           skeleton_step_sequence_changed(&(SkeletonStepCfg){
               .state = args->state, .owns = args->owns, .amount = REDDO2D_SEQUENCE_MODE, .value = mode, .keys = 0});
}

int skeleton_step_sequence_key(const SkeletonStepCfg *args)
{
    const ReddoSkeletonSequenceRead *const read = &args->owns->sequence->read;
    return (args->at < args->owns->sequence->row_count) &&
           (args->owns->sequence->rows[args->at] == REDDO_SKELETON_SEQUENCE_RANGE) &&
           skeleton_step_sequence_changed(&(SkeletonStepCfg){.state = args->state,
                                                             .owns = args->owns,
                                                             .amount = REDDO2D_SEQUENCE_MODE,
                                                             .value = read->amounts[REDDO2D_SEQUENCE_MODE],
                                                             .keys = 1});
}

unsigned int skeleton_step_event_written(const SkeletonStepCfg *args)
{
    const int sound = (args->owns->picked->file_row < args->owns->tree->rows) &&
                      (args->owns->tree->tree[args->owns->picked->file_row].kind == REDDO2D_TREE_SOUND);
    ReddoSkeletonChangeBlock made = {.slot = REDDO2D_NONE,
                                     .block_made = reddo2d_edit_event.made,
                                     .word = sound ? args->owns->tree->tree[args->owns->picked->file_row].name
                                                   : EMBED_NULL};
    const unsigned int line =
        skeleton_call_skin_new_written(&(SkeletonCallCfg){.state = args->state, .key = args->key, .made_out = &made});
    skeleton_step_folder_record_taken(&(SkeletonStepCfg){
        .state = args->state, .owns = args->owns, .key = args->key, .kind = REDDO2D_TREE_EVENT, .line = line});
    return line;
}

int skeleton_step_slot_changes_shown(const SkeletonStepCfg *args)
{
    // a change of another frame went with that frame
    args->owns->changes->change_at = skeleton_read_place(&(SkeletonReadCfg){.state = args->state});
    args->owns->slot->serial += 1ULL;
    if (args->keys)
    {
        return skeleton_step_visible_key(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = args->drag});
    }
    job_ring_run(args->state->jobs->ring, args->state->jobs->frame_read, EMBED_NULL);
    return 0;
}

int skeleton_step_slots_changed(const SkeletonStepCfg *args)
{
    const int keyed = args->keys || (args->state->tools->auto_key != 0);
    unsigned long long picks[REDDO_SKELETON_SLOT_WORDS] = {0ULL};
    if (!skeleton_read_inherit_animates(&(SkeletonReadCfg){.state = args->state}) ||
        (skeleton_step_tint_picked(&(SkeletonStepCfg){.state = args->state, .owns = args->owns, .picks_out = picks}) ==
         REDDO2D_NONE))
    {
        return 0;
    }
    for (unsigned int slot = 0u; slot < args->owns->slot->count; slot += 1u)
    {
        if (!skeleton_read_slot_among(&(SkeletonReadCfg){.state = args->state, .picks = picks, .slot = slot}) ||
            ((args->dark_read != EMBED_NULL) && (args->owns->slot->tinted[slot] == 0u)))
        {
            continue;
        }
        const unsigned int color =
            EMBED_CALL(reddo_skeleton_color.packed, ReddoSkeletonColorCfg, .channels = args->owns->slot->now[slot],
                       .count = REDDO_SKELETON_SLOT_LIGHTS);
        const unsigned int dark = EMBED_CALL(reddo_skeleton_color.packed, ReddoSkeletonColorCfg,
                                             .channels = &args->owns->slot->now[slot][REDDO_SKELETON_SLOT_LIGHTS],
                                             .count = REDDO_SKELETON_SLOT_CHANNELS - REDDO_SKELETON_SLOT_LIGHTS);
        skeleton_work_slot_change_put(
            &(SkeletonWorkCfg){.state = args->state,
                               .owns = args->owns,
                               .slot = slot,
                               .parts = args->parts,
                               .color = color,
                               .dark_u32 = (args->dark_read != EMBED_NULL) ? *args->dark_read : dark,
                               .keys = keyed});
    }
    return skeleton_step_slot_changes_shown(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .keys = keyed, .drag = args->drag});
}

int skeleton_step_slots_written(const SkeletonStepCfg *args)
{
    ReddoSkeletonChangeKeys write = {
        .run = {.drag = args->drag}, .count = args->state->slot->count, .key_word = args->key_word};
    if ((args->state->editor->mode != REDDO_SKELETON_EDITOR_SETUP) ||
        (skeleton_step_tint_picked(
             &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .picks_out = write.picks}) == REDDO2D_NONE))
    {
        return 0;
    }
    for (unsigned int slot = 0u; slot < args->state->slot->count; slot += 1u)
    {
        const int stays = args->tinted && (args->state->slot->tinted[slot] == 0u);
        write.picks[slot / 64u] &= ~((stays ? 1ULL : 0ULL) << (slot % 64u));
        write.words[slot] = args->word;
    }
    return skeleton_step_run_stayed(&(SkeletonStepCfg){.state = args->state,
                                                       .owns = args->owns,
                                                       .key = args->state->editor->key,
                                                       .run = &write.run,
                                                       .use = reddo_skeleton_change.slotted,
                                                       .setup = 1,
                                                       .context = &write});
}

int skeleton_step_slot_colored(const SkeletonStepCfg *args)
{
    ReddoSkeletonSlotShown shown;
    skeleton_act_slot_shown(
        &(SkeletonActCfg){.state = args->state, .owns = args->owns, .shown_out_slot_shown = &shown});
    if (!shown.offered || (args->dark && !shown.tinted) || (args->color == (args->dark ? shown.dark : shown.color)))
    {
        return 0;
    }
    if (args->dark && !shown.locked)
    {
        // a dark color says that Tint Black is on, and thus the default stays in the statement
        char word[REDDO_SKELETON_FIELD_BYTES];
        EMBED_CALL(reddo_skeleton_color.digits, ReddoSkeletonColorCfg, .color = args->color, .count = COLOR_DIGITS,
                   .text_out = word);
        return skeleton_step_slots_written(
            &(SkeletonStepCfg){.state = args->state,
                               .owns = args->owns,
                               .key_word = skeleton_key_word(SKELETON_RULES_SLOT, STATEMENT_NUMBER, REDDO2D_SLOT_DARK),
                               .word = word,
                               .tinted = 1,
                               .drag = args->drag});
    }
    // each selected `slot` keeps its own alpha where the color alone changes, and its own color with the alpha
    const unsigned int light = EMBED_CALL(reddo_skeleton_slot_color.parts, ReddoSkeletonSlotColorCfg,
                                          .color = args->color, .other = shown.color);
    return args->dark ? skeleton_step_slots_changed(&(SkeletonStepCfg){.state = args->state,
                                                                       .owns = args->owns,
                                                                       .parts = REDDO_SKELETON_SLOT_COLOR_BIT,
                                                                       .dark_read = &args->color,
                                                                       .keys = 0,
                                                                       .drag = args->drag})
                      : skeleton_step_tint_put(&(SkeletonStepCfg){.state = args->state,
                                                                  .owns = args->owns,
                                                                  .parts = light,
                                                                  .color = args->color,
                                                                  .drag = args->drag});
}

int skeleton_step_slot_keyed_called(const SkeletonStepCfg *args)
{
    ReddoSkeletonSlotShown shown;
    skeleton_act_slot_shown(
        &(SkeletonActCfg){.state = args->state, .owns = args->owns, .shown_out_slot_shown = &shown});
    if (!shown.offered || (args->args->at >= REDDO_SKELETON_SLOT_PARTS))
    {
        return 0;
    }
    const unsigned int parts =
        shown.separate ? (1u << args->args->at) : (REDDO_SKELETON_SLOT_COLOR_BIT | REDDO_SKELETON_SLOT_ALPHA_BIT);
    return skeleton_step_slots_changed(&(SkeletonStepCfg){.state = args->state,
                                                          .owns = args->owns,
                                                          .parts = parts,
                                                          .dark_read = EMBED_NULL,
                                                          .keys = 1,
                                                          .drag = REDDO_TEXT_ALONE});
}

unsigned int skeleton_step_tint_picked(const SkeletonStepCfg *args)
{
    unsigned int count = 0u;
    unsigned int *const nodes = skeleton_step_tree_nodes_taken(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .count_out = &count});
    const unsigned int lead =
        EMBED_CALL(reddo_skeleton_tree_find.slotted, ReddoSkeletonTreeFindCfg, .nodes_read = nodes,
                   .count = (nodes != EMBED_NULL) ? count : 0u, .places_read = args->state->slot->owners,
                   .slots = args->state->slot->count, .bits_out = args->picks_out, .words = REDDO_SKELETON_SLOT_WORDS);
    if (nodes != EMBED_NULL)
    {
        g_platform_guard->buf_release(nodes, g_skeleton_owner);
    }
    return lead;
}

// What the Color view changes: the slots of the selection in animate mode. In setup mode it is the selected slots, else
// the selected attachments, else the selected bones. The bits of them go into `picks`, of REDDO2D_ATTACHMENTS bits. The
// answer is the first one, REDDO2D_NONE for none, and its kind goes into `kind_out`, a REDDO2D_SKELETON_* or
// REDDO2D_NODE_ATTACHMENT
static unsigned int tint_target(const SkeletonStepCfg *args, unsigned int *kind_out, unsigned long long *picks)
{
    static const unsigned int s_kinds[3] = {REDDO2D_SKELETON_SLOT, REDDO2D_NODE_ATTACHMENT, REDDO2D_SKELETON_BONE};
    EMBED_CALL(memor.set, MemoriaCfg, .dst = picks, .val = 0u,
               .bytes = (REDDO2D_ATTACHMENTS / 64u) * EMBED_SIZEOF(unsigned long long));
    *kind_out = REDDO2D_SKELETON_SLOT;
    if (args->state->editor->mode != REDDO_SKELETON_EDITOR_SETUP)
    {
        return skeleton_step_tint_picked(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .picks_out = picks});
    }
    const unsigned int rooms[3] = {args->state->slot->count, args->state->slot->attachments,
                                   args->state->editor->head.bones};
    unsigned int count = 0u;
    unsigned int *const nodes = skeleton_step_tree_nodes_taken(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .count_out = &count});
    unsigned int lead = REDDO2D_NONE;
    for (unsigned int type = 0u; (nodes != EMBED_NULL) && (lead == REDDO2D_NONE) && (type < 3u); type += 1u)
    {
        for (unsigned int node = 0u; node < count; node += 1u)
        {
            const unsigned int at = nodes[node] - REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_KIND(nodes[node]), 0u);
            if ((REDDO2D_SKELETON_KIND(nodes[node]) == s_kinds[type]) && (at < rooms[type]))
            {
                picks[at / 64u] |= 1ULL << (at % 64u);
                lead = (lead == REDDO2D_NONE) ? at : lead;
                *kind_out = s_kinds[type];
            }
        }
    }
    if (nodes != EMBED_NULL)
    {
        g_platform_guard->buf_release(nodes, g_skeleton_owner);
    }
    return lead;
}

// the color 0xRRGGBBAA of the thing `at` of the kind `kind`, as tint_target gives them. A bone has a whole alpha
static unsigned int tint_color(const SkeletonStepCfg *args, unsigned int kind, unsigned int at)
{
    const SkeletonSlot *const slot = args->owns->slot;
    return (kind == REDDO2D_NODE_ATTACHMENT) ? slot->colors[at]
           : (kind == REDDO2D_SKELETON_BONE)
               ? (slot->bone_colors[at] | 0xffu)
               : EMBED_CALL(reddo_skeleton_color.packed, ReddoSkeletonColorCfg, .channels = slot->now[at],
                            .count = REDDO_SKELETON_SLOT_LIGHTS);
}

ReddoSkeletonTintShown skeleton_step_tint_shown(const SkeletonStepCfg *args)
{
    ReddoSkeletonTintShown shown = {.small = args->owns->tint->small, .channel = args->owns->tint->channel};
    if (!args->state->panes->pane[REDDO_SKELETON_PANE_SLOT_COLOR].open)
    {
        return shown;
    }
    skeleton_call_slot_followed(&(SkeletonCallCfg){.state = args->state, .owns = args->owns});
    unsigned long long picks[REDDO2D_ATTACHMENTS / 64u];
    unsigned int kind = REDDO2D_SKELETON_SLOT;
    const unsigned int lead = tint_target(args, &kind, picks);
    if (lead == REDDO2D_NONE)
    {
        return shown;
    }
    shown.offered = 1;
    shown.color = tint_color(args, kind, lead);
    float channels[3];
    for (unsigned int channel = 0u; channel < 3u; channel += 1u)
    {
        // a byte of a color as its share from 0 to 1
        channels[channel] = (float)((shown.color >> (24u - (8u * channel))) & 0xffu) / 255.0f;
    }
    ReddoSkeletonColorPick *const pick = &args->owns->tint->picker.pick;
    *pick = EMBED_CALL(reddo_skeleton_color.picked, ReddoSkeletonColorCfg, .pick = *pick, .color = shown.color >> 8u);
    pick->alpha = shown.color & 0xffu;
    const ReddoSkeletonColorMark mark = EMBED_CALL(reddo_skeleton_color.marked, ReddoSkeletonColorCfg, .pick = *pick,
                                                   .field = args->owns->tint->channel, .channels = channels);
    shown.mark[0] = mark.across;
    shown.mark[1] = mark.down;
    shown.bar = mark.bar;
    for (unsigned int field = 0u; field < REDDO_SKELETON_TINT_FIELDS; field += 1u)
    {
        EMBED_CALL(reddo_skeleton_color.texted, ReddoSkeletonColorCfg, .pick = *pick, .color = shown.color,
                   .field = field, .text_out = args->owns->tint->texts[field]);
        shown.texts[field] = args->owns->tint->texts[field];
    }
    return shown;
}

// The parts `parts` of the color `color` written into the statement of each picked attachment, or of each selected
// bone. An attachment keeps the part that does not change. 1 where the text changed
static int tint_statements_put(const SkeletonStepCfg *args, unsigned int kind, ReddoSkeletonChangeKeys *write)
{
    char digits[REDDO_SKELETON_FIELD_BYTES];
    if (kind == REDDO2D_SKELETON_BONE)
    {
        EMBED_CALL(reddo_skeleton_color.digits, ReddoSkeletonColorCfg, .color = args->color | 0xffu,
                   .count = COLOR_DIGITS_ALPHA, .text_out = digits);
        // the default color has no key
        const unsigned int plain = (unsigned int)skeleton_rules(SKELETON_RULES_BONE)->defaults[REDDO2D_BONE_COLOR];
        return skeleton_step_bone_key_put(
            &(SkeletonStepCfg){.state = args->state,
                               .owns = args->owns,
                               .key_word = skeleton_key_word(SKELETON_RULES_BONE, STATEMENT_NUMBER, REDDO2D_BONE_COLOR),
                               .word = ((args->color | 0xffu) == plain) ? EMBED_NULL : digits,
                               .drag = args->drag});
    }
    write->count = args->owns->slot->attachments;
    for (unsigned int at = 0u; at < write->count; at += 1u)
    {
        if (((write->picks[at / 64u] >> (at % 64u)) & 1ULL) == 0ULL)
        {
            continue;
        }
        const unsigned int own =
            EMBED_CALL(reddo_skeleton_slot_color.mixed, ReddoSkeletonSlotColorCfg, .color = args->color,
                       .other = tint_color(args, kind, at), .parts = args->parts);
        EMBED_CALL(reddo_skeleton_color.digits, ReddoSkeletonColorCfg, .color = own, .count = COLOR_DIGITS_ALPHA,
                   .text_out = args->owns->tint_words[at]);
        const int plain = (own == 0xffffffffu) && (args->owns->slot->whites[at] != 0u);
        write->words[at] = plain ? EMBED_NULL : args->owns->tint_words[at];
    }
    return skeleton_step_run_stayed(&(SkeletonStepCfg){.state = args->state,
                                                       .owns = args->owns,
                                                       .key = args->state->editor->key,
                                                       .run = &write->run,
                                                       .use = reddo_skeleton_change.attached,
                                                       .setup = 1,
                                                       .context = write});
}

int skeleton_step_tint_put(const SkeletonStepCfg *args)
{
    const SkeletonEditor *const editor = args->state->editor;
    const int sets = editor->mode == REDDO_SKELETON_EDITOR_SETUP;
    ReddoSkeletonChangeKeys write = {.run = {.drag = args->drag},
                                     .count = args->owns->slot->count,
                                     .key_word =
                                         skeleton_key_word(SKELETON_RULES_SLOT, STATEMENT_NUMBER, REDDO2D_SLOT_COLOR)};
    unsigned int kind = REDDO2D_SKELETON_SLOT;
    if ((args->parts == 0u) || (!sets && !skeleton_read_inherit_animates(&(SkeletonReadCfg){.state = args->state})) ||
        (tint_target(args, &kind, write.picks) == REDDO2D_NONE))
    {
        return 0;
    }
    if (kind != REDDO2D_SKELETON_SLOT)
    {
        return tint_statements_put(args, kind, &write);
    }
    const int keys = args->state->tools->auto_key != 0;
    for (unsigned int slot = 0u; slot < args->owns->slot->count; slot += 1u)
    {
        if (!skeleton_read_slot_among(&(SkeletonReadCfg){.state = args->state, .picks = write.picks, .slot = slot}))
        {
            continue;
        }
        const unsigned int now =
            EMBED_CALL(reddo_skeleton_color.packed, ReddoSkeletonColorCfg, .channels = args->owns->slot->now[slot],
                       .count = REDDO_SKELETON_SLOT_LIGHTS);
        const unsigned int own = EMBED_CALL(reddo_skeleton_slot_color.mixed, ReddoSkeletonSlotColorCfg,
                                            .color = args->color, .other = now, .parts = args->parts);
        if (!sets)
        {
            skeleton_work_slot_change_put(&(SkeletonWorkCfg){
                .state = args->state,
                .owns = args->owns,
                .slot = slot,
                .parts = args->parts,
                .color = own,
                .dark_u32 = EMBED_CALL(reddo_skeleton_color.packed, ReddoSkeletonColorCfg,
                                       .channels = &args->owns->slot->now[slot][REDDO_SKELETON_SLOT_LIGHTS],
                                       .count = REDDO_SKELETON_SLOT_CHANNELS - REDDO_SKELETON_SLOT_LIGHTS),
                .keys = keys});
            continue;
        }
        EMBED_CALL(reddo_skeleton_color.digits, ReddoSkeletonColorCfg, .color = own, .count = COLOR_DIGITS_ALPHA,
                   .text_out = args->owns->tint_words[slot]);
        // white with a whole alpha is the default, and has no key
        write.words[slot] = (own != 0xffffffffu) ? args->owns->tint_words[slot] : EMBED_NULL;
    }
    return sets ? skeleton_step_run_stayed(&(SkeletonStepCfg){.state = args->state,
                                                              .owns = args->owns,
                                                              .key = editor->key,
                                                              .run = &write.run,
                                                              .use = reddo_skeleton_change.slotted,
                                                              .setup = 1,
                                                              .context = &write})
                : skeleton_step_slot_changes_shown(
                      &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .keys = keys, .drag = args->drag});
}

int skeleton_step_tint_picker_put(const SkeletonStepCfg *args)
{
    const unsigned int color =
        EMBED_CALL(reddo_skeleton_color.rgba, ReddoSkeletonColorCfg, .pick = args->state->tint->picker.pick);
    const unsigned int parts =
        EMBED_CALL(reddo_skeleton_slot_color.parts, ReddoSkeletonSlotColorCfg, .color = color, .other = args->before);
    return skeleton_step_tint_put(&(SkeletonStepCfg){
        .state = args->state, .owns = args->owns, .parts = parts, .color = color, .drag = args->drag});
}

int skeleton_step_tint_dragged_called(const SkeletonStepCfg *args)
{
    BoneColor *const picker = &args->owns->tint->picker;
    if (!skeleton_step_tint_shown(&(SkeletonStepCfg){.state = args->state, .owns = args->owns}).offered ||
        (picker->held == REDDO2D_NONE))
    {
        return 0;
    }
    const unsigned int before = EMBED_CALL(reddo_skeleton_color.rgba, ReddoSkeletonColorCfg, .pick = picker->pick);
    const float across = arith_clamp_f32(args->args->x, 0.0f, 1.0f);
    const float down = arith_clamp_f32(args->args->y, 0.0f, 1.0f);
    const float up = 1.0f - down;
    if (picker->held == REDDO_SKELETON_TINT_HELD_ALPHA)
    {
        args->owns->tint->picker.pick =
            EMBED_CALL(reddo_skeleton_color.numbered, ReddoSkeletonColorCfg, .pick = args->owns->tint->picker.pick,
                       .field = REDDO_SKELETON_TINT_ALPHA, .number = up);
    }
    else if (picker->held == REDDO_SKELETON_TINT_HELD_BAR)
    {
        // the bar of the hue goes down from red, and each other bar goes up from 0
        args->owns->tint->picker.pick =
            EMBED_CALL(reddo_skeleton_color.numbered, ReddoSkeletonColorCfg, .pick = args->owns->tint->picker.pick,
                       .field = args->owns->tint->channel,
                       .number = (args->owns->tint->channel == REDDO_SKELETON_TINT_HUE) ? down : up);
    }
    else
    {
        picker->pick = EMBED_CALL(reddo_skeleton_color.dragged, ReddoSkeletonColorCfg, .pick = picker->pick,
                                  .field = args->owns->tint->channel, .x = across, .y = down);
    }
    const int changed = skeleton_step_tint_picker_put(
        &(SkeletonStepCfg){.state = args->state,
                           .owns = args->owns,
                           .before = before,
                           .drag = picker->written ? REDDO_TEXT_JOINED : REDDO_TEXT_BEGUN});
    picker->written = picker->written || changed;
    return changed;
}

const char *skeleton_step_tint_text(const SkeletonStepCfg *args)
{
    return (skeleton_step_tint_shown(&(SkeletonStepCfg){.state = args->state, .owns = args->owns}).offered &&
            (args->field < REDDO_SKELETON_TINT_FIELDS))
               ? args->owns->tint->texts[args->field]
               : EMBED_NULL;
}

int skeleton_step_tint_typed(const SkeletonStepCfg *args)
{
    if (!skeleton_step_tint_shown(&(SkeletonStepCfg){.state = args->state, .owns = args->owns}).offered ||
        (args->length == 0ULL))
    {
        return 0;
    }
    const unsigned int before =
        EMBED_CALL(reddo_skeleton_color.rgba, ReddoSkeletonColorCfg, .pick = args->owns->tint->picker.pick);
    if (args->field != REDDO_SKELETON_TINT_HEX)
    {
        // a field has a few digits, and its number fits a float
        const float asked = (float)cellul.to_ulong(&(TransfiguroCfg){.src = args->text});
        args->owns->tint->picker.pick = EMBED_CALL(
            reddo_skeleton_color.numbered, ReddoSkeletonColorCfg, .pick = args->owns->tint->picker.pick,
            .field = args->field,
            .number = arith_min_f32(
                asked / EMBED_CALL(reddo_skeleton_color.most, ReddoSkeletonColorCfg, .field = args->field), 1.0f));
        return skeleton_step_tint_picker_put(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .before = before, .drag = REDDO_TEXT_ALONE});
    }
    unsigned int color = 0u;
    if (EMBED_CALL(reddo_skeleton_color.typed, ReddoSkeletonColorCfg, .text = args->text, .length = args->length,
                   .pick = args->owns->tint->picker.pick, .color_out = &color) == 0u)
    {
        return 0;
    }
    args->owns->tint->picker.pick = EMBED_CALL(reddo_skeleton_color.picked, ReddoSkeletonColorCfg,
                                               .pick = args->owns->tint->picker.pick, .color = color >> 8u);
    args->owns->tint->picker.pick.alpha = color & 0xffu;
    return skeleton_step_tint_picker_put(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .before = before, .drag = REDDO_TEXT_ALONE});
}

int skeleton_step_tint_stepped(const SkeletonStepCfg *args)
{
    if (!skeleton_step_tint_shown(&(SkeletonStepCfg){.state = args->state, .owns = args->owns}).offered ||
        (args->field >= REDDO_SKELETON_TINT_HEX))
    {
        return 0;
    }
    const unsigned int before =
        EMBED_CALL(reddo_skeleton_color.rgba, ReddoSkeletonColorCfg, .pick = args->owns->tint->picker.pick);
    // the digits of a field are its number on show
    const float now = (float)cellul.to_ulong(&(TransfiguroCfg){.src = args->owns->tint->texts[args->field]});
    args->owns->tint->picker.pick = EMBED_CALL(
        reddo_skeleton_color.numbered, ReddoSkeletonColorCfg, .pick = args->owns->tint->picker.pick,
        .field = args->field,
        .number = arith_clamp_f32(
            (now + args->steps) / EMBED_CALL(reddo_skeleton_color.most, ReddoSkeletonColorCfg, .field = args->field),
            0.0f, 1.0f));
    return skeleton_step_tint_picker_put(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .before = before, .drag = REDDO_TEXT_ALONE});
}

int skeleton_step_slot_tinted_called(const SkeletonStepCfg *args)
{
    (void)args->args;
    const char *const key = args->state->editor->key;
    ReddoSkeletonSlotShown shown;
    skeleton_act_slot_shown(
        &(SkeletonActCfg){.state = args->state, .owns = args->owns, .shown_out_slot_shown = &shown});
    if (!shown.offered || shown.locked)
    {
        return 0;
    }
    // each selected `slot` takes the state that the `slot` on show goes to, and the change keeps the place of each one
    unsigned long long picks[REDDO_SKELETON_SLOT_WORDS] = {0ULL};
    (void)skeleton_step_tint_picked(&(SkeletonStepCfg){.state = args->state, .owns = args->owns, .picks_out = picks});
    const unsigned int tint = shown.tinted ? 0u : 1u;
    int turned = 0;
    for (unsigned int slot = 0u; slot < args->owns->slot->count; slot += 1u)
    {
        if (!skeleton_read_slot_among(&(SkeletonReadCfg){.state = args->state, .picks = picks, .slot = slot}) ||
            (args->owns->slot->tinted[slot] == tint))
        {
            continue;
        }
        ReddoSkeletonChangeTint turn = {
            .run = {.drag = turned ? REDDO_TEXT_JOINED : REDDO_TEXT_BEGUN}, .slot = slot, .tint = tint};
        turned = skeleton_step_run_stayed(&(SkeletonStepCfg){.state = args->state,
                                                             .owns = args->owns,
                                                             .key = key,
                                                             .run = &turn.run,
                                                             .use = reddo_skeleton_change.tint,
                                                             .setup = 1,
                                                             .context = &turn}) ||
                 turned;
    }
    return turned;
}

int skeleton_step_visible_written(const SkeletonStepCfg *args)
{
    return skeleton_step_run_stayed(&(SkeletonStepCfg){.state = args->state,
                                                       .owns = args->owns,
                                                       .key = args->key,
                                                       .run = &args->read_change_word->run,
                                                       .lined = 1,
                                                       .use = reddo_skeleton_change.word,
                                                       .context = args->read_change_word});
}

int skeleton_step_visible_turned_called(const SkeletonStepCfg *args)
{
    const SkeletonEditor *const editor = args->state->editor;
    if ((args->args->at >= args->state->tree->rows) ||
        (args->state->tree->tree[args->args->at].clip == REDDO_SKELETON_TREE_CLIP_NONE))
    {
        return 0;
    }
    const unsigned int place = args->state->tree->tree_places[args->args->at];
    const unsigned int slot = args->owns->visible->slot_of[place];
    const unsigned int next =
        (skeleton_read_visible_shown(&(SkeletonReadCfg){.state = args->state, .slot = slot}) == place) ? REDDO2D_NONE
                                                                                                       : place;
    if (editor->mode == REDDO_SKELETON_EDITOR_SETUP)
    {
        ReddoSkeletonChangeWord read = {.slot = slot, .attachment = next};
        return skeleton_step_visible_written(&(SkeletonStepCfg){
            .state = args->state, .owns = args->owns, .key = args->args->key, .read_change_word = &read});
    }
    if (args->state->play->span.frames == 0u)
    {
        return 0;
    }
    args->owns->changes->change_at = ((args->owns->changes->change_count != 0u) ||
                                      skeleton_read_visible_held(&(SkeletonReadCfg){.state = args->state}))
                                         ? args->owns->changes->change_at
                                         : skeleton_read_place(&(SkeletonReadCfg){.state = args->state});
    args->owns->visible->change[slot] = next;
    args->owns->visible->changed[slot / 64u] |= 1ULL << (slot % 64u);
    if (args->state->tools->auto_key)
    {
        args->owns->visible->keying[slot / 64u] |= 1ULL << (slot % 64u);
        return skeleton_step_visible_key(
            &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = REDDO_TEXT_ALONE});
    }
    job_ring_run(args->state->jobs->ring, args->state->jobs->frame_read, EMBED_NULL);
    return 0;
}

int skeleton_step_visible_keyed_called(const SkeletonStepCfg *args)
{
    const int slotted = (args->args->at < args->state->tree->rows) &&
                        ((args->state->tree->tree[args->args->at].kind == REDDO2D_TREE_SLOT) ||
                         (args->state->tree->tree[args->args->at].kind == REDDO2D_TREE_DRAWN)) &&
                        (args->state->tree->tree[args->args->at].key_state != REDDO_SKELETON_EDITOR_KEY_OFF);
    const unsigned int slot = slotted ? args->state->tree->tree_places[args->args->at] : REDDO2D_NONE;
    if (slot >= args->owns->visible->slots)
    {
        return 0;
    }
    const unsigned long long bit = 1ULL << (slot % 64u);
    args->owns->visible->change[slot] =
        skeleton_read_visible_shown(&(SkeletonReadCfg){.state = args->state, .slot = slot});
    args->owns->changes->change_at = ((args->owns->changes->change_count != 0u) ||
                                      skeleton_read_visible_held(&(SkeletonReadCfg){.state = args->state}))
                                         ? args->owns->changes->change_at
                                         : skeleton_read_place(&(SkeletonReadCfg){.state = args->state});
    args->owns->visible->changed[slot / 64u] |= bit;
    args->owns->visible->keying[slot / 64u] |= bit;
    return skeleton_step_visible_key(
        &(SkeletonStepCfg){.state = args->state, .owns = args->owns, .drag = REDDO_TEXT_ALONE});
}
