// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// armature_convert_animation.c: the animations of an armature of DragonBones as those of Spine. Each has the timelines
// of its slots, its bones, its IK and its meshes, and then the draw order and the events.
//
// A file of version 5.0 has one list of frames for a bone, and one for a slot. A file of version 5.6 has a list of
// timelines with a type for each. The keys of a bone go through its motion (armature_convert_motion.c)
#include "armature_convert_internal.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// The kinds of a timeline of version 5.6
#define ARMATURE_TYPE_TRANSLATE 11.0
#define ARMATURE_TYPE_ROTATE 12.0
#define ARMATURE_TYPE_SCALE 13.0
#define ARMATURE_TYPE_DISPLAY 20.0
#define ARMATURE_TYPE_COLOR 21.0
#define ARMATURE_TYPE_DEFORM 22.0

// the timeline of the type `type` and of the name `name` in the animation at `animation`, REDDO2D_NONE for none
static unsigned int armature_typed(const JsonTree *tree, unsigned int animation, double type, StatementWord name)
{
    unsigned int end = 0u;
    unsigned int found = REDDO2D_NONE;
    for (unsigned int item = armature_first(tree, animation, "timeline", &end); (found == REDDO2D_NONE) && (item < end);
         item = tree->nodes[item].next)
    {
        const int is = (armature_number(tree, item, "type", 0.0) == type) &&
                       armature_same(armature_text(tree, item, "name"), name);
        found = is ? item : REDDO2D_NONE;
    }
    return found;
}

// The colors of the slot at `slot`: the list `list` of `timeline`, and else the list of `typed`, a timeline of version
// 5.6. A slot with a dark color has two colors in a key
static void armature_colors_put(Armature *armature, unsigned int slot, unsigned int timeline, const char *list,
                                unsigned int typed)
{
    const JsonTree *const tree = armature->tree;
    const int tinted = armature_slot_tinted(armature, slot);
    const int own = (timeline != REDDO2D_NONE) && (json_child(tree, timeline, list) != REDDO2D_NONE);
    double rows[3u * ARMATURE_VALUES];
    ArmatureLane lane = {.kind = tinted ? ARMATURE_TINT : ARMATURE_LIGHT,
                         .values = tinted ? ARMATURE_VALUES : 4u,
                         .alpha = armature_number(tree, slot, "alpha", 1.0)};
    if (own || (typed != REDDO2D_NONE))
    {
        armature_lane_put(armature, tinted ? "rgba2" : "rgba", own ? timeline : typed, own ? list : "frame", &lane,
                          rows);
    }
}

ArmatureSource armature_bone_source(const JsonTree *tree, unsigned int animation, StatementWord name,
                                    unsigned int which)
{
    static const char *const s_lists[] = {"translateFrame", "rotateFrame", "rotateFrame", "scaleFrame"};
    static const double s_types[] = {ARMATURE_TYPE_TRANSLATE, ARMATURE_TYPE_ROTATE, ARMATURE_TYPE_ROTATE,
                                     ARMATURE_TYPE_SCALE};
    static const unsigned int s_typed[] = {ARMATURE_TRANSLATE, ARMATURE_PAIR_ROTATE, ARMATURE_PAIR_SHEAR,
                                           ARMATURE_SCALE};
    const unsigned int timeline = armature_named(tree, animation, "bone", name);
    unsigned int end = 0u;
    // a file of version 5.0 has one list for the whole pose
    if ((timeline != REDDO2D_NONE) && (armature_first(tree, timeline, "frame", &end) < end))
    {
        return (ArmatureSource){timeline, "frame", ARMATURE_POSE_TRANSLATE + which};
    }
    if ((timeline != REDDO2D_NONE) && (armature_first(tree, timeline, s_lists[which], &end) < end))
    {
        return (ArmatureSource){timeline, s_lists[which], ARMATURE_TRANSLATE + which};
    }
    const unsigned int typed = armature_typed(tree, animation, s_types[which], name);
    const int filled = (typed != REDDO2D_NONE) && (armature_first(tree, typed, "frame", &end) < end);
    return (ArmatureSource){filled ? typed : REDDO2D_NONE, "frame", s_typed[which]};
}

// the lane `which` of the bone `name` with its own frames, as its timeline
static void armature_own_put(Armature *armature, unsigned int animation, StatementWord name, unsigned int which)
{
    static const char *const s_names[] = {"translate", "rotate", "shear", "scale"};
    static const unsigned int s_values[] = {2u, 1u, 2u, 2u};
    const ArmatureSource source = armature_bone_source(armature->tree, animation, name, which);
    double rows[3u * ARMATURE_VALUES];
    ArmatureLane lane = {.kind = source.kind, .values = s_values[which]};
    if (source.at != REDDO2D_NONE)
    {
        armature_lane_put(armature, s_names[which], source.at, source.list, &lane, rows);
    }
}

// the timelines of the bone at the place `at` of the file, and those of its helper bone
static void armature_bone_keys_put(Armature *armature, unsigned int animation, unsigned int at)
{
    const StatementWord name = armature_text(armature->tree, armature->bones[at], "name");
    const unsigned int bent = armature->bent[at];
    const int held = bent == ARMATURE_BENT_FIRST;
    if (held)
    {
        // the helper bone has the place of the bone, and the turn that its parent gives
        armature_helper_put(armature, name);
        mmgr_line_ch(armature->out, ':');
        armature->comma = 0u;
        armature_open(armature, EMBED_NULL, '{');
        armature_own_put(armature, animation, name, ARMATURE_TRANSLATE);
        armature_bent_put(armature, at);
        armature_close(armature, '}');
    }
    armature_word_key(armature, name);
    armature_open(armature, EMBED_NULL, '{');
    for (unsigned int which = ARMATURE_TRANSLATE; which <= ARMATURE_SCALE; which += 1u)
    {
        // a bone that leans gets its turn from its motion, and the second bone of an IK its skew and its scale too
        const int moved = (bent == ARMATURE_BENT_WHOLE) || ((bent == ARMATURE_BENT_LEAN) && (which == ARMATURE_ROTATE));
        const int own = (which == ARMATURE_TRANSLATE) ? !held : !moved;
        if (own)
        {
            armature_own_put(armature, animation, name, which);
        }
    }
    if ((bent == ARMATURE_BENT_LEAN) || (bent == ARMATURE_BENT_WHOLE))
    {
        armature_bent_put(armature, at);
    }
    armature_close(armature, '}');
}

// the frames of the list `list` of the object at `at` as the attachments of the slot `slot`
static void armature_displays_put(Armature *armature, unsigned int at, const char *list, StatementWord slot)
{
    const JsonTree *const tree = armature->tree;
    unsigned int end = 0u;
    double start = 0.0;
    armature_open(armature, "attachment", '[');
    for (unsigned int frame = armature_first(tree, at, list, &end); (frame < end) && (start <= armature->length);
         frame = tree->nodes[frame].next)
    {
        const double place = armature_number(tree, frame, "value", armature_number(tree, frame, "displayIndex", 0.0));
        char key[ARMATURE_KEY_BYTES];
        // the comparisons come first, and thus the cast holds the place
        const int shown = (place >= 0.0) && (place < (double)REDDO2D_ATTACHMENTS) &&
                          (armature_display_key(armature, slot, (unsigned int)place, key) != 0u);
        armature_open(armature, EMBED_NULL, '{');
        armature_number_put(armature, "time", start / armature->rate);
        armature_key(armature, "name");
        if (shown)
        {
            armature_word_put(armature, armature_key_word(key));
        }
        else
        {
            mmgr_line_put(armature->out, "null");
            armature->comma = 1u;
        }
        armature_close(armature, '}');
        armature->end = (start > armature->end) ? start : armature->end;
        start = armature_frame_stop(tree, frame, start);
    }
    armature_close(armature, ']');
}

// the timelines of the slot at `slot`
static void armature_slot_keys_put(Armature *armature, unsigned int animation, unsigned int slot)
{
    const JsonTree *const tree = armature->tree;
    const StatementWord name = armature_text(tree, slot, "name");
    const unsigned int timeline = armature_named(tree, animation, "slot", name);
    const unsigned int shows = armature_typed(tree, animation, ARMATURE_TYPE_DISPLAY, name);
    const unsigned int colors = armature_typed(tree, animation, ARMATURE_TYPE_COLOR, name);
    if ((timeline == REDDO2D_NONE) && (shows == REDDO2D_NONE) && (colors == REDDO2D_NONE))
    {
        return;
    }
    const int own = timeline != REDDO2D_NONE;
    // a file of version 5.0 has the displays and the colors in one list
    const int parted = own && (json_child(tree, timeline, "displayFrame") != REDDO2D_NONE);
    const int colored = own && (json_child(tree, timeline, "colorFrame") != REDDO2D_NONE);
    const int whole = own && (json_child(tree, timeline, "frame") != REDDO2D_NONE);
    armature_word_key(armature, name);
    armature_open(armature, EMBED_NULL, '{');
    if (parted || whole)
    {
        armature_displays_put(armature, timeline, parted ? "displayFrame" : "frame", name);
    }
    else if (shows != REDDO2D_NONE)
    {
        armature_displays_put(armature, shows, "frame", name);
    }
    armature_colors_put(armature, slot, timeline, colored ? "colorFrame" : "frame", colors);
    armature_close(armature, '}');
}

// The display of the name `name` in the slot `slot` of the skin `skin`, or in any slot for an empty name of it. The
// place of the display goes into `place` and its slot into `holder`. REDDO2D_NONE is none
static unsigned int armature_display_found(const Armature *armature, unsigned int skin, StatementWord slot,
                                           StatementWord name, unsigned int *place, StatementWord *holder)
{
    const JsonTree *const tree = armature->tree;
    unsigned int end = 0u;
    for (unsigned int each = armature_first(tree, skin, "slot", &end); each < end; each = tree->nodes[each].next)
    {
        const StatementWord own = armature_text(tree, each, "name");
        unsigned int displays = 0u;
        *place = 0u;
        *holder = own;
        for (unsigned int display = armature_first(tree, each, "display", &displays);
             ((slot.length == 0u) || armature_same(own, slot)) && (display < displays);
             display = tree->nodes[display].next)
        {
            if ((tree->nodes[display].kind == JSON_OBJECT) && armature_same(armature_text(tree, display, "name"), name))
            {
                return display;
            }
            *place += 1u;
        }
    }
    return REDDO2D_NONE;
}

// The deform timeline at `timeline` of the slot `slot`, empty for one that names none. The answer is REDDO2D_READ, or a
// refusal of the read of its mesh
static unsigned int armature_deform_keys_put(Armature *armature, unsigned int timeline, StatementWord slot)
{
    const JsonTree *const tree = armature->tree;
    const StatementWord name = armature_text(tree, timeline, "name");
    const StatementWord from = armature_text(tree, timeline, "skin");
    const unsigned int named =
        (from.length != 0u) ? armature_named(tree, armature->armature, "skin", from) : REDDO2D_NONE;
    const unsigned int skin = (named != REDDO2D_NONE) ? named : armature->skin;
    unsigned int place = 0u;
    StatementWord holder = {"", 0u};
    char key[ARMATURE_KEY_BYTES];
    const unsigned int display =
        (skin != REDDO2D_NONE) ? armature_display_found(armature, skin, slot, name, &place, &holder) : REDDO2D_NONE;
    if ((display == REDDO2D_NONE) || (armature_display_type(armature, display) != ARMATURE_MESH) ||
        (json_child(tree, display, "vertices") == REDDO2D_NONE) ||
        (armature_display_key(armature, holder, place, key) == 0u))
    {
        armature_noted(armature, name, "a deform with no mesh of its own stays out");
        return REDDO2D_READ;
    }
    ArmatureMesh mesh;
    const unsigned int answer = armature_mesh_read(armature, display, &mesh);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const embed_word numbers = ((embed_word)mesh.moved * 6u) + mesh.points_count;
    double *const cell =
        (double *)g_platform_guard->temporary_buf_alloc(numbers * EMBED_SIZEOF(double), armature->args->owner);
    if (cell != EMBED_NULL)
    {
        ArmatureLane lane = {.kind = ARMATURE_DEFORM, .mesh = &mesh, .points = cell + ((embed_word)mesh.moved * 6u)};
        // the key of a skin, of a slot and of an attachment can be there more than one time
        armature_word_key(armature, (skin == armature->skin) ? armature_key_word("default") : from);
        armature_open(armature, EMBED_NULL, '{');
        armature_word_key(armature, holder);
        armature_open(armature, EMBED_NULL, '{');
        armature_word_key(armature, armature_key_word(key));
        armature_open(armature, EMBED_NULL, '{');
        armature_lane_put(armature, "deform", timeline, "frame", &lane, cell);
        armature_close(armature, '}');
        armature_close(armature, '}');
        armature_close(armature, '}');
        g_platform_guard->buf_release(cell, armature->args->owner);
    }
    armature_mesh_ended(armature, &mesh);
    return (cell != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
}

// the deform timelines of the animation at `animation`: the answer of the first refusal
static unsigned int armature_deforms_put(Armature *armature, unsigned int animation)
{
    const JsonTree *const tree = armature->tree;
    const StatementWord none = {"", 0u};
    unsigned int answer = REDDO2D_READ;
    unsigned int end = 0u;
    armature_open(armature, "attachments", '{');
    for (unsigned int timeline = armature_first(tree, animation, "ffd", &end);
         (answer == REDDO2D_READ) && (timeline < end); timeline = tree->nodes[timeline].next)
    {
        answer = armature_deform_keys_put(armature, timeline, armature_text(tree, timeline, "slot"));
    }
    for (unsigned int timeline = armature_first(tree, animation, "timeline", &end);
         (answer == REDDO2D_READ) && (timeline < end); timeline = tree->nodes[timeline].next)
    {
        const int deforms = armature_number(tree, timeline, "type", 0.0) == ARMATURE_TYPE_DEFORM;
        answer = deforms ? armature_deform_keys_put(armature, timeline, none) : answer;
    }
    armature_close(armature, '}');
    return answer;
}

// the timelines of the IK of the animation at `animation`
static void armature_mixes_put(Armature *armature, unsigned int animation)
{
    const JsonTree *const tree = armature->tree;
    double rows[3u * ARMATURE_VALUES];
    unsigned int end = 0u;
    armature_open(armature, "ik", '{');
    for (unsigned int ik = armature_first(tree, armature->armature, "ik", &end); ik < end; ik = tree->nodes[ik].next)
    {
        const StatementWord name = armature_text(tree, ik, "name");
        const unsigned int timeline = armature_named(tree, animation, "ik", name);
        ArmatureLane lane = {.kind = ARMATURE_MIX, .values = 3u};
        unsigned int last = 0u;
        if ((timeline != REDDO2D_NONE) && (armature_first(tree, timeline, "frame", &last) < last))
        {
            armature_word_key(armature, name);
            armature_lane_put(armature, EMBED_NULL, timeline, "frame", &lane, rows);
        }
    }
    armature_close(armature, '}');
}

// the draw order of the frame at `frame` at the time of the frame `place`
static void armature_order_put(Armature *armature, unsigned int frame, double place)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int list = (frame != REDDO2D_NONE) ? json_child(tree, frame, "zOrder") : REDDO2D_NONE;
    const int numbers = (list != REDDO2D_NONE) && (tree->nodes[list].kind == JSON_NUMBERS);
    armature_open(armature, EMBED_NULL, '{');
    armature_number_put(armature, "time", place / armature->rate);
    if (numbers)
    {
        const unsigned int count = json_numbers_counted(tree->nodes[list].text) / 2u;
        unsigned int at = 0u;
        armature_open(armature, "offsets", '[');
        for (unsigned int each = 0u; each < count; each += 1u)
        {
            double pair[2];
            armature_point_next(tree->nodes[list].text, &at, pair);
            const int held = (pair[0] >= 0.0) && (pair[0] < (double)armature->slots_count);
            if (held)
            {
                // the comparisons come first, and thus the cast holds the place
                const unsigned int slot = armature->slots[(unsigned int)pair[0]].node;
                armature_open(armature, EMBED_NULL, '{');
                armature_key(armature, "slot");
                armature_word_put(armature, armature_text(tree, slot, "name"));
                armature_number_put(armature, "offset", pair[1]);
                armature_close(armature, '}');
            }
        }
        armature_close(armature, ']');
    }
    armature_close(armature, '}');
    armature->end = (place > armature->end) ? place : armature->end;
}

// The draw order of the animation at `animation`. Spine takes the length of an animation from its last key. Thus the
// draw order gets a key at the end of an animation that has none there
static void armature_orders_put(Armature *armature, unsigned int animation)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int order = json_child(tree, animation, "zOrder");
    unsigned int end = 0u;
    unsigned int last = REDDO2D_NONE;
    double start = 0.0;
    armature_open(armature, "drawOrder", '[');
    for (unsigned int frame = (order != REDDO2D_NONE) ? armature_first(tree, order, "frame", &end) : 0u;
         (frame < end) && (start <= armature->length); frame = tree->nodes[frame].next)
    {
        armature_order_put(armature, frame, start);
        start = armature_frame_stop(tree, frame, start);
        last = frame;
    }
    if (armature->end < armature->length)
    {
        armature_order_put(armature, last, armature->length);
    }
    armature_close(armature, ']');
}

// a note for each thing of the animation at `animation` that has no match
static void armature_animation_noted(const Armature *armature, unsigned int animation)
{
    static const double s_known[] = {ARMATURE_TYPE_TRANSLATE, ARMATURE_TYPE_ROTATE, ARMATURE_TYPE_SCALE,
                                     ARMATURE_TYPE_DISPLAY,   ARMATURE_TYPE_COLOR,  ARMATURE_TYPE_DEFORM};
    const JsonTree *const tree = armature->tree;
    unsigned int end = 0u;
    unsigned int left = 0u;
    for (unsigned int timeline = armature_first(tree, animation, "timeline", &end); timeline < end;
         timeline = tree->nodes[timeline].next)
    {
        const double type = armature_number(tree, timeline, "type", 0.0);
        int known = 0;
        for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_known) / EMBED_SIZEOF(s_known[0])); at += 1u)
        {
            known = known || (type == s_known[at]);
        }
        left += known ? 0u : 1u;
    }
    if (left != 0u)
    {
        armature_noted(
            armature, armature_text(tree, animation, "name"),
            "the timelines of a surface, an alpha, a depth and another animation have no match, and stay out");
    }
}

unsigned int armature_animations_put(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    unsigned int answer = REDDO2D_READ;
    unsigned int end = 0u;
    unsigned int place = 0u;
    armature_open(armature, "animations", '{');
    for (unsigned int animation = armature_first(tree, armature->armature, "animation", &end);
         (answer == REDDO2D_READ) && (animation < end); animation = tree->nodes[animation].next)
    {
        const StatementWord name = armature_text(tree, animation, "name");
        armature->length = armature_number(tree, animation, "duration", 0.0);
        armature->end = 0.0;
        armature->loops = (armature_number(tree, animation, "playTimes", 1.0) == 0.0) ? 1u : 0u;
        armature_word_key(armature, (name.length != 0u) ? name : armature_key_word("default"));
        armature_open(armature, EMBED_NULL, '{');
        armature_open(armature, "slots", '{');
        for (unsigned int at = 0u; at < armature->slots_count; at += 1u)
        {
            armature_slot_keys_put(armature, animation, armature->slots[at].node);
        }
        armature_close(armature, '}');
        armature_open(armature, "bones", '{');
        answer = armature_motion_begun(armature, animation);
        for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < armature->bones_count); at += 1u)
        {
            armature_bone_keys_put(armature, animation, armature->placed[at]);
        }
        armature_motion_ended(armature);
        armature_close(armature, '}');
        armature_mixes_put(armature, animation);
        answer = (answer == REDDO2D_READ) ? armature_deforms_put(armature, animation) : answer;
        armature_orders_put(armature, animation);
        armature_animation_events_put(armature, place);
        armature_close(armature, '}');
        armature_animation_noted(armature, animation);
        place += 1u;
    }
    armature_close(armature, '}');
    return answer;
}
