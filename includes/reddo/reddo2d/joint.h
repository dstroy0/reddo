// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// joint.h: the range of the joints of a person, and where an animation goes past it. A shoulder is a ball in a socket.
// Its arm can go to each way in the room, but the body masks a part of them off. Out, ahead and up it is free. Across
// the chest and to the back it goes a little way alone.
//
// The range of a shoulder and of a hip is thus a table of a turn round the body. It has the most angle from straight
// down at each one. An elbow and a knee are hinges, and they bend to one side. The shoulders turn against the hips by a
// part of a right angle (joint.c)
#ifndef REDDO2D_JOINT_H
#define REDDO2D_JOINT_H
#include "embed_dispatch_layout.h"
#include "platform/platform_pool.h"
#include "skeleton.h"

// The joints: the two kinds of a ball in a socket, the two kinds of a hinge, and the two of the trunk
#define REDDO2D_JOINT_SHOULDER 0u
#define REDDO2D_JOINT_HIP 1u
#define REDDO2D_JOINT_ELBOW 2u
#define REDDO2D_JOINT_KNEE 3u
#define REDDO2D_JOINT_TWIST 4u
#define REDDO2D_JOINT_LEAN 5u
#define REDDO2D_JOINT_NECK 6u
#define REDDO2D_JOINT_KINDS 7u
// the joints of an animation that go past their range at most
#define REDDO2D_JOINT_OVERS 32u

// A joint that goes past its range: its bone and its kind. `degrees` is how far it goes past at most, and `time` is
// when it does so, in seconds
typedef struct
{
    unsigned int bone;
    unsigned int kind;
    float degrees;
    double time;
} Reddo2dJointOver;

typedef struct Reddo2dJointCfg Reddo2dJointCfg;

// The joints of the animation `animation` of `skeleton_read` that go past the range of a person, into `overs_out`,
// which has room for REDDO2D_JOINT_OVERS. Their count goes into `count_out`. The limbs are the chains of the skeleton
// (bone_id.h), and the yaw of the animation tells which ways of the room its plane shows.
//
// An animation with no depth shows the way of a limb in its own plane alone. The bars of the shoulders and of the hips
// tell how the chest and the hips turn (turn.h). The side of an elbow and of a knee counts where the animation shows
// the side of the character.
//
// The poses take a cell from `owner` and give it back. The answer is REDDO2D_READ, REDDO2D_NO_CELL, or REDDO2D_RANGE
// for an animation past the table and for a skeleton with no limb
unsigned int reddo2d_joint_measured(const Reddo2dJointCfg *args);

struct Reddo2dJointCfg
{
    const Reddo2dSkeleton *skeleton_read;
    unsigned int animation;
    Reddo2dJointOver *overs_out;
    unsigned int *count_out;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*measured)(const Reddo2dJointCfg *args);
} Reddo2dJointNs;
EMBED_TABLE_LAYOUT(Reddo2dJointNs, measured);
EMBED_TABLE_STORAGE Reddo2dJointNs reddo2d_joint EMBED_UNUSED = {
    .measured = reddo2d_joint_measured,
};

#endif
