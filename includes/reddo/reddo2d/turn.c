// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// turn.c: an animation from another side (turn.h). The body of the room has three axes: to the side of the character,
// to its front, and down. A place that an animation drew at its yaw m has the side x cos m and the front x sin m. The
// bones over it add their `side` and their `front`.
//
// At the yaw p of the view, its place across is side cos p + front
// sin p. Its place toward the viewer is front cos p - side sin p. A view from above by the pitch t shows the place down
// cos t + near sin t.
//
// Each bone then gets the matrix of its place, its way and its length in the view. Its keys are that matrix against its
// parent. The bones over the body move all of it, and the view changes their turn A to Q A Q^-1. Q is the matrix of the
// view on the plane of the animation
#include "turn_internal.h"

#include "base/arith/arith.h"
#include "bone_id.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "dopesheet_internal.h"
#include "draw_order.h"
#include "memoria_operor/memoria_operor.h"
#include "merge_internal.h"
#include "pose.h"
#include "skeleton_word.h"

// the poses of a second
#define TURN_RATE 30.0
// The part of the front or of the back that a view shows, from which the chest hides what is on its other side. Then
// comes how far before the chest a bone is beside it
#define TURN_LEVEL 0.35f
#define TURN_BESIDE 3.0f
// the steps between two parts of the draw order, as a thing in a hand goes a step under the hand
#define TURN_PARTS 10
// the bone gets keys for its place alone
#define TURN_PLACE 2u
// the values of a bone in a pose: the turn, the place across and down, the two scales and the shear
#define TURN_ROTATE 0u
#define TURN_ACROSS 1u
#define TURN_DOWN 2u
#define TURN_LONG 3u
#define TURN_WIDE 4u
#define TURN_SHEAR 5u
#define TURN_VALUES 6u
// the least part of its length that a bone shows, as a way of no length has no direction
#define TURN_LEAST 0.05f
// The steps of a half round in the search for the way of a bone in the room. Then comes the part of its length under
// which a way shows short. Such a way counts as this far from the one that a view draws, in degrees
#define TURN_STEPS 90u
#define TURN_SHORT 0.3f
#define TURN_FAR 60.0f
// how far a way is that the view which shows it the shortest does not show at all, in degrees. A sheet draws each limb
// long, and the one pose of its views is thus between them
#define TURN_LONGER 20.0f
// the part of its length under which a hand keeps its side
#define TURN_KEEP 0.6f
// the least width of a face from the side, as a part of its width from the front
#define TURN_FACE 0.4f
// the part toward the viewer under which a drawing of the side shows
#define TURN_ASIDE 0.5f
// the least part of its sway that a limb shows, as a limb that swings to the viewer moves a little to the side too
#define TURN_SWAY 0.35f
// the least part of the plane of an animation that the turn of the whole body takes, as its inverse needs one
#define TURN_PLANE 0.2f
// the drawings of a `slot`, and the ends of the names of those after the first
#define TURN_FRONT 0u
#define TURN_SIDE 1u
#define TURN_BACK 2u
#define TURN_DRAWINGS 3u
// two places toward the viewer nearer than this have no order of their own
#define TURN_DEPTH 0.5f

// The timeline of each value, how far a straight line can be from it, and the rounds of its key
static const unsigned int s_turn_timeline[TURN_VALUES] = {REDDO2D_TIMELINE_ROTATE,      REDDO2D_TIMELINE_TRANSLATE_X,
                                                          REDDO2D_TIMELINE_TRANSLATE_Y, REDDO2D_TIMELINE_SCALE_X,
                                                          REDDO2D_TIMELINE_SCALE_Y,     REDDO2D_TIMELINE_SHEAR_Y};
static const float s_turn_near[TURN_VALUES] = {0.3f, 0.06f, 0.06f, 0.006f, 0.006f, 0.3f};
static const double s_turn_round[TURN_VALUES] = {100.0, 100.0, 100.0, 1000.0, 1000.0, 100.0};
static const char *const s_turn_drawing[TURN_DRAWINGS] = {"_front", "_side", "_back"};
// the ends of the names of the drawings between them: to the right and to the left, beside the front and then the back
static const char *const s_turn_between[2][2] = {{"_45", "_315"}, {"_135", "_225"}};
// the ends of the names of the poses of a sheet in those views
static const char *const s_turn_posed[2][2] = {{"_front_right", "_front_left"}, {"_back_right", "_back_left"}};
// the sine of 22.5 degrees. A view with both of its parts over it is nearest to a drawing between two others
#define TURN_BETWEEN 0.3827f

// The view of an animation: the parts of the turn of the character, those of the plane of the animation, and those of
// the pitch. `plane` has the matrix of the view on that plane: across to across, across to down, and down to down
typedef struct
{
    float yaw[2];
    float drawn[2];
    float pitch[2];
    float plane[3];
} TurnView;

// a matrix of a bone: a, b, c and d as in a pose, then its place
typedef struct
{
    float a;
    float b;
    float c;
    float d;
    float x;
    float y;
} TurnMatrix;

// The room of a turn: the identities, the setup pose before the world and in the world, and the pose at work. Then come
// the sum of `side` and of `front` over each bone. `over` is 1 for a bone over the body, `body` for the body and the
// bones under it, and `goes` for a bone that gets keys. `limb` is 1 for a bone that gets short in the view. `low`
// is 1 for a bone of the lowest chains, and for those under it.
//
// `held` has the first bone of a limb that holds its
// place, and one more, for each bone of that limb. `hold` is the pose of those limbs. `shown` has
// the attachment of each `slot` for the view, EMBED_NULL for none, and `between` is 1 for a skeleton with drawings
// between the sides. `alone` is 1 for
// a `slot` whose drawings are all between the sides. Last are the matrix of each bone
// and its last way
typedef struct
{
    Reddo2dBoneIds ids;
    Reddo2dPose setup;
    Reddo2dPose rest;
    Reddo2dPose pose;
    Reddo2dPose hold;
    float side[REDDO2D_BONES];
    float front[REDDO2D_BONES];
    unsigned char over[REDDO2D_BONES];
    unsigned char body[REDDO2D_BONES];
    unsigned char goes[REDDO2D_BONES];
    unsigned char limb[REDDO2D_BONES];
    unsigned char low[REDDO2D_BONES];
    // 1 for a bone on a bar, and 1 for a bar with such a bone
    unsigned char hung[REDDO2D_BONES];
    // the bar that takes each bone along, and one more, with the place of that bone on it. Then comes the place of each
    // bone at the pose at work. It is to the side, to the front, and down by the tilt of the bar
    unsigned int bar[REDDO2D_BONES];
    float along[REDDO2D_BONES];
    float now[REDDO2D_BONES][3];
    unsigned char holds[REDDO2D_BONES];
    unsigned int held[REDDO2D_BONES];
    const char *shown[REDDO2D_SLOTS];
    unsigned int between;
    // the turn of each first bone of a limb that holds its place: the least and the most of it in the animation. Then
    // come its sway as a cosine and a sine in the view, and how far across the limb goes there
    float least[REDDO2D_BONES];
    float most[REDDO2D_BONES];
    float across[REDDO2D_BONES];
    float sway[REDDO2D_BONES][2];
    unsigned char alone[REDDO2D_SLOTS];
    TurnMatrix matrix[REDDO2D_BONES];
    float way[REDDO2D_BONES][2];
    float still[REDDO2D_BONES][TURN_VALUES];
    // the turn of each bone out of the plane of the animation, in radians, and how far before that plane the bone is
    float out[REDDO2D_BONES];
    float deep[REDDO2D_BONES];
    // 1 for a hand and for a foot, and for the bones on them
    unsigned char ends[REDDO2D_BONES];
    // 1 for the head and for the bones on it
    unsigned char head[REDDO2D_BONES];
    // the sum of the ways of each bone in the view, over the poses
    float sum[REDDO2D_BONES][2];
    // The way in the room of each bone of a chain that holds its pose: to the side, down and to the front. Then comes 1
    // for such a chain, and the turns of its bones out of the plane at the pose at work, in radians
    float firm[REDDO2D_CONSTRAINTS][2][3];
    unsigned char firms[REDDO2D_CONSTRAINTS];
    float lift[REDDO2D_CONSTRAINTS][2];
} TurnRoom;

// The turn: its values, its room, the view and the line of the new text. `value` has the values of each bone at each
// pose, and `kept` is 1 for one that gets a key. `poses` is the count of the poses of the animation. `holds` is 1 where
// the limbs that hold their place do so, and `hold` is the view of their pose
typedef struct
{
    const Reddo2dTurnCfg *args;
    TurnRoom *room;
    TurnView view;
    TurnView hold;
    // the view of the head, which turns on its neck, then the yaw of the view and that of the animation
    TurnView face;
    double yaw;
    double drawn;
    int holds;
    VerbaLinea *out;
    float *value;
    unsigned char *kept;
    unsigned int poses;
    // the slots of each pose from the farthest to the nearest, and 1 where the animation turns a limb out of its plane.
    // Last is 1 where it gives the draw order
    unsigned char *order;
    int outs;
    int orders;
    // the turn of the neck at each pose, in degrees, and 1 where the animation turns it. Last is the drawing of the
    // head that the text has
    float *neck;
    int necks;
    unsigned int looked;
} Turn;

// the cosine and the sine of `turn` degrees into `parts`
static void turn_parts(double turn, float *parts)
{
    // a cosine and a sine are far inside a float
    parts[0] = (float)arith_cos(turn * (ARITH_PI / 180.0));
    parts[1] = (float)arith_sin(turn * (ARITH_PI / 180.0));
}

// the view at the yaw `yaw` of an animation that shows the yaw `drawn`, down by `pitch`
static TurnView turn_view(double yaw, double drawn, double pitch)
{
    TurnView view;
    turn_parts(yaw, view.yaw);
    turn_parts(drawn, view.drawn);
    turn_parts(pitch, view.pitch);
    view.plane[0] = (view.drawn[0] * view.yaw[0]) + (view.drawn[1] * view.yaw[1]);
    view.plane[1] = ((view.drawn[1] * view.yaw[0]) - (view.drawn[0] * view.yaw[1])) * view.pitch[1];
    view.plane[2] = view.pitch[0];
    return view;
}

// The turn of the bar `bar` of `pose` round the body, and its tilt, into `parts`, in radians
static void turn_bar_read(const TurnRoom *room, const Reddo2dPose *pose, unsigned int bar, float *parts)
{
    const unsigned int level = (bar == room->ids.bar[0]) ? 0u : 1u;
    const unsigned int twist = (bar == room->ids.bar[level]) ? room->ids.twist[level] : REDDO2D_NONE;
    const float radians = (float)(ARITH_PI / 180.0);
    parts[0] = (twist != REDDO2D_NONE)
                   ? ((pose->bones[twist].local.rotation - room->setup.bones[twist].local.rotation) * radians)
                   : 0.0f;
    parts[1] = (pose->bones[bar].local.rotation - room->setup.bones[bar].local.rotation) * radians;
}

// the place of each bone at the pose `pose`, as the bars that take them along turn and tilt
static void turn_now_read(TurnRoom *room, const Reddo2dPose *pose, unsigned int bones)
{
    for (unsigned int bone = 0u; bone < bones; bone += 1u)
    {
        float parts[2] = {0.0f, 0.0f};
        if (room->bar[bone] != 0u)
        {
            turn_bar_read(room, pose, room->bar[bone] - 1u, parts);
        }
        const float along = room->along[bone];
        room->now[bone][0] = room->side[bone] + (along * ((arith_cos_f32(parts[0]) * arith_cos_f32(parts[1])) - 1.0f));
        room->now[bone][1] = room->front[bone] + (along * arith_sin_f32(parts[0]));
        room->now[bone][2] = along * arith_sin_f32(parts[1]);
    }
}

// the bones on a bar of `pose` at the middle of the bar, as the view gives them their place along it
static void turn_hung_moved(const TurnRoom *room, Reddo2dPose *pose, unsigned int bones)
{
    for (unsigned int bone = 0u; bone < bones; bone += 1u)
    {
        if (room->hung[bone] != 0u)
        {
            pose->bones[bone].local.x -= room->setup.bones[bone].local.x;
            pose->bones[bone].local.y -= room->setup.bones[bone].local.y;
        }
    }
}

// how near to the viewer a place is that is `side` and `front` from the middle of the body
static float turn_near(const TurnView *view, float side, float front)
{
    return (front * view->yaw[0]) - (side * view->yaw[1]);
}

// 1 for a bone that takes the place of its parent alone, as the one in a hand that a thing is on. An animation that
// moves the arm by itself then leaves the thing its own turn
static int turn_free(const Reddo2dSkeleton *skeleton, unsigned int bone)
{
    return skeleton->bones[bone].value[REDDO2D_BONE_INHERIT] == (double)REDDO2D_INHERIT_ONLY_TRANSLATION;
}

// The view of the head with the neck turned by `degrees`. Over 0, the left side of the face goes to the front
static void turn_face_viewed(Turn *turn, double degrees)
{
    turn->face = turn_view(turn->yaw - degrees, turn->drawn, turn->args->pitch);
}

// The turn of the neck at the pose of the room, in degrees. What is on the head goes round it
static float turn_neck_read(Turn *turn)
{
    TurnRoom *const room = turn->room;
    const unsigned int neck = room->ids.neck;
    const unsigned int head = room->ids.turn[REDDO2D_TURN_HEAD];
    if (!turn->necks || (neck == REDDO2D_NONE))
    {
        turn->face = turn->view;
        return 0.0f;
    }
    const float degrees = room->pose.bones[neck].local.rotation - room->setup.bones[neck].local.rotation;
    const float radians = degrees * (float)(ARITH_PI / 180.0);
    const float cosine = arith_cos_f32(radians);
    const float sine = arith_sin_f32(radians);
    turn_face_viewed(turn, (double)degrees);
    for (unsigned int bone = head + 1u; bone < turn->args->skeleton_read->count.bones; bone += 1u)
    {
        if (room->head[bone] != 0u)
        {
            const float side = room->now[bone][0] - room->now[head][0];
            const float front = room->now[bone][1] - room->now[head][1];
            room->now[bone][0] = room->now[head][0] + (side * cosine) - (front * sine);
            room->now[bone][1] = room->now[head][1] + (side * sine) + (front * cosine);
        }
    }
    return degrees;
}

// 1 where the bone `over` is above the bone `bone`
static int turn_under(const Reddo2dSkeleton *skeleton, unsigned int bone, unsigned int over)
{
    unsigned int at = skeleton->bones[bone].parent;
    while ((at != REDDO2D_NONE) && (at > over))
    {
        at = skeleton->bones[at].parent;
    }
    return at == over;
}

// The limb `place` out of the plane of the animation, by the bars on its two bones, or by the pose that it holds. What
// a bone loses of its length in the plane, it goes out of it
static void turn_chain_out(Turn *turn, unsigned int place)
{
    const Reddo2dReachChain *const chain = &turn->room->ids.reach[place];
    const int firm = turn->holds && (turn->room->firms[place] != 0u);
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    TurnRoom *const room = turn->room;
    const Reddo2dPoseBone *const bones = room->pose.bones;
    // how far the end of each bone goes across, down and out
    float gone[2][3];
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        const unsigned int bone = chain->bone[at];
        const unsigned int bar = chain->out[at];
        const float turned =
            (bar != REDDO2D_NONE)
                ? ((bones[bar].local.rotation - room->setup.bones[bar].local.rotation) * (float)(ARITH_PI / 180.0))
                : 0.0f;
        const float angle = firm ? room->lift[place][at] : turned;
        const float size = arith_hypot_f32(bones[bone].a, bones[bone].c);
        const float way[2] = {(size > 0.0f) ? (bones[bone].a / size) : 1.0f,
                              (size > 0.0f) ? (bones[bone].c / size) : 0.0f};
        // the length of a bone is far inside a float
        const float own = (float)skeleton->bones[bone].value[REDDO2D_BONE_LENGTH] * size;
        const float length = (at == 0u) ? (((bones[chain->bone[1]].world_x - bones[bone].world_x) * way[0]) +
                                           ((bones[chain->bone[1]].world_y - bones[bone].world_y) * way[1]))
                                        : own;
        room->out[bone] = angle;
        gone[at][0] = way[0] * length * (arith_cos_f32(angle) - 1.0f);
        gone[at][1] = way[1] * length * (arith_cos_f32(angle) - 1.0f);
        gone[at][2] = length * arith_sin_f32(angle);
    }
    for (unsigned int bone = chain->bone[0] + 1u; bone < skeleton->count.bones; bone += 1u)
    {
        const int ends = turn_under(skeleton, bone, chain->bone[1]);
        for (unsigned int at = 0u; (ends || (bone == chain->bone[1])) && (at < (ends ? 2u : 1u)); at += 1u)
        {
            room->pose.bones[bone].world_x += gone[at][0];
            room->pose.bones[bone].world_y += gone[at][1];
            room->deep[bone] += gone[at][2];
        }
        // the hand goes the way of the bone that it is on
        room->out[bone] = ends ? room->out[chain->bone[1]] : room->out[bone];
    }
}

// each limb of the pose of the room out of the plane of the animation, and the place of its bones in the room
static void turn_out_read(Turn *turn)
{
    TurnRoom *const room = turn->room;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = room->out, .val = 0u, .bytes = EMBED_SIZEOF(room->out));
    EMBED_CALL(memor.set, MemoriaCfg, .dst = room->deep, .val = 0u, .bytes = EMBED_SIZEOF(room->deep));
    for (unsigned int at = 0u; turn->outs && (at < room->ids.reaches); at += 1u)
    {
        turn_chain_out(turn, at);
    }
    for (unsigned int bone = 0u; turn->outs && (bone < turn->args->skeleton_read->count.bones); bone += 1u)
    {
        room->now[bone][0] -= room->deep[bone] * turn->view.drawn[1];
        room->now[bone][1] += room->deep[bone] * turn->view.drawn[0];
    }
}

// the place of the bone `bone` at `x`, `y` of the plane of the animation, in the view, into `place`
static void turn_placed(const Turn *turn, unsigned int bone, float x, float y, float *place)
{
    const TurnView *const view = &turn->view;
    const float side = turn->room->now[bone][0];
    const float front = turn->room->now[bone][1];
    const float tilt = turn->room->now[bone][2];
    place[0] = (x * view->plane[0]) + (side * view->yaw[0]) + (front * view->yaw[1]);
    place[1] = (x * view->plane[1]) + ((y + tilt) * view->plane[2]) + (turn_near(view, side, front) * view->pitch[1]);
}

// the drawing that the view shows: that of the front, of the side or of the back
static unsigned int turn_drawing(const TurnView *view)
{
    const int aside = arith_abs_f32(view->yaw[0]) < TURN_ASIDE;
    return aside ? TURN_SIDE : ((view->yaw[0] < 0.0f) ? TURN_BACK : TURN_FRONT);
}

// The matrix of the bone `bone` of the pose of the room in the view. A bone over the body keeps that of its setup pose
static TurnMatrix turn_matrix(Turn *turn, unsigned int bone)
{
    TurnRoom *const room = turn->room;
    const int thing = turn->holds && turn_free(turn->args->skeleton_read, bone);
    const unsigned int held = thing ? room->held[bone] : 0u;
    const TurnView *const view = (held != 0u) ? &turn->hold : &turn->view;
    const Reddo2dPose *const moved = (held != 0u) ? &room->hold : &room->pose;
    const Reddo2dPoseBone *const own = &(room->over[bone] ? &room->rest : moved)->bones[bone];
    TurnMatrix made = {own->a, own->b, own->c, own->d, own->world_x, own->world_y};
    if (room->body[bone] == 0u)
    {
        return made;
    }
    float place[2];
    const Reddo2dPoseBone *const stands = &(room->over[bone] ? &room->rest : &room->pose)->bones[bone];
    turn_placed(turn, bone, stands->world_x, stands->world_y, place);
    const float whole = arith_hypot_f32(own->a, own->c);
    // the part of the bone in the plane of the animation, and the part out of it to the viewer of that plane
    const float out = (held != 0u) ? 0.0f : room->out[bone];
    const float flatly = arith_cos_f32(out);
    const float outward = whole * arith_sin_f32(out);
    const float aside = (view->yaw[1] * view->drawn[0]) - (view->yaw[0] * view->drawn[1]);
    const float flat[2] = {(own->a * view->plane[0] * flatly) + (outward * aside),
                           (((own->a * view->plane[1]) + (own->c * view->plane[2])) * flatly) +
                               (outward * view->plane[0] * view->pitch[1])};
    static const float s_none[2] = {1.0f, 0.0f};
    const float *const sway = (held != 0u) ? room->sway[held - 1u] : s_none;
    float across = (flat[0] * sway[0]) - (flat[1] * sway[1]);
    float down = (flat[0] * sway[1]) + (flat[1] * sway[0]);
    const float shown = arith_hypot_f32(across, down);
    room->sum[bone][0] += across;
    room->sum[bone][1] += down;
    // A hand that points at the viewer keeps its size, and a small turn of it would take it from down to up. Thus it
    // keeps the side of the pose before, until it is far enough on the other one
    const int turns = ((across * room->way[bone][0]) + (down * room->way[bone][1])) < 0.0f;
    if ((room->ends[bone] != 0u) && turns && (shown < (whole * TURN_KEEP)))
    {
        across = -across;
        down = -down;
    }
    const int shows = shown > (whole * TURN_LEAST);
    room->way[bone][0] = shows ? (across / shown) : room->way[bone][0];
    room->way[bone][1] = shows ? (down / shown) : room->way[bone][1];
    const float length = (room->limb[bone] == 0u) ? whole : (shows ? shown : (whole * TURN_LEAST));
    // the width of a bone stays, as a limb is as wide from each side. A face gets narrow as it turns
    const TurnView *const looks = (room->head[bone] != 0u) ? &turn->face : view;
    const float sides = (turn_drawing(looks) == TURN_SIDE) && (looks->yaw[1] < 0.0f) ? -1.0f : 1.0f;
    const float mirror = (((own->a * own->d) - (own->b * own->c)) < 0.0f) ? -sides : sides;
    const int face = turn->args->skeleton_read->bones[bone].value[REDDO2D_BONE_FRONT] != 0.0;
    const float narrow = face ? arith_max_f32(arith_abs_f32(looks->yaw[0]), TURN_FACE) : 1.0f;
    const float wide = arith_hypot_f32(own->b, own->d) * mirror * narrow;
    if (bone == room->ids.move[REDDO2D_MOVE_BODY])
    {
        // The hips go by their way down, which each view shows. Thus they are the same from each side, and an
        // animation of one plane goes over one of another plane
        const float low[2] = {own->b * view->plane[0], (own->b * view->plane[1]) + (own->d * view->plane[2])};
        const float size = arith_hypot_f32(low[0], low[1]);
        const int stands = size > TURN_LEAST;
        made.a = stands ? (low[1] / size) : 1.0f;
        made.c = stands ? (-low[0] / size) : 0.0f;
        made.b = -made.c;
        made.d = made.a;
        made.x = place[0];
        made.y = place[1];
        return made;
    }
    made.a = room->way[bone][0] * length;
    made.c = room->way[bone][1] * length;
    made.b = -room->way[bone][1] * wide;
    made.d = room->way[bone][0] * wide;
    made.x = place[0];
    made.y = place[1];
    if (turn->args->skeleton_read->bones[bone].value[REDDO2D_BONE_BAR] != 0.0)
    {
        // the side of the body in the view, whatever the animation does in its plane. A bar with bones on it keeps its
        // length, as a bone on a bar of no length has no place
        const int holds = room->holds[bone] != 0u;
        float parts[2] = {0.0f, 0.0f};
        turn_bar_read(room, &room->pose, bone, parts);
        // the side of the body, and its front as far as the bar turns to it
        const float side = arith_cos_f32(parts[0]);
        const float front = arith_sin_f32(parts[0]);
        made.a = holds ? 1.0f : ((side * view->yaw[0]) + (front * view->yaw[1]));
        made.c = holds ? 0.0f
                       : ((turn_near(view, side, front) * view->pitch[1]) + (arith_sin_f32(parts[1]) * view->pitch[0]));
        made.b = 0.0f;
        made.d = 1.0f;
    }
    return made;
}

// The values of the matrix `own` of the bone `bone` against its parent `over`, as keys have them, into `value`
static void turn_values(const Turn *turn, unsigned int bone, const TurnMatrix *own, const TurnMatrix *over,
                        float *value)
{
    const Reddo2dPoseValues *const setup = &turn->room->setup.bones[bone].local;
    const float size = (over->a * over->d) - (over->b * over->c);
    // a parent of no size has no child that shows
    const float share = (arith_abs_f32(size) > 0.0f) ? (1.0f / size) : 0.0f;
    const float x = own->x - over->x;
    const float y = own->y - over->y;
    const float a = ((own->a * over->d) - (own->c * over->b)) * share;
    const float c = ((own->c * over->a) - (own->a * over->c)) * share;
    const float b = ((own->b * over->d) - (own->d * over->b)) * share;
    const float d = ((own->d * over->a) - (own->b * over->c)) * share;
    const float degrees = (float)(180.0 / ARITH_PI);
    const float long_way = arith_atan2_f32(c, a) * degrees;
    const float wide_way = arith_atan2_f32(d, b) * degrees;
    const float shear = wide_way - long_way - 90.0f;
    value[TURN_ROTATE] = long_way - setup->rotation;
    value[TURN_ACROSS] = (((x * over->d) - (y * over->b)) * share) - setup->x;
    value[TURN_DOWN] = (((y * over->a) - (x * over->c)) * share) - setup->y;
    value[TURN_LONG] = arith_hypot_f32(a, c) / ((setup->scale_x != 0.0f) ? setup->scale_x : 1.0f);
    value[TURN_WIDE] = arith_hypot_f32(b, d) / ((setup->scale_y != 0.0f) ? setup->scale_y : 1.0f);
    value[TURN_SHEAR] = shear - (360.0f * arith_round_f32(shear / 360.0f));
}

// The values of the bone `bone` over the body at the pose of the room, in the view, into `value`. Its turn goes round
// its own place in the view
static void turn_over_values(const Turn *turn, unsigned int bone, float *value)
{
    const TurnRoom *const room = turn->room;
    const TurnView *const view = &turn->view;
    const Reddo2dPoseValues *const now = &room->pose.bones[bone].local;
    const Reddo2dPoseValues *const setup = &room->setup.bones[bone].local;
    const float across = now->x - setup->x;
    const float down = now->y - setup->y;
    const float angle = (now->rotation - setup->rotation) * (float)(ARITH_PI / 180.0);
    const float cosine = arith_cos_f32(angle);
    const float sine = arith_sin_f32(angle);
    // the plane with a width at least, and its side
    const float flat = arith_max_f32(arith_abs_f32(view->plane[0]), TURN_PLANE);
    const float one = (view->plane[0] < 0.0f) ? -flat : flat;
    const float two = view->plane[1];
    const float three = arith_max_f32(view->plane[2], TURN_PLANE);
    // Q A, and then that by the inverse of Q
    const float turned[4] = {one * cosine, -one * sine, (two * cosine) + (three * sine),
                             (three * cosine) - (two * sine)};
    const float size = one * three;
    TurnMatrix own = {((turned[0] * three) - (turned[1] * two)) / size,
                      (turned[1] * one) / size,
                      ((turned[2] * three) - (turned[3] * two)) / size,
                      (turned[3] * one) / size,
                      0.0f,
                      0.0f};
    const Reddo2dPoseBone *const rest = &room->rest.bones[bone];
    const float gone[2] = {(rest->world_x * view->plane[0]) - rest->world_x,
                           (rest->world_x * two) + (rest->world_y * view->plane[2]) - rest->world_y};
    own.x = setup->x + (across * view->plane[0]) + gone[0] - ((own.a * gone[0]) + (own.b * gone[1]));
    own.y = setup->y + (across * two) + (down * view->plane[2]) + gone[1] - ((own.c * gone[0]) + (own.d * gone[1]));
    const TurnMatrix none = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    const float whole = now->rotation - setup->rotation;
    turn_values(turn, bone, &own, &none, value);
    // the turn goes on past a half round, where the matrix starts again
    value[TURN_ROTATE] += setup->rotation;
    value[TURN_ROTATE] += 360.0f * arith_round_f32((whole - value[TURN_ROTATE]) / 360.0f);
    value[TURN_ROTATE] -= setup->rotation;
}

// the values of each bone that gets keys at the pose of the room into `value`, TURN_VALUES of each bone
static void turn_pose_read(Turn *turn, float *value)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    TurnRoom *const room = turn->room;
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        if ((room->goes[bone] != 0u) && (room->over[bone] != 0u))
        {
            turn_over_values(turn, bone, &value[bone * TURN_VALUES]);
            // the body below has its place against the setup pose of the bones over it
            room->pose.bones[bone].local = room->setup.bones[bone].local;
        }
    }
    turn_now_read(room, &room->pose, skeleton->count.bones);
    (void)turn_neck_read(turn);
    turn_hung_moved(room, &room->pose, skeleton->count.bones);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &room->pose);
    turn_out_read(turn);
    // a parent stands before its child bones in the table
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        room->matrix[bone] = turn_matrix(turn, bone);
        const unsigned int parent = skeleton->bones[bone].parent;
        if ((room->goes[bone] != 0u) && (room->body[bone] != 0u) && (parent != REDDO2D_NONE))
        {
            turn_values(turn, bone, &room->matrix[bone], &room->matrix[parent], &value[bone * TURN_VALUES]);
            if (turn_free(skeleton, bone))
            {
                // its turn and its size are those of the world, and its place alone is in the parent
                static const TurnMatrix s_world = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
                const float place[2] = {value[(bone * TURN_VALUES) + TURN_ACROSS],
                                        value[(bone * TURN_VALUES) + TURN_DOWN]};
                turn_values(turn, bone, &room->matrix[bone], &s_world, &value[bone * TURN_VALUES]);
                value[(bone * TURN_VALUES) + TURN_ACROSS] = place[0];
                value[(bone * TURN_VALUES) + TURN_DOWN] = place[1];
            }
        }
    }
}

// The bones that the animation `animation` gives keys: those that it moves, and each one of the body where it does not
// have `layered`. The answer is REDDO2D_READ, REDDO2D_RANGE for one that moves a slider, or REDDO2D_NONE for one of no
// bone
static unsigned int turn_bones_marked(Turn *turn, const Reddo2dAnimation *animation)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    TurnRoom *const room = turn->room;
    unsigned int moved = 0u;
    turn->outs = 0;
    turn->orders = 0;
    turn->necks = 0;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = room->goes, .val = 0u, .bytes = EMBED_SIZEOF(room->goes));
    for (unsigned int at = animation->first_key; at < (animation->first_key + animation->keys); at += 1u)
    {
        const unsigned int target = skeleton->keys[at].target;
        const unsigned int place = REDDO2D_SKELETON_INDEX(target);
        if (REDDO2D_SKELETON_KIND(target) == REDDO2D_SKELETON_CONSTRAINT)
        {
            return REDDO2D_RANGE;
        }
        if ((REDDO2D_SKELETON_KIND(target) == REDDO2D_SKELETON_BONE) &&
            ((room->over[place] != 0u) || (room->body[place] != 0u)))
        {
            room->goes[place] = 1u;
            moved += 1u;
        }
    }
    const unsigned int neck = room->ids.neck;
    turn->necks = (neck != REDDO2D_NONE) && (room->goes[neck] != 0u) && (animation->additive == 0u);
    for (unsigned int bone = 0u; turn->necks && (bone < skeleton->count.bones); bone += 1u)
    {
        // the head has another drawing for each side, and it can be a mirror of the one that it has
        const int own = (room->head[bone] != 0u) && (skeleton->bones[bone].value[REDDO2D_BONE_BAR] == 0.0);
        room->goes[bone] = own ? 1u : room->goes[bone];
    }
    for (unsigned int bone = 0u; (animation->layered == 0u) && (bone < skeleton->count.bones); bone += 1u)
    {
        room->goes[bone] |= room->body[bone];
    }
    for (unsigned int bone = 0u; (animation->additive == 0u) && (bone < skeleton->count.bones); bone += 1u)
    {
        // a bar with bones on it stays level where the body under it moves
        const unsigned int parent = skeleton->bones[bone].parent;
        const int goes = (room->holds[bone] != 0u) && (parent != REDDO2D_NONE) && (room->goes[parent] != 0u);
        room->goes[bone] = goes ? 1u : room->goes[bone];
    }
    for (unsigned int at = 0u; at < (2u * room->ids.reaches); at += 1u)
    {
        const Reddo2dReachChain *const chain = &room->ids.reach[at / 2u];
        const unsigned int out = chain->out[at % 2u];
        const int turns = (out != REDDO2D_NONE) && (room->goes[out] != 0u) && (animation->additive == 0u);
        turn->outs = turn->outs || turns;
        for (unsigned int bone = chain->bone[0]; turns && (bone < skeleton->count.bones); bone += 1u)
        {
            // the views of the limb have its depth, and each bone of it goes with them
            const int own = (bone == chain->bone[0]) || turn_under(skeleton, bone, chain->bone[0]);
            room->goes[bone] = (own && !turn_free(skeleton, bone)) ? 1u : room->goes[bone];
        }
    }
    for (unsigned int at = 0u; at < (2u * room->ids.reaches); at += 1u)
    {
        // a view is flat, and its limbs have no more turn out of it
        const unsigned int out = room->ids.reach[at / 2u].out[at % 2u];
        room->goes[(out != REDDO2D_NONE) ? out : 0u] = (out != REDDO2D_NONE) ? 0u : room->goes[0];
    }
    if (neck != REDDO2D_NONE)
    {
        room->goes[neck] = 0u;
    }
    for (unsigned int at = 0u; (turn->args->holds != 0u) && (at < room->ids.reaches); at += 1u)
    {
        // such a limb goes out of the plane in an animation of the whole body alone
        const int base = (animation->layered == 0u) && (animation->additive == 0u);
        turn->outs = turn->outs || (base && (room->firms[at] != 0u));
    }
    turn->orders = turn->outs || ((animation->layered == 0u) && (animation->additive == 0u));
    for (unsigned int level = 0u; level < 2u; level += 1u)
    {
        const unsigned int bar = room->ids.bar[level];
        const unsigned int twist = room->ids.twist[level];
        const int turns = (bar != REDDO2D_NONE) &&
                          ((room->goes[bar] != 0u) || ((twist != REDDO2D_NONE) && (room->goes[twist] != 0u)));
        for (unsigned int bone = 0u; turns && (bone < skeleton->count.bones); bone += 1u)
        {
            // what is on the bar goes where the bar takes it
            const int end = (room->bar[bone] == (bar + 1u)) && ((room->hung[bone] != 0u) || (room->limb[bone] != 0u)) &&
                            (room->bar[skeleton->bones[bone].parent] != (bar + 1u));
            // a limb with no key of its own takes its place alone, and its turn stays that of the animation under this
            // one
            room->goes[bone] = (end && (room->goes[bone] == 0u)) ? TURN_PLACE : room->goes[bone];
        }
        if (twist != REDDO2D_NONE)
        {
            // the places of the limbs have the turn in them
            room->goes[twist] = 0u;
        }
    }
    return (moved != 0u) ? REDDO2D_READ : REDDO2D_NONE;
}

// the time of the pose `pose` of an animation of `duration` seconds
static double turn_time(unsigned int pose, double duration)
{
    return arith_min((double)pose / TURN_RATE, duration);
}

int turn_ends(const char *name, const char *end)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    const embed_word own = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = end, .cap = REDDO2D_CHAIN_BYTES);
    return (length >= own) && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name + (length - own), .other = end,
                                         .cap = REDDO2D_CHAIN_BYTES);
}

// 1 where the view `view` is nearest to a drawing between two others
static int turn_between(const Turn *turn, const TurnView *view)
{
    const float *const yaw = view->yaw;
    return (turn->room->between != 0u) && (arith_abs_f32(yaw[0]) > TURN_BETWEEN) &&
           (arith_abs_f32(yaw[1]) > TURN_BETWEEN);
}

// the end of the name of the drawings that the view `view` shows
static const char *turn_drawing_end(const Turn *turn, const TurnView *view)
{
    const float *const yaw = view->yaw;
    return turn_between(turn, view) ? s_turn_between[(yaw[0] < 0.0f) ? 1u : 0u][(yaw[1] < 0.0f) ? 1u : 0u]
                                    : s_turn_drawing[turn_drawing(view)];
}

// 1 where the bone `bone` is the first one of a limb that holds its place
static int turn_holds_first(const Turn *turn, unsigned int bone)
{
    return turn->holds && (turn->room->held[bone] == (bone + 1u));
}

// the least and the most turn of the first bone of each limb that holds its place, over the poses of the animation
static void turn_ends_read(const Turn *turn, unsigned int animation)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    TurnRoom *const room = turn->room;
    for (unsigned int pose = 0u; turn->holds && (pose < turn->poses); pose += 1u)
    {
        room->pose = room->setup;
        EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &room->pose,
                   .animation = animation, .time = turn_time(pose, skeleton->animations[animation].duration));
        for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
        {
            const float own = room->pose.bones[bone].local.rotation;
            room->least[bone] = (pose == 0u) ? own : arith_min_f32(room->least[bone], own);
            room->most[bone] = (pose == 0u) ? own : arith_max_f32(room->most[bone], own);
        }
    }
}

// How far across from its first bone `first` a limb that holds its place goes in the view, with the thing in its hand.
// That is the place of its last bone, or the middle of the farthest image that the view shows on the limb
static float turn_far_across(const Turn *turn, unsigned int first)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    const TurnRoom *const room = turn->room;
    const TurnView *const view = &turn->hold;
    const float sides = ((turn_drawing(view) == TURN_SIDE) && (view->yaw[1] < 0.0f)) ? -1.0f : 1.0f;
    float far = 0.0f;
    for (unsigned int bone = first; bone < skeleton->count.bones; bone += 1u)
    {
        const float own = (room->hold.bones[bone].world_x - room->hold.bones[first].world_x) * view->plane[0];
        far = (room->held[bone] == (first + 1u)) ? own : far;
    }
    const char *const end = turn_drawing_end(turn, &turn->view);
    for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
    {
        const Reddo2dAttachment *const image = &skeleton->attachments[at];
        const unsigned int bone = skeleton->slots[image->slot].bone;
        if ((room->held[bone] != (first + 1u)) || !turn_ends(image->name, end))
        {
            continue;
        }
        const Reddo2dPoseBone *const own = &room->hold.bones[bone];
        const float way[2] = {own->a * view->plane[0], (own->a * view->plane[1]) + (own->c * view->plane[2])};
        // the places of an image are far inside a float
        const float middle = ((own->world_x - room->hold.bones[first].world_x) * view->plane[0]) +
                             (way[0] * (float)image->value[REDDO2D_ATTACHMENT_X]) -
                             (way[1] * sides * (float)image->value[REDDO2D_ATTACHMENT_Y]);
        far = (arith_abs_f32(middle) > arith_abs_f32(far)) ? middle : far;
    }
    return far;
}

// The sway of each limb that holds its place at the pose of the room, in the view. Its lowest place is that of the pose
// that it holds. Thus the point of a sword goes up from the floor and not into it
static void turn_sway_read(const Turn *turn)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    TurnRoom *const room = turn->room;
    const float flat = turn->view.plane[0];
    const float shown = (arith_abs_f32(flat) < TURN_SWAY) ? TURN_SWAY : flat;
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        const int first = turn_holds_first(turn, bone);
        // a turn to the right puts a thing at the right down
        const int falls = first && ((room->across[bone] * shown) > 0.0f);
        const float from = falls ? room->most[bone] : room->least[bone];
        const float swing = first ? (room->pose.bones[bone].local.rotation - from) : 0.0f;
        // a part from 0 to 1 is inside a float
        const float angle = swing * (float)turn->args->sway * shown * (float)(ARITH_PI / 180.0);
        room->sway[bone][0] = arith_cos_f32(angle);
        room->sway[bone][1] = arith_sin_f32(angle);
    }
}

// the attachment of each `slot` that has a drawing for the view, into the room
static void turn_shown_read(const Turn *turn)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    const char *const body = turn_drawing_end(turn, &turn->view);
    const char *const face = turn_drawing_end(turn, &turn->face);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = turn->room->shown, .val = 0u, .bytes = EMBED_SIZEOF(turn->room->shown));
    for (unsigned int at = skeleton->count.attachments; at > 0u; at -= 1u)
    {
        const Reddo2dAttachment *const own = &skeleton->attachments[at - 1u];
        const char *const end = (turn->room->head[skeleton->slots[own->slot].bone] != 0u) ? face : body;
        turn->room->shown[own->slot] = turn_ends(own->name, end) ? own->name : turn->room->shown[own->slot];
    }
}

// 1 where the `slot` `slot` hangs behind the body: the view is before the character, and no leg that the view shows
// comes before it
static int turn_behind(const Turn *turn, unsigned int slot)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    const int front = turn_drawing(&turn->view) == TURN_FRONT;
    int behind = (turn->room->shown[slot] != EMBED_NULL) && (front || (turn->room->alone[slot] != 0u));
    for (unsigned int at = 0u; behind && (at < slot); at += 1u)
    {
        behind = (turn->room->low[skeleton->slots[at].bone] == 0u) || (turn->room->shown[at] == EMBED_NULL);
    }
    return behind;
}

// The part of the order that a `slot` has: what hangs behind the body, and the limbs behind it. Then come
// the body with its legs, and the limbs before it
static int turn_part(const Turn *turn, unsigned int slot, float near)
{
    const int low = turn->room->low[turn->args->skeleton_read->slots[slot].bone] != 0u;
    const int before = (near > TURN_DEPTH) ? 1 : 0;
    const int after = (near < -TURN_DEPTH) ? 1 : 0;
    const int alone = (turn->room->alone[slot] != 0u) && (turn_drawing(&turn->view) == TURN_BACK);
    const int hangs = !low && (alone || ((before == 0) && (after == 0))) && turn_behind(turn, slot);
    return low ? 0 : (hangs ? -2 : (before - after));
}

// the first bone on the bone `bone` that is no bar, as the hand on a forearm, and `bone` where it has none
static unsigned int turn_hand(const Reddo2dSkeleton *skeleton, unsigned int bone)
{
    for (unsigned int at = bone + 1u; at < skeleton->count.bones; at += 1u)
    {
        if ((skeleton->bones[at].parent == bone) && (skeleton->bones[at].value[REDDO2D_BONE_BAR] == 0.0))
        {
            return at;
        }
    }
    return bone;
}

// How far before the body the bone `bone` of the limb `chain` is in the view, below 0 for one that the body hides. The
// chest is a plane across the body, which leans as the body does. What is on its front side is before it in a view of
// the front, and behind it in a view of the back. In a view of the side, and for a bone beside the chest, the nearer
// one is before the other
static float turn_before(const Turn *turn, const Reddo2dReachChain *chain, unsigned int bone)
{
    const TurnRoom *const room = turn->room;
    const Reddo2dPoseBone *const own = &room->pose.bones[bone];
    const Reddo2dPoseBone *const high = &room->pose.bones[chain->bone[0]];
    const Reddo2dPoseBone *const hips = &room->pose.bones[room->ids.move[REDDO2D_MOVE_BODY]];
    const float tall = hips->world_y - high->world_y;
    const float part =
        (arith_abs_f32(tall) > TURN_BESIDE) ? arith_clamp_f32((own->world_y - high->world_y) / tall, 0.0f, 1.0f) : 0.0f;
    // how far the bone is from the line of the body at its height, in the plane of the animation
    const float across = own->world_x - high->world_x - (part * (hips->world_x - high->world_x));
    const float side = room->now[bone][0] + (across * turn->view.drawn[0]);
    const float ahead = room->now[bone][1] + (across * turn->view.drawn[1]);
    const float front = turn->view.yaw[0];
    const int plane = (arith_abs_f32(front) > TURN_LEVEL) && (arith_abs_f32(ahead) > TURN_BESIDE);
    return plane ? ((front < 0.0f) ? -ahead : ahead) : turn_near(&turn->view, side, ahead);
}

// 1 where the setup pose shows a drawing of one side in the `slot` `slot`
static int turn_sided(const Reddo2dSkeleton *skeleton, unsigned int slot)
{
    int sided = 0;
    for (unsigned int at = 0u; at < TURN_DRAWINGS; at += 1u)
    {
        sided = sided || turn_ends(skeleton->slots[slot].attachment, s_turn_drawing[at]);
    }
    return sided;
}

// 1 where the view shows something in the `slot` `slot`, or where a thing in a hand can be there
static int turn_slot_shows(const Turn *turn, unsigned int slot)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    const int plain = (skeleton->slots[slot].attachment[0] != '\0') && !turn_sided(skeleton, slot);
    return (turn->room->shown[slot] != EMBED_NULL) || plain || turn_free(skeleton, skeleton->slots[slot].bone);
}

// The part of the order that the `slot` `slot` has by the depth of its bone. A thing in a hand goes
// under the two hands on it, and the upper arm stays under the plate of its shoulder. A limb that holds its pose, and a
// leg, have the part of their setup pose
static int turn_deep_part(const Turn *turn, unsigned int slot)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    const TurnRoom *const room = turn->room;
    const unsigned int bone = skeleton->slots[slot].bone;
    const float rests = turn_near(&turn->view, room->side[bone], room->front[bone]);
    int part = TURN_PARTS * turn_part(turn, slot, rests);
    const int moves = turn_slot_shows(turn, slot);
    // what is on the back of a body hides an arm that goes back, from behind
    const int faces = turn->view.yaw[0] > -TURN_LEVEL;
    for (unsigned int at = 0u; moves && (at < room->ids.reaches); at += 1u)
    {
        const Reddo2dReachChain *const chain = &room->ids.reach[at];
        const int first = bone == chain->bone[0];
        const int second = (bone == chain->bone[1]) || turn_under(skeleton, bone, chain->bone[1]);
        if ((chain->level == 0u) || (!first && !second))
        {
            continue;
        }
        // The place of each of the two bones is its middle, which is half way to the next joint. The hand and the thing
        // in it go with the forearm, and the sheet has their order
        const unsigned int from = first ? bone : chain->bone[1];
        const unsigned int next = first ? chain->bone[1] : turn_hand(skeleton, from);
        const float start = turn_before(turn, chain, from);
        const float end = turn_before(turn, chain, next);
        // a hand that holds its pose before the chest stays there, as its sway and the turn of the shoulders are small
        const float *const upper = room->firm[at][0];
        const float *const lower = room->firm[at][1];
        const int firm = second && turn->holds && (room->firms[at] != 0u) && ((upper[2] + lower[2]) > 0.0f);
        const float shows = turn->view.yaw[0];
        const int plane = firm && (arith_abs_f32(shows) > TURN_LEVEL);
        const float middle = plane ? shows * TURN_BESIDE : ((start + end) * 0.5f);
        const int before = (middle > TURN_DEPTH) && ((second && faces) || (rests > TURN_DEPTH));
        const int after = middle < -TURN_DEPTH;
        // the sheet tells whether a hand goes over its thing, as on a haft, or under it, as on a shield
        const int thing = (turn_free(skeleton, bone) && (room->shown[slot] == EMBED_NULL)) ? 1 : 0;
        // a hand before the body is before the plate of its shoulder too, with the thing that it has
        const int ahead = TURN_PARTS + (second ? 2 : 0);
        part = (before ? ahead : (after ? -TURN_PARTS : 0)) - thing;
    }
    return part;
}

// The slots from the farthest to the nearest at the pose of the room into `order`. One with the part of another stays
// after it, as the file has them. A leg changes places with a leg alone, as a coat goes over both of them from each
// side
static void turn_order_read(const Turn *turn, unsigned char *order)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    const TurnRoom *const room = turn->room;
    int parts[REDDO2D_SLOTS];
    float near[REDDO2D_SLOTS];
    for (unsigned int slot = 0u; slot < skeleton->count.slots; slot += 1u)
    {
        const unsigned int bone = skeleton->slots[slot].bone;
        parts[slot] = turn_deep_part(turn, slot);
        near[slot] = turn_near(&turn->view, room->side[bone], room->front[bone]);
        unsigned int place = slot;
        for (; place > 0u; place -= 1u)
        {
            const unsigned int other = order[place - 1u];
            const int legs = (room->low[bone] != 0u) && (room->low[skeleton->slots[other].bone] != 0u) &&
                             (near[other] > (near[slot] + TURN_DEPTH));
            if ((parts[other] <= parts[slot]) && !legs)
            {
                break;
            }
            order[place] = order[place - 1u];
        }
        // a slot is below REDDO2D_SLOTS, which a byte holds
        order[place] = (unsigned char)slot;
    }
}

// The limbs that hold their pose, at the pose of the room. Each of their bones goes its way in the room, and the body
// takes it along. The limb keeps the part `sway` of its own swing, and it goes up by that and not down
static void turn_firm_posed(Turn *turn)
{
    TurnRoom *const room = turn->room;
    const float degrees = (float)(180.0 / ARITH_PI);
    for (unsigned int at = 0u; turn->holds && (at < room->ids.reaches); at += 1u)
    {
        if (room->firms[at] == 0u)
        {
            continue;
        }
        const Reddo2dReachChain *const chain = &room->ids.reach[at];
        const unsigned int first = chain->bone[0];
        float last = 0.0f;
        float swing = 0.0f;
        for (unsigned int step = 0u; step < 2u; step += 1u)
        {
            const float *const way = room->firm[at][step];
            const float across = (way[0] * turn->view.drawn[0]) + (way[2] * turn->view.drawn[1]);
            const float deep = (way[2] * turn->view.drawn[0]) - (way[0] * turn->view.drawn[1]);
            if (step == 0u)
            {
                // a hand that is to the right of its shoulder goes up by a turn to the left
                const float *const next = room->firm[at][1];
                const float hand = across + (next[0] * turn->view.drawn[0]) + (next[2] * turn->view.drawn[1]);
                const float from = (hand > 0.0f) ? room->most[first] : room->least[first];
                // a part from 0 to 1 is inside a float
                swing = (room->pose.bones[first].local.rotation - from) * (float)turn->args->sway;
            }
            const unsigned int bone = chain->bone[step];
            const Reddo2dPoseBone *const rest = &room->rest.bones[bone];
            const float page = (arith_atan2_f32(way[1], across) - arith_atan2_f32(rest->c, rest->a)) * degrees;
            const float whole = page - (360.0f * arith_round_f32(page / 360.0f)) + swing;
            room->pose.bones[bone].local = room->setup.bones[bone].local;
            room->pose.bones[bone].local.rotation += whole - last;
            room->lift[at][step] = arith_asin_f32(arith_clamp_f32(deep, -1.0f, 1.0f));
            last = whole;
        }
    }
}

// the values of the pose `pose` of the animation `animation` into `value`
static void turn_pose_at(Turn *turn, unsigned int animation, unsigned int pose, float *value)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    TurnRoom *const room = turn->room;
    room->pose = room->setup;
    EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &room->pose,
               .animation = animation, .time = turn_time(pose, skeleton->animations[animation].duration));
    turn_sway_read(turn);
    turn_firm_posed(turn);
    const unsigned int neck = room->ids.neck;
    turn->neck[pose] =
        turn->necks ? (room->pose.bones[neck].local.rotation - room->setup.bones[neck].local.rotation) : 0.0f;
    turn_pose_read(turn, value);
}

// the values of each pose of the animation `animation`, and the way round of each turn
static void turn_read(Turn *turn, unsigned int animation)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    const Reddo2dAnimation *const own = &skeleton->animations[animation];
    TurnRoom *const room = turn->room;
    const unsigned int row = skeleton->count.bones * TURN_VALUES;
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        room->way[bone][0] = 0.0f;
        room->way[bone][1] = 1.0f;
    }
    turn_ends_read(turn, animation);
    turn_shown_read(turn);
    room->pose = room->setup;
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        room->sway[bone][0] = 1.0f;
        room->sway[bone][1] = 0.0f;
        room->across[bone] = turn_holds_first(turn, bone) ? turn_far_across(turn, bone) : 0.0f;
    }
    turn_pose_read(turn, &room->still[0][0]);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = room->sum, .val = 0u, .bytes = EMBED_SIZEOF(room->sum));
    for (unsigned int pose = 0u; pose < turn->poses; pose += 1u)
    {
        turn_pose_at(turn, animation, pose, &turn->value[pose * row]);
    }
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        // a hand begins on the side that it has in the most of the poses
        const float size = arith_hypot_f32(room->sum[bone][0], room->sum[bone][1]);
        const int sided = (room->ends[bone] != 0u) && (size > TURN_LEAST);
        room->way[bone][0] = sided ? (room->sum[bone][0] / size) : 0.0f;
        room->way[bone][1] = sided ? (room->sum[bone][1] / size) : 1.0f;
    }
    for (unsigned int pose = 0u; pose < turn->poses; pose += 1u)
    {
        float *const value = &turn->value[pose * row];
        turn_pose_at(turn, animation, pose, value);
        if (turn->orders)
        {
            if (turn->necks)
            {
                turn_shown_read(turn);
            }
            turn_order_read(turn, &turn->order[pose * skeleton->count.slots]);
        }
        for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
        {
            float *const rotate = &value[(bone * TURN_VALUES) + TURN_ROTATE];
            if ((room->goes[bone] == 0u) || (room->over[bone] != 0u))
            {
                continue;
            }
            const float last = (pose != 0u) ? rotate[-(long long)row] : 0.0f;
            *rotate -= 360.0f * arith_round_f32((*rotate - last) / 360.0f);
        }
    }
    // an additive animation gives its change alone, as the animation under it has the place of each bone for the view
    for (unsigned int at = 0u; (own->additive != 0u) && (at < (turn->poses * row)); at += 1u)
    {
        const unsigned int kind = at % TURN_VALUES;
        const float whole = ((kind == TURN_LONG) || (kind == TURN_WIDE)) ? 1.0f : 0.0f;
        const float gone = turn->value[at] - room->still[(at % row) / TURN_VALUES][kind];
        turn->value[at] = whole + ((kind == TURN_ROTATE) ? (gone - (360.0f * arith_round_f32(gone / 360.0f))) : gone);
    }
}

// 1 where the value `place` of a pose gets keys
static int turn_goes(const TurnRoom *room, unsigned int place)
{
    const unsigned int goes = room->goes[place / TURN_VALUES];
    const unsigned int kind = place % TURN_VALUES;
    return (goes != 0u) && ((goes != TURN_PLACE) || (kind == TURN_ACROSS) || (kind == TURN_DOWN));
}

// The keys of the value `place` of each pose that a straight line between the others does not give. A value that stays
// at the one of the setup pose gets none where `rests` is 1
static void turn_thinned(Turn *turn, unsigned int row, unsigned int place, int rests)
{
    const unsigned int kind = place % TURN_VALUES;
    const float near = s_turn_near[kind];
    const float whole = ((kind == TURN_LONG) || (kind == TURN_WIDE)) ? 1.0f : 0.0f;
    int still = 1;
    int even = 1;
    for (unsigned int pose = 0u; pose < turn->poses; pose += 1u)
    {
        const float value = turn->value[(pose * row) + place];
        still = still && (arith_abs_f32(value - whole) <= near);
        even = even && (arith_abs_f32(value - turn->value[place]) <= near);
        turn->kept[(pose * row) + place] = 0u;
    }
    if (still && rests)
    {
        return;
    }
    turn->kept[place] = 1u;
    unsigned int first = 0u;
    while (!even && ((first + 1u) < turn->poses))
    {
        // the last pose that a line from the first one reaches with each pose between them near to it
        unsigned int last = first + 1u;
        int straight = 1;
        while (straight && ((last + 1u) < turn->poses))
        {
            const float from = turn->value[(first * row) + place];
            // the count of the poses is far inside a float
            const float step = (turn->value[((last + 1u) * row) + place] - from) / (float)(last + 1u - first);
            for (unsigned int at = first + 1u; straight && (at <= last); at += 1u)
            {
                const float line = from + (step * (float)(at - first));
                straight = arith_abs_f32(turn->value[(at * row) + place] - line) <= near;
            }
            last += straight ? 1u : 0u;
        }
        turn->kept[(last * row) + place] = 1u;
        first = last;
    }
}

// The drawing of the `slot` `slot` that the view shows onto the new text. A `slot` with a drawing for another side
// alone shows nothing, and one with a drawing for no side stays as it is
static void turn_drawing_put(const Turn *turn, unsigned int slot)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    const char *const name = turn->room->shown[slot];
    if ((name != EMBED_NULL) || turn_sided(skeleton, slot))
    {
        statement_name_put(turn->out, skeleton->slots[slot].name);
        mmgr_line_ch(turn->out, '.');
        skeleton_timeline_put(turn->out, REDDO2D_TIMELINE_ATTACHMENT);
        if (name != EMBED_NULL)
        {
            statement_name_put(turn->out, name);
        }
        mmgr_line_put(turn->out, ")\n");
    }
}

// The drawing of each `slot` in the view, and the slots of a face from behind, onto the new text. With `faces`, the
// slots of the head alone
static void turn_slots_put(const Turn *turn, int faces)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    for (unsigned int slot = 0u; slot < skeleton->count.slots; slot += 1u)
    {
        const unsigned int bone = skeleton->slots[slot].bone;
        const int head = turn->room->head[bone] != 0u;
        if (faces && !head)
        {
            continue;
        }
        turn_drawing_put(turn, slot);
        const int face = turn->room->front[bone] != 0.0f;
        const int hides = (head ? turn->face.yaw[0] : turn->view.yaw[0]) < -TURN_LEAST;
        if (face && (hides || turn->necks))
        {
            statement_name_put(turn->out, skeleton->slots[slot].name);
            mmgr_line_ch(turn->out, '.');
            skeleton_timeline_put(turn->out, REDDO2D_TIMELINE_ALPHA);
            mmgr_line_put(turn->out, hides ? "0)\n" : "1)\n");
        }
    }
}

// the key of the value `place` at the pose `pose` onto the new text
static void turn_key_put(const Turn *turn, unsigned int row, unsigned int place, unsigned int pose)
{
    const unsigned int kind = place % TURN_VALUES;
    const double value = (double)turn->value[(pose * row) + place];
    statement_name_put(turn->out, turn->args->skeleton_read->bones[place / TURN_VALUES].name);
    mmgr_line_ch(turn->out, '.');
    skeleton_timeline_put(turn->out, s_turn_timeline[kind]);
    dopesheet_number_put(turn->out, arith_round(value * s_turn_round[kind]) / s_turn_round[kind]);
    mmgr_line_put(turn->out, ")\n");
}

// the truth `place` of an animation, where `is` is not 0
static void turn_truth_put(VerbaLinea *out, unsigned int place, unsigned int is)
{
    if (is != 0u)
    {
        skeleton_key_word_put(out, SKELETON_RULES_ANIMATION, STATEMENT_NUMBER, place);
        mmgr_line_put(out, "true");
    }
}

void turn_name_put(VerbaLinea *out, const Reddo2dAnimation *animation, double yaw)
{
    char name[REDDO2D_CHAIN_BYTES + 8u];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    const double round = yaw - (360.0 * arith_floor(yaw / 360.0));
    mmgr_line_put(&line, animation->name);
    mmgr_line_ch(&line, '_');
    // a yaw in a round is from 0 to 359 as a whole number
    mmgr_line_decimal(&line, (unsigned long long)arith_round(round) % 360ULL, 1u);
    (void)mmgr_line_finish(&line);
    skeleton_statement_put(out, SKELETON_RULES_ANIMATION);
    statement_name_put(out, name);
    turn_truth_put(out, SKELETON_SEQUENCE_LAYERED, animation->layered);
    turn_truth_put(out, SKELETON_SEQUENCE_ADDITIVE, animation->additive);
    mmgr_line_ch(out, '\n');
}

// The pose of the limbs that hold their place, for the drawing that the view at the yaw `yaw` shows. A pose with no
// such animation holds nothing in that view
static void turn_hold_read(Turn *turn, double yaw)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    char name[REDDO2D_CHAIN_BYTES];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    mmgr_line_put(&line, turn->args->hold);
    mmgr_line_put(&line, turn_between(turn, &turn->view)
                             ? s_turn_posed[(turn->view.yaw[0] < 0.0f) ? 1u : 0u][(turn->view.yaw[1] < 0.0f) ? 1u : 0u]
                             : s_turn_drawing[turn_drawing(&turn->view)]);
    unsigned int place = (mmgr_line_finish(&line) != 0u) ? merge_found(skeleton, name) : skeleton->count.animations;
    if (place == skeleton->count.animations)
    {
        line = mmgr_line_over(name, EMBED_SIZEOF(name));
        mmgr_line_put(&line, turn->args->hold);
        mmgr_line_put(&line, s_turn_drawing[turn_drawing(&turn->view)]);
        place = (mmgr_line_finish(&line) != 0u) ? merge_found(skeleton, name) : place;
    }
    turn->holds = place < skeleton->count.animations;
    if (turn->holds)
    {
        Reddo2dPose *const pose = &turn->room->hold;
        turn->hold = turn_view(yaw, skeleton->animations[place].yaw, turn->args->pitch);
        *pose = turn->room->setup;
        EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = pose, .animation = place,
                   .time = 0.0);
        EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = pose);
    }
}

// 1 where the order of the slots at the pose `pose` is another one than at the pose before it
static int turn_order_new(const Turn *turn, unsigned int pose)
{
    const unsigned int slots = turn->args->skeleton_read->count.slots;
    const unsigned char *const order = &turn->order[pose * slots];
    return turn->orders && ((pose == 0u) || (EMBED_CALL(memor.cmp, MemoriaCfg, .src = order, .other = order - slots,
                                                        .bytes = slots) != 0));
}

// the order of the slots at the pose `pose` onto the new text
static void turn_order_put(const Turn *turn, unsigned int pose)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    unsigned int order[REDDO2D_SLOTS];
    unsigned int lines = 0u;
    for (unsigned int slot = 0u; slot < skeleton->count.slots; slot += 1u)
    {
        order[slot] = turn->order[(pose * skeleton->count.slots) + slot];
    }
    draw_order_put(skeleton, order, EMBED_NULL, skeleton->count.slots, turn->out, &lines);
}

// The view of the head at the pose `pose` set. 1 where the neck turns and the head shows another drawing than before
static int turn_face_new(Turn *turn, unsigned int pose)
{
    if (!turn->necks)
    {
        return 0;
    }
    turn_face_viewed(turn, (double)turn->neck[pose]);
    const float *const yaw = turn->face.yaw;
    // the drawings between two others come after the three, by the signs of the view. The two sides are not the same
    const unsigned int signs = ((yaw[0] < 0.0f) ? 2u : 0u) + ((yaw[1] < 0.0f) ? 1u : 0u);
    const unsigned int side = turn_drawing(&turn->face);
    const unsigned int shows = turn_between(turn, &turn->face)
                                   ? (TURN_DRAWINGS + 1u + signs)
                                   : ((side == TURN_SIDE) && (yaw[1] < 0.0f) ? TURN_DRAWINGS : side);
    const int looks = (pose == 0u) || (shows != turn->looked);
    turn->looked = shows;
    return looks;
}

// The animation `place` at the yaw `yaw` onto the new text
static void turn_animation_put(Turn *turn, unsigned int place, double yaw)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    const Reddo2dAnimation *const animation = &skeleton->animations[place];
    const TurnRoom *const room = turn->room;
    const unsigned int row = skeleton->count.bones * TURN_VALUES;
    const int base = (animation->layered == 0u) && (animation->additive == 0u);
    turn->view = turn_view(yaw, animation->yaw, turn->args->pitch);
    turn->face = turn->view;
    turn->yaw = yaw;
    turn->drawn = animation->yaw;
    turn->holds = 0;
    if (base && (turn->args->holds != 0u))
    {
        turn_hold_read(turn, yaw);
    }
    turn_read(turn, place);
    for (unsigned int at = 0u; at < row; at += 1u)
    {
        if (turn_goes(room, at))
        {
            turn_thinned(turn, row, at, base || (animation->additive != 0u) || (room->over[at / TURN_VALUES] != 0u));
        }
    }
    turn_name_put(turn->out, animation, yaw);
    for (unsigned int pose = 0u; pose < turn->poses; pose += 1u)
    {
        const int orders = turn_order_new(turn, pose);
        const int looks = turn_face_new(turn, pose);
        int keyed = (pose == 0u) || orders || looks;
        for (unsigned int at = 0u; !keyed && (at < row); at += 1u)
        {
            keyed = turn_goes(room, at) && (turn->kept[(pose * row) + at] != 0u);
        }
        if (!keyed)
        {
            continue;
        }
        skeleton_statement_put(turn->out, SKELETON_RULES_TIME);
        dopesheet_number_put(turn->out, turn_time(pose, animation->duration));
        mmgr_line_ch(turn->out, '\n');
        for (unsigned int at = 0u; at < row; at += 1u)
        {
            const unsigned int bone = at / TURN_VALUES;
            const int goes = turn_goes(room, at);
            const int inherits = turn_free(skeleton, bone) ||
                                 (skeleton->bones[bone].value[REDDO2D_BONE_INHERIT] == (double)REDDO2D_INHERIT_NORMAL);
            if (goes && (pose == 0u) && ((at % TURN_VALUES) == 0u) && !inherits && (animation->additive == 0u))
            {
                // the values are against the whole matrix of the parent
                statement_name_put(turn->out, skeleton->bones[bone].name);
                mmgr_line_ch(turn->out, '.');
                skeleton_timeline_put(turn->out, REDDO2D_TIMELINE_INHERIT);
                mmgr_line_put(turn->out, skeleton_words()[SKELETON_WORDS_INHERIT].words[REDDO2D_INHERIT_NORMAL]);
                mmgr_line_put(turn->out, ")\n");
            }
            if (goes && (turn->kept[(pose * row) + at] != 0u))
            {
                turn_key_put(turn, row, at, pose);
            }
        }
        if (looks || (base && (pose == 0u)))
        {
            turn_shown_read(turn);
            turn_slots_put(turn, !base || (pose != 0u));
        }
        if (orders)
        {
            turn_order_put(turn, pose);
        }
    }
    skeleton_end_put(turn->out);
}

// the identities and the setup pose of the room, and the place of each bone against the body: 1, or 0 with no body
static int turn_room_made(const Turn *turn)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    TurnRoom *const room = turn->room;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = room, .val = 0u, .bytes = EMBED_SIZEOF(TurnRoom));
    (void)EMBED_CALL(reddo2d_bone_id.found, Reddo2dBoneIdCfg, .skeleton_read = skeleton, .ids_out = &room->ids);
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &room->setup,
               .skin = REDDO2D_NONE);
    for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
    {
        room->between |= turn_ends(skeleton->attachments[at].name, s_turn_between[0][0]) ? 1u : 0u;
    }
    // a `slot` has drawings between the sides alone where each of its attachments is one of them
    EMBED_CALL(memor.set, MemoriaCfg, .dst = room->alone, .val = 0u, .bytes = EMBED_SIZEOF(room->alone));
    for (unsigned int step = 0u; step < 2u; step += 1u)
    {
        for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
        {
            const Reddo2dAttachment *const own = &skeleton->attachments[at];
            int between = 0;
            for (unsigned int yaw = 0u; yaw < 4u; yaw += 1u)
            {
                between = between || turn_ends(own->name, s_turn_between[yaw / 2u][yaw % 2u]);
            }
            if (between == (step == 0u))
            {
                room->alone[own->slot] = (step == 0u) ? 1u : 0u;
            }
        }
    }
    room->rest = room->setup;
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &room->rest);
    const unsigned int body = room->ids.move[REDDO2D_MOVE_BODY];
    if (body == REDDO2D_NONE)
    {
        return 0;
    }
    for (unsigned int bone = skeleton->bones[body].parent; bone != REDDO2D_NONE; bone = skeleton->bones[bone].parent)
    {
        room->over[bone] = 1u;
    }
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        const unsigned int parent = skeleton->bones[bone].parent;
        const int hangs = (parent != REDDO2D_NONE) && (parent < bone);
        room->body[bone] = ((bone == body) || (hangs && (room->body[parent] != 0u))) ? 1u : 0u;
        // a place of a bone is far inside a float
        room->side[bone] = (float)skeleton->bones[bone].value[REDDO2D_BONE_SIDE] + (hangs ? room->side[parent] : 0.0f);
        room->front[bone] =
            (float)skeleton->bones[bone].value[REDDO2D_BONE_FRONT] + (hangs ? room->front[parent] : 0.0f);
        const int own = skeleton->bones[bone].value[REDDO2D_BONE_BAR] != 0.0;
        if (hangs && !own && (skeleton->bones[parent].value[REDDO2D_BONE_BAR] != 0.0))
        {
            // the setup pose shows the front, and a place along the bar is then a place to the side
            room->side[bone] += room->rest.bones[bone].world_x - room->rest.bones[parent].world_x;
            room->hung[bone] = 1u;
            room->holds[parent] = 1u;
            room->bar[bone] = parent + 1u;
            room->along[bone] = room->side[bone] - room->side[parent];
        }
        else if (hangs)
        {
            room->bar[bone] = own ? 0u : room->bar[parent];
            room->along[bone] = own ? 0.0f : room->along[parent];
        }
        for (unsigned int at = 0u; (room->hung[bone] == 0u) && (at < room->ids.reaches); at += 1u)
        {
            // a limb beside a bar, on the bone that the bar is on
            const unsigned int bar = room->ids.bar[(room->ids.reach[at].level == 0u) ? 0u : 1u];
            if ((room->ids.reach[at].bone[0] == bone) && (bar != REDDO2D_NONE) &&
                (skeleton->bones[bar].parent == parent))
            {
                room->bar[bone] = bar + 1u;
                room->along[bone] = room->side[bone] - room->side[parent];
            }
        }
    }
    // the body gets short from its bone up to the one that the upper chains share
    for (unsigned int bone = room->ids.top; (bone != REDDO2D_NONE) && (room->body[bone] != 0u);
         bone = skeleton->bones[bone].parent)
    {
        room->limb[bone] = 1u;
    }
    for (unsigned int at = 0u; at < room->ids.reaches; at += 1u)
    {
        room->limb[room->ids.reach[at].bone[0]] = 1u;
        room->limb[room->ids.reach[at].bone[1]] = 1u;
    }
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        const unsigned int parent = skeleton->bones[bone].parent;
        room->low[bone] = ((parent != REDDO2D_NONE) && (parent < bone)) ? room->low[parent] : 0u;
        for (unsigned int at = 0u; at < room->ids.reaches; at += 1u)
        {
            const int begins = (room->ids.reach[at].bone[0] == bone) && (room->ids.reach[at].level == 0u);
            room->low[bone] = begins ? 1u : room->low[bone];
            room->head[bone] = ((bone == room->ids.turn[REDDO2D_TURN_HEAD]) ||
                                ((parent != REDDO2D_NONE) && (parent < bone) && (room->head[parent] != 0u)))
                                   ? 1u
                                   : 0u;
            const int ends = turn_under(skeleton, bone, room->ids.reach[at].bone[1]) && !turn_free(skeleton, bone);
            room->ends[bone] = ends ? 1u : room->ends[bone];
        }
    }
    return 1;
}

// The bones of each limb that holds its place marked. 1, or 0 for a name that is not the first bone of a limb
static int turn_holds_marked(const Turn *turn)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    TurnRoom *const room = turn->room;
    unsigned int marked = 0u;
    for (unsigned int bone = 0u; (turn->args->holds != 0u) && (bone < skeleton->count.bones); bone += 1u)
    {
        const unsigned int parent = skeleton->bones[bone].parent;
        room->held[bone] = ((parent != REDDO2D_NONE) && (parent < bone)) ? room->held[parent] : 0u;
        for (unsigned int at = 0u; at < room->ids.reaches; at += 1u)
        {
            const int begins = room->ids.reach[at].bone[0] == bone;
            for (unsigned int name = 0u; begins && (name < turn->args->holds); name += 1u)
            {
                if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = skeleton->bones[bone].name,
                               .other = turn->args->holds_read[name], .cap = REDDO2D_CHAIN_BYTES))
                {
                    room->held[bone] = bone + 1u;
                    marked += 1u;
                }
            }
        }
    }
    return marked >= turn->args->holds;
}

// 1 where the animation `name` is the turn of another one: that name, `_` and a yaw
static int turn_made(const Reddo2dSkeleton *skeleton, const char *name)
{
    char stem[REDDO2D_CHAIN_BYTES];
    const char *const line =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES, .byte = '_');
    if ((line == EMBED_NULL) || (line[1] == '\0'))
    {
        return 0;
    }
    const embed_word digits =
        EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = line + 1, .other = "0123456789", .cap = REDDO2D_CHAIN_BYTES);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = stem, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    stem[line - name] = '\0';
    return (line[1u + digits] == '\0') && (merge_found(skeleton, stem) < skeleton->count.animations);
}

int turn_picks(const Reddo2dTurnCfg *args, unsigned int place)
{
    int picks = (args->names == 0u) && !turn_made(args->skeleton_read, args->skeleton_read->animations[place].name);
    for (unsigned int at = 0u; !picks && (at < args->names); at += 1u)
    {
        picks = merge_found(args->skeleton_read, args->names_read[at]) == place;
    }
    return picks;
}

// How far the way `way` of the room is from the ways that the views show, in degrees. `seen` has the cosine and the
// sine of the yaw of each view, and the turn of the bone on its page. The farthest view counts the most. A way that a
// view shows short counts as far, as that view draws it long
static float turn_firm_off(const float *way, const float (*seen)[3], unsigned int views)
{
    float most = 0.0f;
    float sum = 0.0f;
    float shown = 1.0f;
    for (unsigned int view = 0u; view < views; view += 1u)
    {
        const float across = (way[0] * seen[view][0]) + (way[2] * seen[view][1]);
        const float size = arith_hypot_f32(across, way[1]);
        const float off = (arith_atan2_f32(way[1], across) * (float)(180.0 / ARITH_PI)) - seen[view][2];
        const float round = arith_abs_f32(off - (360.0f * arith_round_f32(off / 360.0f)));
        const float own = (size < TURN_SHORT) ? arith_max_f32(round, TURN_FAR) : round;
        most = arith_max_f32(most, own);
        sum += own;
        shown = arith_min_f32(shown, size);
    }
    return most + (0.05f * sum) + (TURN_LONGER * (1.0f - shown));
}

// The way in the room of the bone `bone` that is the nearest to those of the `views` views, into `way`
static void turn_firm_solved(const float (*seen)[3], unsigned int views, float *way)
{
    float least = 0.0f;
    for (unsigned int up = 0u; up <= TURN_STEPS; up += 1u)
    {
        for (unsigned int round = 0u; round < (2u * TURN_STEPS); round += 1u)
        {
            const float tall = ((float)up / (float)TURN_STEPS * (float)ARITH_PI) - (float)(ARITH_PI / 2.0);
            const float turn = (float)round / (float)TURN_STEPS * (float)ARITH_PI;
            const float flat = arith_cos_f32(tall);
            const float own[3] = {flat * arith_cos_f32(turn), arith_sin_f32(tall), flat * arith_sin_f32(turn)};
            const float off = turn_firm_off(own, seen, views);
            if (((up == 0u) && (round == 0u)) || (off < least))
            {
                least = off;
                way[0] = own[0];
                way[1] = own[1];
                way[2] = own[2];
            }
        }
    }
}

// 1 where the animation `place` has a key of the turn of the bone `bone`
static int turn_keyed(const Reddo2dSkeleton *skeleton, unsigned int place, unsigned int bone)
{
    const Reddo2dAnimation *const own = &skeleton->animations[place];
    int keyed = 0;
    for (unsigned int at = own->first_key; !keyed && (at < (own->first_key + own->keys)); at += 1u)
    {
        const Reddo2dKey *const key = &skeleton->keys[at];
        keyed = (REDDO2D_SKELETON_KIND(key->target) == REDDO2D_SKELETON_BONE) &&
                (REDDO2D_SKELETON_INDEX(key->target) == bone) && (key->timeline == REDDO2D_TIMELINE_ROTATE);
    }
    return keyed;
}

// The one pose in the room of each limb that holds. Each view of the pose gives the way of a bone on its own page
static void turn_firms_found(Turn *turn)
{
    const Reddo2dSkeleton *const skeleton = turn->args->skeleton_read;
    TurnRoom *const room = turn->room;
    for (unsigned int at = 0u; at < room->ids.reaches; at += 1u)
    {
        const Reddo2dReachChain *const chain = &room->ids.reach[at];
        float seen[2][TURN_DRAWINGS + 4u][3];
        unsigned int views = 0u;
        for (unsigned int view = 0u; (room->held[chain->bone[0]] != 0u) && (view < (TURN_DRAWINGS + 4u)); view += 1u)
        {
            const unsigned int between = view - TURN_DRAWINGS;
            const char *const end =
                (view < TURN_DRAWINGS) ? s_turn_drawing[view] : s_turn_posed[between / 2u][between % 2u];
            char name[REDDO2D_CHAIN_BYTES];
            VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
            mmgr_line_put(&line, turn->args->hold);
            mmgr_line_put(&line, end);
            const unsigned int place =
                (mmgr_line_finish(&line) != 0u) ? merge_found(skeleton, name) : skeleton->count.animations;
            if ((place >= skeleton->count.animations) ||
                !(turn_keyed(skeleton, place, chain->bone[0]) || turn_keyed(skeleton, place, chain->bone[1])))
            {
                // the view does not draw this limb
                continue;
            }
            float yaw[2];
            turn_parts(skeleton->animations[place].yaw, yaw);
            room->hold = room->setup;
            EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &room->hold,
                       .animation = place, .time = 0.0);
            EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &room->hold);
            for (unsigned int step = 0u; step < 2u; step += 1u)
            {
                const Reddo2dPoseBone *const own = &room->hold.bones[chain->bone[step]];
                seen[step][views][0] = yaw[0];
                seen[step][views][1] = yaw[1];
                seen[step][views][2] = arith_atan2_f32(own->c, own->a) * (float)(180.0 / ARITH_PI);
            }
            views += 1u;
        }
        room->firms[at] = (views != 0u) ? 1u : 0u;
        for (unsigned int step = 0u; (views != 0u) && (step < 2u); step += 1u)
        {
            turn_firm_solved(seen[step], views, room->firm[at][step]);
        }
    }
}

// Each animation that the names pick, at each yaw, onto the new text. The answer is REDDO2D_READ, or a refusal
static unsigned int turn_each_put(Turn *turn)
{
    const Reddo2dTurnCfg *const args = turn->args;
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    merge_head_put(skeleton, args->text, args->length, turn->out);
    for (unsigned int place = 0u; place < skeleton->count.animations; place += 1u)
    {
        const Reddo2dAnimation *const own = &skeleton->animations[place];
        const unsigned int marked = turn_picks(args, place) ? turn_bones_marked(turn, own) : REDDO2D_NONE;
        if ((marked == REDDO2D_RANGE) && (args->names != 0u))
        {
            return marked;
        }
        // an animation of a minute has a few thousand poses, which an unsigned int holds
        turn->poses = (own->duration > 0.0) ? ((unsigned int)arith_ceil(own->duration * TURN_RATE) + 1u) : 1u;
        for (unsigned int yaw = 0u; (marked == REDDO2D_READ) && (yaw < args->yaws); yaw += 1u)
        {
            turn_animation_put(turn, place, args->yaws_read[yaw]);
        }
    }
    return REDDO2D_READ;
}

unsigned int reddo2d_turn_turned(const Reddo2dTurnCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    if (!((args->pitch >= 0.0) && (args->pitch <= 90.0) && (args->sway >= 0.0) && (args->sway <= 1.0)))
    {
        return REDDO2D_RANGE;
    }
    for (unsigned int at = 0u; at < args->names; at += 1u)
    {
        if (merge_found(skeleton, args->names_read[at]) >= skeleton->count.animations)
        {
            return REDDO2D_NAME_UNKNOWN;
        }
    }
    if (turn_thing_is(skeleton))
    {
        // a thing has no limb that holds another
        return (args->holds == 0u) ? turn_thing_turned(args) : REDDO2D_NAME_UNKNOWN;
    }
    double longest = 0.0;
    for (unsigned int at = 0u; at < skeleton->count.animations; at += 1u)
    {
        longest = turn_picks(args, at) ? arith_max(longest, skeleton->animations[at].duration) : longest;
    }
    const embed_word most = ((embed_word)(longest * TURN_RATE) + 3u) * skeleton->count.bones * TURN_VALUES;
    Turn turn = {.args = args, .out = &args->text_out->line};
    turn.room = g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(TurnRoom), args->owner);
    turn.value = g_platform_guard->temporary_buf_alloc((most + 1u) * EMBED_SIZEOF(float), args->owner);
    turn.kept = g_platform_guard->temporary_buf_alloc(most + 1u, args->owner);
    turn.order = g_platform_guard->temporary_buf_alloc(
        (((embed_word)(longest * TURN_RATE) + 3u) * skeleton->count.slots) + 1u, args->owner);
    turn.neck = g_platform_guard->temporary_buf_alloc(((embed_word)(longest * TURN_RATE) + 3u) * EMBED_SIZEOF(float),
                                                      args->owner);
    unsigned int answer = REDDO2D_NO_CELL;
    if ((turn.neck != EMBED_NULL) && (turn.room != EMBED_NULL) && (turn.value != EMBED_NULL) &&
        (turn.kept != EMBED_NULL) && (turn.order != EMBED_NULL))
    {
        const int made = turn_room_made(&turn);
        const int holds = made && turn_holds_marked(&turn);
        if (holds && (args->holds != 0u))
        {
            turn_firms_found(&turn);
        }
        answer = made ? (holds ? turn_each_put(&turn) : REDDO2D_NAME_UNKNOWN) : REDDO2D_RANGE;
        answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(turn.out)) ? REDDO2D_NO_CELL : answer;
    }
    void *const cell[5] = {turn.neck, turn.order, turn.kept, turn.value, turn.room};
    for (unsigned int at = 0u; at < 5u; at += 1u)
    {
        if (cell[at] != EMBED_NULL)
        {
            g_platform_guard->buf_release(cell[at], args->owner);
        }
    }
    return answer;
}

unsigned int reddo2d_turn_viewed(const Reddo2dTurnCfg *args)
{
    Turn turn = {.args = args};
    turn.room = g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(TurnRoom), args->owner);
    if (turn.room == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    const unsigned int posed =
        (args->names != 0u) ? merge_found(skeleton, args->names_read[0]) : skeleton->count.animations;
    const int known = (args->names == 0u) || (posed < skeleton->count.animations);
    const unsigned int answer = turn_room_made(&turn) ? (known ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN) : REDDO2D_RANGE;
    const int moves = posed < skeleton->count.animations;
    turn.view = turn_view(args->yaws_read[0], moves ? skeleton->animations[posed].yaw : 0.0, args->pitch);
    turn.face = turn.view;
    turn.room->pose = turn.room->setup;
    if ((answer == REDDO2D_READ) && moves)
    {
        EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &turn.room->pose,
                   .animation = posed, .time = 0.0);
    }
    turn_now_read(turn.room, &turn.room->pose, skeleton->count.bones);
    turn_hung_moved(turn.room, &turn.room->pose, skeleton->count.bones);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &turn.room->pose);
    for (unsigned int bone = 0u; (answer == REDDO2D_READ) && (bone < skeleton->count.bones); bone += 1u)
    {
        turn.room->way[bone][1] = 1.0f;
        const TurnMatrix own = turn_matrix(&turn, bone);
        args->places_out[bone] =
            (Reddo2dTurnPlace){own.a,
                               own.b,
                               own.c,
                               own.d,
                               own.x,
                               own.y,
                               turn_near(&turn.view, turn.room->side[bone], turn.room->front[bone])};
    }
    g_platform_guard->buf_release(turn.room, args->owner);
    return answer;
}
