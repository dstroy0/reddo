// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pose_points.h: the turns of the pose from known points of the circle. The circle has 256 points, and the arc from 0
// to an eighth of a turn has 129. A call goes to the nearest point and slides from there to its place.
//
// The slide along the circle is a turn below 1/81, and three terms of its series give it to the last bits of a float.
// The slide along the arc is a cross product over a dot product, below 1/255, and two terms give its angle.
//
// A quarter of a turn is a point itself. Thus 90 degrees gives a cosine of 0 and a sine of 1
#ifndef REDDO2D_POSE_POINTS_H
#define REDDO2D_POSE_POINTS_H
#include "base/arith/arith.h"
#include "embed_types.h"

// the points of the circle, and the segments of the arc
#define POSE_POINTS 256u
#define POSE_ARCS 128u
// the most degrees that a turn takes as they are, past which a float holds no part of a turn
#define POSE_POINTS_MOST 1.0e9F

// the cosine and the sine of each point of the circle, and the angle of each point of the arc in radians
extern const float g_pose_points[POSE_POINTS][2];
extern const float g_pose_arcs[POSE_ARCS + 1u];

// the cosine and the sine of one turn
typedef struct
{
    float cos;
    float sin;
} PoseTurn;

// the cosine and the sine of `degrees`
EMBED_INLINE PoseTurn pose_turn_of(float degrees)
{
    // a value that is no number takes the bound, and so the cast below has a number inside its range
    const float low = (degrees > -POSE_POINTS_MOST) ? degrees : -POSE_POINTS_MOST;
    const float bounded = (low < POSE_POINTS_MOST) ? low : POSE_POINTS_MOST;
    const float places = bounded * ((float)POSE_POINTS / 360.0f);
    // the cast cuts toward 0, and the half on the side of the sign makes it the nearest whole number
    const embed_i32 whole = (embed_i32)(places + ((places < 0.0f) ? -0.5f : 0.5f));
    const float left = (places - (float)whole) * (float)((2.0 * ARITH_PI) / (double)POSE_POINTS);
    // the mask of the points takes a turn below 0 round the circle, as the word wraps at a whole count of turns
    const float *const point = g_pose_points[(embed_u32)whole & (POSE_POINTS - 1u)];
    const float square = left * left;
    const float along = 1.0f - (0.5f * square);
    const float beside = left - (left * square * (1.0f / 6.0f));
    return (PoseTurn){(point[0] * along) - (point[1] * beside), (point[1] * along) + (point[0] * beside)};
}

// The angle of the direction `across`, `down` in radians, from minus a half turn to a half turn, and 0 for no direction
EMBED_INLINE float pose_angle_of(float down, float across)
{
    const float wide = (across < 0.0f) ? -across : across;
    const float tall = (down < 0.0f) ? -down : down;
    const int steep = tall > wide;
    const float most = steep ? tall : wide;
    const float least = steep ? wide : tall;
    // a direction of no length divides by 1
    const float ratio = least / ((most > 0.0f) ? most : 1.0f);
    // the ratio is from 0 to 1, and a value that is no number takes 0
    const embed_u32 at = (ratio <= 1.0f) ? (embed_u32)((ratio * (float)POSE_ARCS) + 0.5f) : 0u;
    const float known = (float)at * (1.0f / (float)POSE_ARCS);
    const float slide = (ratio - known) / (1.0f + (ratio * known));
    const float arc = g_pose_arcs[at] + (slide - (slide * slide * slide * (1.0f / 3.0f)));
    const float folded = steep ? ((float)(ARITH_PI / 2.0) - arc) : arc;
    const float half = (across < 0.0f) ? ((float)ARITH_PI - folded) : folded;
    return (down < 0.0f) ? -half : half;
}

// the angle whose cosine is `cosine`, from 0 to a half turn, a value past 1 or -1 read as that bound
EMBED_INLINE float pose_angle_of_cosine(float cosine)
{
    const float bounded = arith_min_f32(arith_max_f32(cosine, -1.0f), 1.0f);
    return pose_angle_of(arith_root_f32((1.0f - bounded) * (1.0f + bounded)), bounded);
}

#endif
