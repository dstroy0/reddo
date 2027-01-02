// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// carry.h: the animations of one skeleton on the bones of another one. The identities of the bones say which bone does
// the work of which (bone_id.h), and the names do not count.
//
// A chain that reaches takes the place of its end, and not its turns. The place goes by the lengths of the two chains.
// A chain of two bones has one pose for the place of its end and the side of its bend. Thus other lengths and another
// setup pose give the same gesture (carry.c)
#ifndef REDDO2D_CARRY_H
#define REDDO2D_CARRY_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "skeleton.h"

typedef struct Reddo2dCarryCfg Reddo2dCarryCfg;

// With `limb`, the name of the first bone of a chain, that chain alone goes. One of the two skeletons has the chain in
// its body, and the other one has one chain and no body. Thus a limb has its motions apart from a body, and a body
// takes them
//
// 1 where a key of an animation of `from_read` has a bone whose name `into_read` does not have, and each skeleton has a
// chain that reaches. An animation goes by the names of its bones otherwise. With `limb` the answer is 1
int reddo2d_carry_needed(const Reddo2dCarryCfg *args);
// The text of a skeleton onto the empty text `text_out`. `text` is the text of `into_read`, and its lines before its
// first animation come first. Then it has each animation of `from_read` that moves a bone with an identity, with its
// keys for the bones of `into_read`.
//
// An animation with `additive` gives the change of each turn alone. Each other one gives the pose, and the setup pose
// of `into_read` does not change it. `lost_out` gets the count of the keys that have no such bone, as a key of a slot.
// The cells come from `owner`. The answer is REDDO2D_READ, REDDO2D_NO_CELL, or REDDO2D_NAME_UNKNOWN for a `limb` that
// is no such chain
unsigned int reddo2d_carry_carried(const Reddo2dCarryCfg *args);

struct Reddo2dCarryCfg
{
    const Reddo2dSkeleton *from_read;
    const Reddo2dSkeleton *into_read;
    const char *text;
    unsigned int length;
    PlatformText *text_out;
    unsigned int *lost_out;
    const char *limb;
    const CellOwner *owner;
};

typedef struct
{
    int (*needed)(const Reddo2dCarryCfg *args);
    unsigned int (*carried)(const Reddo2dCarryCfg *args);
} Reddo2dCarryNs;
EMBED_TABLE_LAYOUT(Reddo2dCarryNs, needed, carried);
EMBED_TABLE_STORAGE Reddo2dCarryNs reddo2d_carry EMBED_UNUSED = {
    .needed = reddo2d_carry_needed,
    .carried = reddo2d_carry_carried,
};

#endif
