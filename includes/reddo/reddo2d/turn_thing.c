// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// turn_thing.c: a thing with one bone from another side, as a sword (turn.h). The thing has three turns. Its bone turns
// on the page. A bar on that bone turns it out of the page, and over 0 its point comes to the viewer. A bar on that bar
// rolls it round its own long line.
//
// The three turns give three ways in the room: along the thing, across its wide side, and through it. The view shows
// each of them, and the thing gets as short as its long way does. Its drawing has the side that faces the viewer most
#include "turn_internal.h"

#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "dopesheet_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "merge_internal.h"
#include "pose.h"
#include "skeleton_word.h"

// two values of a key that are nearer than this are the same
#define THING_NEAR 0.00001
// the poses of a second, as a cut is fast
#define THING_RATE 60.0
// the part of its length under which a thing shows its end, and the parts of its width for its face and for an angle
#define THING_END 0.26f
#define THING_FACE 0.85f
#define THING_ANGLE 0.35f
// the drawings of a thing, by the ends of their names
#define THING_FACES 0u
#define THING_ANGLES 1u
#define THING_EDGES 2u
#define THING_TOP 3u
#define THING_BOTTOM 4u
#define THING_DRAWINGS 5u
static const char *const s_thing_drawing[THING_DRAWINGS] = {"face", "angle", "edge", "top", "bottom"};

// The bones of a thing: its own, the one that turns it out of the page, and the one that rolls it. REDDO2D_NONE is for
// none
typedef struct
{
    unsigned int own;
    unsigned int out;
    unsigned int roll;
} ThingBones;

// what a view shows of a thing: its turn on the page in degrees, its length, the side of its width, and its drawing
typedef struct
{
    float turn;
    float length;
    float side;
    unsigned int drawing;
} ThingShown;

// the bones of the thing of `skeleton` into `bones`. 1, or 0 for a skeleton that is no thing
static int thing_bones_found(const Reddo2dSkeleton *skeleton, ThingBones *bones)
{
    *bones = (ThingBones){0u, REDDO2D_NONE, REDDO2D_NONE};
    int thing = skeleton->count.bones != 0u;
    for (unsigned int bone = 1u; thing && (bone < skeleton->count.bones); bone += 1u)
    {
        const unsigned int parent = skeleton->bones[bone].parent;
        thing = skeleton->bones[bone].value[REDDO2D_BONE_BAR] != 0.0;
        bones->out = (thing && (parent == 0u)) ? bone : bones->out;
        bones->roll = (thing && (parent == bones->out)) ? bone : bones->roll;
    }
    return thing && (bones->out != REDDO2D_NONE);
}

int turn_thing_is(const Reddo2dSkeleton *skeleton)
{
    ThingBones bones;
    return thing_bones_found(skeleton, &bones);
}

// the turn of the bone `bone` of `pose` against the setup pose, in radians, 0 for no bone
static float thing_turn(const Reddo2dPose *pose, const Reddo2dPose *setup, unsigned int bone)
{
    const float degrees =
        (bone != REDDO2D_NONE) ? (pose->bones[bone].local.rotation - setup->bones[bone].local.rotation) : 0.0f;
    return degrees * (float)(ARITH_PI / 180.0);
}

// The way `way` of the room in the view: across, down and near to the viewer. The way has its part to the side, to the
// front, and down. `parts` has the cosine and the sine of the yaw and then of the pitch
static void thing_seen(const float *way, const float *parts, float *seen)
{
    const float near = (way[1] * parts[0]) - (way[0] * parts[1]);
    seen[0] = (way[0] * parts[0]) + (way[1] * parts[1]);
    seen[1] = (way[2] * parts[2]) + (near * parts[3]);
    seen[2] = (near * parts[2]) - (way[2] * parts[3]);
}

// what the view `parts` shows of the thing with the turns `turns`: on the page, out of it, and its roll, in radians
static ThingShown thing_shown(const float *turns, const float *parts)
{
    const float page[2] = {arith_cos_f32(turns[0]), arith_sin_f32(turns[0])};
    const float out[2] = {arith_cos_f32(turns[1]), arith_sin_f32(turns[1])};
    const float roll[2] = {arith_cos_f32(turns[2]), arith_sin_f32(turns[2])};
    // a thing with no turn points up, and its wide side is to the viewer
    const float along[3] = {page[1] * out[0], out[1], -page[0] * out[0]};
    const float through[3] = {-page[1] * out[1], out[0], page[0] * out[1]};
    const float across[3] = {(page[0] * roll[0]) + (through[0] * roll[1]), through[1] * roll[1],
                             (page[1] * roll[0]) + (through[2] * roll[1])};
    float shown[2][3];
    thing_seen(along, parts, shown[0]);
    thing_seen(across, parts, shown[1]);
    const float degrees = (float)(180.0 / ARITH_PI);
    const float length = arith_hypot_f32(shown[0][0], shown[0][1]);
    if (length < THING_END)
    {
        // the wide side of the end lies as the width of the thing does
        return (ThingShown){arith_atan2_f32(shown[1][1], shown[1][0]) * degrees, 1.0f, 1.0f,
                            (shown[0][2] > 0.0f) ? THING_TOP : THING_BOTTOM};
    }
    const float wide = ((shown[1][1] * shown[0][0]) - (shown[1][0] * shown[0][1])) / length;
    const float size = arith_abs_f32(wide);
    return (ThingShown){arith_atan2_f32(shown[0][0], -shown[0][1]) * degrees, length, (wide < 0.0f) ? -1.0f : 1.0f,
                        (size >= THING_FACE) ? THING_FACES : ((size >= THING_ANGLE) ? THING_ANGLES : THING_EDGES)};
}

// a key of the bone `name` with the number `value`, which stays to the next one
static void thing_key_put(VerbaLinea *out, const char *name, unsigned int timeline, double value)
{
    statement_name_put(out, name);
    mmgr_line_ch(out, '.');
    skeleton_timeline_put(out, timeline);
    dopesheet_number_put(out, value);
    mmgr_line_ch(out, ')');
    skeleton_curve_put(out, REDDO2D_CURVE_STEPPED);
    mmgr_line_ch(out, '\n');
}

// The drawing `drawing` of each `slot` of the thing that has it
static void thing_drawing_put(const Reddo2dTurnCfg *args, unsigned int drawing)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    VerbaLinea *const out = &args->text_out->line;
    for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
    {
        if (turn_ends(skeleton->attachments[at].name, s_thing_drawing[drawing]))
        {
            statement_name_put(out, skeleton->slots[skeleton->attachments[at].slot].name);
            mmgr_line_ch(out, '.');
            skeleton_timeline_put(out, REDDO2D_TIMELINE_ATTACHMENT);
            statement_name_put(out, skeleton->attachments[at].name);
            mmgr_line_put(out, ")\n");
        }
    }
}

// The animation `place` at the yaw `yaw` onto the new text. `setup` and `pose` are poses of the call
static void thing_animation_put(const Reddo2dTurnCfg *args, const ThingBones *bones, unsigned int place, double yaw,
                                const Reddo2dPose *setup, Reddo2dPose *pose)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    const Reddo2dAnimation *const animation = &skeleton->animations[place];
    VerbaLinea *const out = &args->text_out->line;
    const char *const name = skeleton->bones[bones->own].name;
    // a cosine and a sine are far inside a float
    const double against = (yaw - animation->yaw) * (ARITH_PI / 180.0);
    const double down = args->pitch * (ARITH_PI / 180.0);
    const float parts[4] = {(float)arith_cos(against), (float)arith_sin(against), (float)arith_cos(down),
                            (float)arith_sin(down)};
    // an animation of a minute has a few thousand poses, which an unsigned int holds
    const unsigned int poses = (unsigned int)arith_ceil(animation->duration * THING_RATE) + 1u;
    static const unsigned int s_timelines[3] = {REDDO2D_TIMELINE_ROTATE, REDDO2D_TIMELINE_SCALE_X,
                                                REDDO2D_TIMELINE_SCALE_Y};
    unsigned int drawing = THING_DRAWINGS;
    float last = 0.0f;
    double kept[3] = {0.0, 0.0, 0.0};
    turn_name_put(out, animation, yaw);
    for (unsigned int at = 0u; at < poses; at += 1u)
    {
        const double time = arith_min((double)at / THING_RATE, animation->duration);
        *pose = *setup;
        EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = pose, .animation = place,
                   .time = time);
        const float turns[3] = {thing_turn(pose, setup, bones->own), thing_turn(pose, setup, bones->out),
                                thing_turn(pose, setup, bones->roll)};
        const ThingShown shown = thing_shown(turns, parts);
        last = shown.turn - (360.0f * arith_round_f32((shown.turn - last) / 360.0f));
        // a tenth of a degree and a thousandth of a length are less than one pixel
        const double value[3] = {arith_round((double)last * 10.0) / 10.0,
                                 arith_round((double)shown.length * 1000.0) / 1000.0, (double)shown.side};
        // the first pose and the last one have each key, and the animation keeps its length
        const int whole = (at == 0u) || ((at + 1u) == poses);
        const int draws = shown.drawing != drawing;
        int goes[3];
        int keyed = whole || draws;
        for (unsigned int line = 0u; line < 3u; line += 1u)
        {
            goes[line] = whole || (arith_abs(value[line] - kept[line]) > THING_NEAR);
            keyed = keyed || goes[line];
        }
        if (keyed)
        {
            skeleton_statement_put(out, SKELETON_RULES_TIME);
            dopesheet_number_put(out, time);
            mmgr_line_ch(out, '\n');
        }
        if (draws)
        {
            thing_drawing_put(args, shown.drawing);
            drawing = shown.drawing;
        }
        for (unsigned int line = 0u; line < 3u; line += 1u)
        {
            if (goes[line])
            {
                thing_key_put(out, name, s_timelines[line], value[line]);
                kept[line] = value[line];
            }
        }
    }
    skeleton_end_put(out);
}

unsigned int turn_thing_turned(const Reddo2dTurnCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    ThingBones bones;
    if (!thing_bones_found(skeleton, &bones))
    {
        return REDDO2D_RANGE;
    }
    Reddo2dPose *const poses = g_platform_guard->temporary_buf_alloc(2u * EMBED_SIZEOF(Reddo2dPose), args->owner);
    if (poses == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &poses[0], .skin = REDDO2D_NONE);
    merge_head_put(skeleton, args->text, args->length, &args->text_out->line);
    for (unsigned int place = 0u; place < skeleton->count.animations; place += 1u)
    {
        for (unsigned int yaw = 0u; turn_picks(args, place) && (yaw < args->yaws); yaw += 1u)
        {
            thing_animation_put(args, &bones, place, args->yaws_read[yaw], &poses[0], &poses[1]);
        }
    }
    g_platform_guard->buf_release(poses, args->owner);
    return mmgr_line_ok(&args->text_out->line) ? REDDO2D_READ : REDDO2D_NO_CELL;
}
