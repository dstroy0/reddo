// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// armature_convert_lane.c: a list of frames of DragonBones as a timeline of Spine.
//
// A frame of DragonBones has a duration, and a key of Spine has a time. The curve of a frame goes from 0 to 1 for each
// of its values. The handles of Spine have a time and a value, and thus each value gets handles of its own. A curve of
// more than one bezier, and an ease in and out, get keys between their frames.
//
// The last frame of an animation that loops goes on to the first one where it has a tween. Spine holds its last key,
// and thus such a list gets a key at the end of the animation. A turn takes the short way, or the way and the count of
// turns that the frame gives
#include "armature_convert_internal.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// The turn `raw` of a frame in degrees, whose count of rounds is `rounds`, after the turn of the frame before it. A
// turn takes the short way with no rounds, as the runtime of DragonBones has it
static double armature_lane_turned(ArmatureLane *lane, double raw, double rounds)
{
    double turn = raw;
    if (lane->begun != 0u)
    {
        double left = lane->rounds;
        const int done = (left > 0.0) ? (raw >= lane->turn) : (raw <= lane->turn);
        left += (left == 0.0) ? 0.0 : (done ? ((left > 0.0) ? -1.0 : 1.0) : 0.0);
        turn = (lane->rounds == 0.0) ? (lane->turn + armature_turn(raw - lane->turn)) : (raw + (360.0 * left));
    }
    lane->begun = 1u;
    lane->rounds = rounds;
    lane->turn = turn;
    return turn;
}

// The changes of the vertices of the frame at `frame` into `out`, x and y of each weight. The frame has them from its
// `offset` on, and each other one is 0
static void armature_deform_read(const Armature *armature, const ArmatureLane *lane, unsigned int frame, double *out)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int given = json_child(tree, frame, "vertices");
    const unsigned int list = (given != REDDO2D_NONE) ? given : json_child(tree, frame, "value");
    const int numbers = (list != REDDO2D_NONE) && (tree->nodes[list].kind == JSON_NUMBERS);
    const double offset = armature_number(tree, frame, "offset", 0.0);
    unsigned int place = 0u;
    for (unsigned int at = 0u; at < lane->mesh->points_count; at += 1u)
    {
        const int own = numbers && ((double)at >= offset);
        const StatementWord none = {"", 0u};
        const StatementWord word = own ? json_number_next(tree->nodes[list].text, &place) : none;
        double value = 0.0;
        const int read = (word.length != 0u) && (statement_number(word, &value) == REDDO2D_READ);
        lane->points[at] = read ? value : 0.0;
    }
    armature_mesh_moved(lane->mesh, lane->points, 1, out);
}

// the values of the frame at `frame` in the axes of Spine into `out`
void armature_values_read(const Armature *armature, ArmatureLane *lane, unsigned int frame, double *out)
{
    const JsonTree *const tree = armature->tree;
    const int posed = (lane->kind >= ARMATURE_POSE_TRANSLATE) && (lane->kind <= ARMATURE_POSE_SCALE);
    const ArmatureTransform pose = posed ? armature_transform(tree, frame, "transform") : (ArmatureTransform){0};
    const unsigned int value = json_child(tree, frame, "value");
    switch (lane->kind)
    {
    case ARMATURE_TRANSLATE:
        out[0] = armature_number(tree, frame, "x", 0.0);
        out[1] = -armature_number(tree, frame, "y", 0.0);
        break;
    case ARMATURE_ROTATE:
        out[0] = -armature_lane_turned(lane, armature_number(tree, frame, "rotate", 0.0),
                                       armature_number(tree, frame, "clockwise", 0.0));
        break;
    case ARMATURE_SHEAR:
        out[0] = 0.0;
        out[1] = -armature_number(tree, frame, "skew", 0.0);
        break;
    case ARMATURE_SCALE:
        out[0] = armature_number(tree, frame, "x", 1.0);
        out[1] = armature_number(tree, frame, "y", 1.0);
        break;
    case ARMATURE_POSE_TRANSLATE:
        out[0] = pose.x;
        out[1] = -pose.y;
        break;
    case ARMATURE_POSE_ROTATE:
        out[0] = -armature_lane_turned(lane, pose.turn, armature_number(tree, frame, "tweenRotate", 0.0));
        break;
    case ARMATURE_POSE_SHEAR:
        out[0] = 0.0;
        out[1] = -pose.skew;
        break;
    case ARMATURE_POSE_SCALE:
        out[0] = pose.scale_x;
        out[1] = pose.scale_y;
        break;
    case ARMATURE_PAIR_ROTATE:
        out[0] = -armature_number(tree, frame, "x", 0.0);
        break;
    case ARMATURE_PAIR_SHEAR:
        out[0] = 0.0;
        out[1] = -armature_number(tree, frame, "y", 0.0);
        break;
    case ARMATURE_MIX:
        out[0] = armature_number(tree, frame, "weight", 1.0);
        out[1] = 0.0;
        // a bend turns the other way where y goes the other way
        out[2] = armature_truth(tree, frame, "bendPositive", 1) ? 0.0 : 1.0;
        break;
    case ARMATURE_DEFORM:
        armature_deform_read(armature, lane, frame, out);
        break;
    default:
        (void)armature_color(tree, (value != REDDO2D_NONE) ? value : json_child(tree, frame, "color"), out, out + 4u);
        out[3] *= lane->alpha;
        break;
    }
}

// the vertices of a deform `share` of the way from `from` to `to`, with no zeros before them and after them
static void armature_deform_put(Armature *armature, const ArmatureLane *lane, const ArmatureStep *step, double share)
{
    const unsigned int count = 2u * lane->mesh->moved;
    unsigned int first = count;
    unsigned int last = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const double value = step->from[at] + ((step->to[at] - step->from[at]) * share);
        first = ((value != 0.0) && (first == count)) ? at : first;
        last = (value != 0.0) ? (at + 1u) : last;
    }
    if (first == count)
    {
        // a key with no vertices is the mesh with no change
        return;
    }
    armature_number_put(armature, "offset", (double)first);
    armature_open(armature, "vertices", '[');
    for (unsigned int at = first; at < last; at += 1u)
    {
        armature_value_put(armature, step->from[at] + ((step->to[at] - step->from[at]) * share));
    }
    armature_close(armature, ']');
}

// The members of a key of the lane with the values at `share` of the way of the step
static void armature_members_put(Armature *armature, const ArmatureLane *lane, const ArmatureStep *step, double share)
{
    double value[ARMATURE_VALUES] = {0.0};
    if (lane->kind == ARMATURE_DEFORM)
    {
        armature_deform_put(armature, lane, step, share);
        return;
    }
    for (unsigned int at = 0u; at < ARMATURE_VALUES; at += 1u)
    {
        const int own = at < lane->values;
        value[at] = own ? (step->from[at] + ((step->to[at] - step->from[at]) * share)) : 0.0;
    }
    switch (lane->kind)
    {
    case ARMATURE_ROTATE:
    case ARMATURE_POSE_ROTATE:
    case ARMATURE_PAIR_ROTATE:
        armature_number_put(armature, "value", value[0]);
        break;
    case ARMATURE_LIGHT:
        armature_color_put(armature, "color", value, 4u);
        break;
    case ARMATURE_TINT:
        armature_color_put(armature, "light", value, 4u);
        armature_color_put(armature, "dark", value + 4u, 3u);
        break;
    case ARMATURE_MIX:
        armature_number_put(armature, "mix", value[0]);
        armature_key(armature, "bendPositive");
        // the bend is that of the frame, up to the next one
        mmgr_line_put(armature->out, (step->from[2] != 0.0) ? "true" : "false");
        armature->comma = 1u;
        break;
    default:
        armature_number_put(armature, "x", value[0]);
        armature_number_put(armature, "y", value[1]);
        break;
    }
}

void armature_key_put(Armature *armature, const ArmatureLane *lane, const ArmatureStep *step,
                      const ArmatureBezier *part, int holds)
{
    const double frames = step->stop - step->start;
    const double frame = step->start + ((part != EMBED_NULL) ? (part->x0 * frames) : 0.0);
    armature->end = (frame > armature->end) ? frame : armature->end;
    armature_open(armature, EMBED_NULL, '{');
    armature_number_put(armature, "time", frame / armature->rate);
    armature_members_put(armature, lane, step, (part != EMBED_NULL) ? part->y0 : 0.0);
    if (part != EMBED_NULL)
    {
        const int deform = lane->kind == ARMATURE_DEFORM;
        const double times[2] = {(step->start + (part->x1 * frames)) / armature->rate,
                                 (step->start + (part->x2 * frames)) / armature->rate};
        // a mesh goes from 0 to 1 between two keys, and the bend of an IK has no curve
        const unsigned int curves = deform ? 1u : ((lane->kind == ARMATURE_MIX) ? 2u : lane->values);
        const double way = part->y3 - part->y0;
        armature_open(armature, "curve", '[');
        for (unsigned int at = 0u; at < curves; at += 1u)
        {
            const double from = deform ? ((way != 0.0) ? (-part->y0 / way) : 0.0) : step->from[at];
            const double rise = deform ? ((way != 0.0) ? (1.0 / way) : 0.0) : (step->to[at] - step->from[at]);
            armature_value_put(armature, times[0]);
            armature_value_put(armature, from + (rise * part->y1));
            armature_value_put(armature, times[1]);
            armature_value_put(armature, from + (rise * part->y2));
        }
        armature_close(armature, ']');
    }
    else if (holds)
    {
        armature_text_put(armature, "curve", "stepped");
    }
    armature_close(armature, '}');
}

// The tween of the frame at `frame`, one of ARMATURE_TWEEN_*, with the strength of an ease into `ease`
unsigned int armature_tween(const JsonTree *tree, unsigned int frame, double *ease)
{
    const unsigned int curve = json_child(tree, frame, "curve");
    const double none = -2.0;
    const double easing = armature_number(tree, frame, "tweenEasing", none);
    *ease = 0.0;
    if ((curve != REDDO2D_NONE) && (tree->nodes[curve].kind == JSON_NUMBERS) &&
        (json_numbers_counted(tree->nodes[curve].text) >= 4u))
    {
        return ARMATURE_TWEEN_CURVE;
    }
    if ((easing == none) || (easing == 0.0))
    {
        return (easing == none) ? ARMATURE_TWEEN_NONE : ARMATURE_TWEEN_LINE;
    }
    *ease = (easing < 0.0) ? -easing : ((easing <= 1.0) ? easing : (easing - 1.0));
    return (easing < 0.0) ? ARMATURE_TWEEN_IN : ((easing <= 1.0) ? ARMATURE_TWEEN_OUT : ARMATURE_TWEEN_IN_OUT);
}

// The next point of the curve `text` from the place `at` on into the two numbers at `out`
void armature_point_next(StatementWord text, unsigned int *at, double *out)
{
    for (unsigned int each = 0u; each < 2u; each += 1u)
    {
        out[each] = 0.0;
        (void)statement_number(json_number_next(text, at), &out[each]);
    }
}

// The keys of the step from the frame at `frame`, one for each bezier of its curve
void armature_step_put(Armature *armature, const ArmatureLane *lane, const ArmatureStep *step, unsigned int frame)
{
    const JsonTree *const tree = armature->tree;
    double ease = 0.0;
    const unsigned int tween = armature_tween(tree, frame, &ease);
    if (tween <= ARMATURE_TWEEN_LINE)
    {
        armature_key_put(armature, lane, step, EMBED_NULL, tween == ARMATURE_TWEEN_NONE);
        return;
    }
    if (tween != ARMATURE_TWEEN_CURVE)
    {
        // The time of an ease is a line, and thus its handles are at the thirds of its part. An ease in or out is a
        // square, which one bezier holds. An ease in and out is a cosine, and each half of it gets a bezier
        const int both = tween == ARMATURE_TWEEN_IN_OUT;
        const double begins = (tween == ARMATURE_TWEEN_OUT) ? (1.0 + ease) : (1.0 - ease);
        const double ends = (tween == ARMATURE_TWEEN_IN) ? (1.0 + ease) : (1.0 - ease);
        const double middle = 1.0 + (((ARITH_PI / 2.0) - 1.0) * ease);
        const double third = both ? (1.0 / 6.0) : (1.0 / 3.0);
        const double half = both ? 0.5 : 1.0;
        const ArmatureBezier first = {
            0.0, 0.0, third, begins * third, half - third, half - ((both ? middle : ends) * third), half, half};
        armature_key_put(armature, lane, step, &first, 0);
        if (both)
        {
            const ArmatureBezier second = {
                0.5, 0.5, 0.5 + third, 0.5 + (middle * third), 1.0 - third, 1.0 - (ends * third), 1.0, 1.0};
            armature_key_put(armature, lane, step, &second, 0);
        }
        return;
    }
    const StatementWord text = tree->nodes[json_child(tree, frame, "curve")].text;
    unsigned int left = json_numbers_counted(text);
    unsigned int at = 0u;
    double from[2] = {0.0, 0.0};
    if ((left % 3u) != 1u)
    {
        // a curve of the other form has its first point and its last one too
        armature_point_next(text, &at, from);
        left -= 2u;
    }
    while (left >= 4u)
    {
        double one[2];
        double other[2];
        double to[2] = {1.0, 1.0};
        armature_point_next(text, &at, one);
        armature_point_next(text, &at, other);
        left -= 4u;
        if (left >= 2u)
        {
            armature_point_next(text, &at, to);
            left -= 2u;
        }
        const ArmatureBezier part = {from[0], from[1], one[0], one[1], other[0], other[1], to[0], to[1]};
        armature_key_put(armature, lane, step, &part, 0);
        from[0] = to[0];
        from[1] = to[1];
    }
}

// the frame after the one at `frame` that begins at `start`, as the runtime of DragonBones takes one frame at least
double armature_frame_stop(const JsonTree *tree, unsigned int frame, double start)
{
    const double duration = armature_number(tree, frame, "duration", 1.0);
    return start + ((duration > 1.0) ? duration : 1.0);
}

// The frames of the list `list` of the object at `at` as the timeline `name`. The caller put the key where that is
// EMBED_NULL. `rows` has room for the values of three frames. A list with no frame gives nothing
void armature_lane_put(Armature *armature, const char *name, unsigned int at, const char *list, ArmatureLane *lane,
                       double *rows)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int width = (lane->kind == ARMATURE_DEFORM) ? (2u * lane->mesh->moved) : ARMATURE_VALUES;
    unsigned int end = 0u;
    unsigned int frame = armature_first(tree, at, list, &end);
    if (frame >= end)
    {
        return;
    }
    double *now = rows;
    double *next = rows + width;
    double *const first = rows + (2u * width);
    double start = 0.0;
    lane->begun = 0u;
    armature_values_read(armature, lane, frame, now);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = first, .src = now, .bytes = width * EMBED_SIZEOF(double));
    armature_open(armature, name, '[');
    const unsigned int alone = tree->nodes[frame].next == end;
    double stop = armature_frame_stop(tree, frame, start);
    while ((tree->nodes[frame].next < end) && (stop <= armature->length))
    {
        const unsigned int after = tree->nodes[frame].next;
        armature_values_read(armature, lane, after, next);
        const ArmatureStep step = {start, stop, now, next};
        armature_step_put(armature, lane, &step, frame);
        double *const held = now;
        now = next;
        next = held;
        frame = after;
        start = stop;
        stop = armature_frame_stop(tree, frame, start);
    }
    double ease = 0.0;
    const int wraps = (armature->loops != 0u) && !alone && (start < armature->length) &&
                      (armature_tween(tree, frame, &ease) != ARMATURE_TWEEN_NONE);
    if (wraps)
    {
        const int turns = (lane->kind == ARMATURE_ROTATE) || (lane->kind == ARMATURE_POSE_ROTATE) ||
                          (lane->kind == ARMATURE_PAIR_ROTATE);
        // the way back to the first frame is the short one
        first[0] = turns ? (now[0] + armature_turn(first[0] - now[0])) : first[0];
        const ArmatureStep step = {start, armature->length, now, first};
        armature_step_put(armature, lane, &step, frame);
    }
    const double *const last = wraps ? first : now;
    const double place = wraps ? armature->length : start;
    const ArmatureStep final = {place, place, last, last};
    armature_key_put(armature, lane, &final, EMBED_NULL, 0);
    armature_close(armature, ']');
}
