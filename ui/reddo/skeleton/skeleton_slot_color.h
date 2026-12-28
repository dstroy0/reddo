// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_slot_color.h: the color of a `slot` and its changes that no key holds. A color has two parts, its red, green
// and blue, and its alpha. The dark color of Tint Black goes with the first part. The calls hold no state
// (skeleton_slot_color.c)
#ifndef REDDO_SKELETON_SLOT_COLOR_H
#define REDDO_SKELETON_SLOT_COLOR_H
#include "../../../includes/reddo/reddo2d/pose.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_key_put.h"
#include "skeleton_key_state.h"

// the channels of a color with its alpha, before those of its dark color
#define REDDO_SKELETON_SLOT_LIGHTS 4u
// the bits of the two parts of a color
#define REDDO_SKELETON_SLOT_COLOR_BIT (1u << REDDO_SKELETON_SLOT_COLOR)
#define REDDO_SKELETON_SLOT_ALPHA_BIT (1u << REDDO_SKELETON_SLOT_ALPHA)

typedef struct ReddoSkeletonSlotColorCfg ReddoSkeletonSlotColorCfg;

// 1 where a `slot` of the REDDO2D_SLOTS at `changed_read` has a change
int reddo_skeleton_slot_color_held(const ReddoSkeletonSlotColorCfg *args);
// The end of a put of keys. The bits at `keying` go out of `changed` where `written` is 1, and each of them empties
void reddo_skeleton_slot_color_keyed(const ReddoSkeletonSlotColorCfg *args);
// each change of `changes_read` whose part has a bit in `changed_read` put on its `slot` in `pose`
void reddo_skeleton_slot_color_posed(const ReddoSkeletonSlotColorCfg *args);
// The parts `parts` of the color `color`, 0xRRGGBBAA, and of the dark color `dark`, 0xRRGGBB, into the channels at
// `change`, from 0 to 1 each. The other channels stay
void reddo_skeleton_slot_color_put(const ReddoSkeletonSlotColorCfg *args);
// the bits of the parts in which the colors `color` and `other` differ
unsigned int reddo_skeleton_slot_color_parts(const ReddoSkeletonSlotColorCfg *args);
// the color `other` with the parts `parts` of the color `color`
unsigned int reddo_skeleton_slot_color_mixed(const ReddoSkeletonSlotColorCfg *args);
// The state of the key button of the part `part`, one of REDDO_SKELETON_EDITOR_KEY_*. `parts` has the changed parts.
// The frame on show has a key of both parts where `whole` is 1, and one of the part alone where `own` is 1. With
// `separate` at 0, the two parts have one button
unsigned int reddo_skeleton_slot_color_state(const ReddoSkeletonSlotColorCfg *args);

struct ReddoSkeletonSlotColorCfg
{
    unsigned int *changed;
    unsigned int *keying;
    const unsigned int *changed_read;
    const float (*changes_read)[REDDO_SKELETON_SLOT_CHANNELS];
    float *change;
    int written;
    Reddo2dPose *pose;
    unsigned int parts;
    unsigned int color;
    unsigned int other;
    unsigned int dark;
    unsigned int part;
    int separate;
    int whole;
    int own;
};

typedef struct
{
    int (*held)(const ReddoSkeletonSlotColorCfg *args);
    void (*keyed)(const ReddoSkeletonSlotColorCfg *args);
    void (*posed)(const ReddoSkeletonSlotColorCfg *args);
    void (*put)(const ReddoSkeletonSlotColorCfg *args);
    unsigned int (*parts)(const ReddoSkeletonSlotColorCfg *args);
    unsigned int (*mixed)(const ReddoSkeletonSlotColorCfg *args);
    unsigned int (*state)(const ReddoSkeletonSlotColorCfg *args);
} ReddoSkeletonSlotColorNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSlotColorNs, held, keyed, posed, put, parts, mixed, state);
EMBED_TABLE_STORAGE ReddoSkeletonSlotColorNs reddo_skeleton_slot_color EMBED_UNUSED = {
    .held = reddo_skeleton_slot_color_held,
    .keyed = reddo_skeleton_slot_color_keyed,
    .posed = reddo_skeleton_slot_color_posed,
    .put = reddo_skeleton_slot_color_put,
    .parts = reddo_skeleton_slot_color_parts,
    .mixed = reddo_skeleton_slot_color_mixed,
    .state = reddo_skeleton_slot_color_state,
};

#endif
