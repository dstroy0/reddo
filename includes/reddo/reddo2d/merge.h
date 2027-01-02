// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// merge.h: the animations of one skeleton put into the text of another one, as the merge of the import of Spine 4.3
// (merge.c). A mix is an animation that plays other animations of its skeleton at one time (merge_mix.c)
#ifndef REDDO2D_MERGE_H
#define REDDO2D_MERGE_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"

// the text that a refusal belongs to: the one that takes the animations, or the one that gives them
#define REDDO2D_MERGE_INTO 0u
#define REDDO2D_MERGE_FROM 1u

// a text of a skeleton with its length
typedef struct
{
    const char *text;
    unsigned int length;
} Reddo2dMergeText;

// The counts of a merge. The first is that of the new animations. Then come those that take the place of one with the
// same name, and those that stay out as their name is there. `carried` counts the animations that went by what the
// bones do (carry.h). `lost` counts the keys with no such bone
typedef struct
{
    unsigned int added;
    unsigned int replaced;
    unsigned int kept;
    unsigned int carried;
    unsigned int lost;
} Reddo2dMergeCounts;

// the most animations that one mix plays
#define REDDO2D_MIX_PARTS 32u

// An animation that a mix plays: its name, and whether it adds its change to the pose under it. Then come the place of
// its step, and how many times it repeats, 0 and 1 for one time
typedef struct
{
    const char *name;
    unsigned int additive;
    unsigned int step;
    unsigned int repeats;
} Reddo2dMixPart;

typedef struct Reddo2dMergeCfg Reddo2dMergeCfg;

// The text `into` with the animations of the text `from`, onto the empty text `text_out`. Each new animation goes to
// the end in the order of `from`, as its own bytes. The names at `names_read` pick the animations, and with 0 `names`
// each of them goes. An animation whose name `into` has stays out. With `replaces` 1 it takes the place of that one.
//
// Where `into` does not have the bones of the animations by their names, they go by what the bones do (carry.h). Each
// of the two skeletons needs an `ik` constraint of two bones for that. With `limb`, one limb alone goes (carry.h)
//
// With `onto`, the name of a bone of `into`, the skeleton `from` is a thing that goes on that bone, as a sword in a
// hand (merge_onto.c). It has one bone, which becomes that bone, and it can have bars on it. Those stay out of `into`,
// and so does an animation with keys for them: a name of `names_read` for such a one is REDDO2D_RANGE. Its slots and
// its skins go too, where `into` has none of their names, and its skin `default` gets the name of `from`. A thing with
// other bones is REDDO2D_RANGE, and a bone that `into` does not have is REDDO2D_NAME_UNKNOWN.
//
// The call reads the new text whole. The answer is REDDO2D_READ, or a refusal of a read. `refused_out` gets
// REDDO2D_MERGE_* for its text, and `line_out` its line there, 0 for none. An animation that names a bone that `into`
// does not have is such a refusal. A name of `names_read` that `from` does not have is REDDO2D_NAME_UNKNOWN with no
// line
unsigned int reddo2d_merge_animations(const Reddo2dMergeCfg *args);
// Clean Up of each animation of the text `into`, onto the empty text `text_out`, as the word of Spine that cleans a
// project. The count of the keys that go is in `cleaned_out`, and where it is 0, no text goes out. The call reads the
// new text whole. The answer is REDDO2D_READ, or a refusal with its line in `line_out`, 0 for none
unsigned int reddo2d_merge_cleaned(const Reddo2dMergeCfg *args);
// The text `into` with the animation `name`, onto the empty text `text_out`. That animation plays the `parts` parts of
// `parts_read` in `steps` steps, one step after the other. The parts of a step play at one time, and each one goes over
// those before it. An additive part adds the change of its keys from the setup pose, and so does an animation with
// `additive`.
//
// A step lasts as `seconds_read` has it, or as long as its longest part with its repeats for 0. EMBED_NULL is 0 for
// each step. A shorter part goes round. A part that ends in another place of the room goes on from there at each turn.
// Its move stays to the end of the mix. Over `blend` seconds, a step takes the place of the one before it.
//
// A part can be a mix too, and it then gives each part of its own. Each play of an animation is a slider constraint
// with a mix of 0, and the keys of the new animation turn it on. A slider of the skeleton that does the same work in
// the right order takes it, and another one gets a new slider.
//
// With `replaces` 1, the new animation takes the place of one with its name. A slider that the old one alone moved goes
// out with it. The call reads the new text whole. The answer is REDDO2D_READ, or a refusal with its line in `line_out`,
// 0 for none:
// - REDDO2D_NAME_UNKNOWN for a part that the skeleton does not have. Its place in `parts_read` is in `refused_out`.
// - REDDO2D_TWICE for a name that the skeleton has.
// - REDDO2D_RANGE for no part, for a step with no part, or for one of many steps with no time. It is also for a part
//   that is the mix itself, or that moves a slider and another thing.
// - REDDO2D_TABLE_FULL for more constraints than a skeleton can have
unsigned int reddo2d_merge_mixed(const Reddo2dMergeCfg *args);
// The text `into` with its `names` animations at `names_read` turned to each of the `yaws` yaws at `yaws_read` and down
// by `pitch` degrees, onto the empty text `text_out` (turn.h). Each animation goes for 0 names, but for one that is a
// turn itself. The limbs at `holds_read` keep their place of the pose `hold`. A new animation whose name is there takes
// the place of the old one. The counts go into `counts_out`. The answer is that of the turn, or a refusal of a read
// with its line in `line_out`
unsigned int reddo2d_merge_turned(const Reddo2dMergeCfg *args);

struct Reddo2dMergeCfg
{
    Reddo2dMergeText into;
    Reddo2dMergeText from;
    const char *const *names_read;
    unsigned int names;
    const char *limb;
    const char *onto;
    int replaces;
    PlatformText *text_out;
    Reddo2dMergeCounts *counts_out;
    unsigned int *refused_out;
    unsigned int *line_out;
    unsigned int *cleaned_out;
    const char *name;
    const Reddo2dMixPart *parts_read;
    unsigned int parts;
    unsigned int steps;
    const double *seconds_read;
    double blend;
    const double *yaws_read;
    unsigned int yaws;
    double pitch;
    const char *hold;
    const char *const *holds_read;
    unsigned int holds;
    double sway;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*animations)(const Reddo2dMergeCfg *args);
    unsigned int (*cleaned)(const Reddo2dMergeCfg *args);
    unsigned int (*mixed)(const Reddo2dMergeCfg *args);
    unsigned int (*turned)(const Reddo2dMergeCfg *args);
} Reddo2dMergeNs;
EMBED_TABLE_LAYOUT(Reddo2dMergeNs, animations, cleaned, mixed, turned);
EMBED_TABLE_STORAGE Reddo2dMergeNs reddo2d_merge EMBED_UNUSED = {
    .animations = reddo2d_merge_animations,
    .cleaned = reddo2d_merge_cleaned,
    .mixed = reddo2d_merge_mixed,
    .turned = reddo2d_merge_turned,
};

#endif
