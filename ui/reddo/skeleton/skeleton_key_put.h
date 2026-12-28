// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_key_put.h: the keys of the changes of a pose put into the take of an animation. Each call reads the changes
// that its caller gives and holds no state (skeleton_key_put.c)
#ifndef REDDO_SKELETON_KEY_PUT_H
#define REDDO_SKELETON_KEY_PUT_H
#include "../../../includes/reddo/reddo2d/edit.h"
#include "../../../includes/reddo/reddo2d/pose.h"
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_take.h"

// the axis of the bone timeline `timeline_`: 0 for both, 1 for X and 2 for Y
#define REDDO_SKELETON_KEY_AXIS(timeline_) (((timeline_) == REDDO2D_TIMELINE_ROTATE) ? 0u : (((timeline_) - 1u) % 3u))
_Static_assert((REDDO_SKELETON_KEY_AXIS(REDDO2D_TIMELINE_TRANSLATE) == 0u) &&
                   (REDDO_SKELETON_KEY_AXIS(REDDO2D_TIMELINE_TRANSLATE_Y) == 2u) &&
                   (REDDO_SKELETON_KEY_AXIS(REDDO2D_TIMELINE_SCALE) == 0u) &&
                   (REDDO_SKELETON_KEY_AXIS(REDDO2D_TIMELINE_SHEAR_X) == 1u) &&
                   (REDDO_SKELETON_KEY_AXIS(REDDO2D_TIMELINE_SHEAR_Y) == 2u),
               "skeleton_key_put.h: the timelines of X and of Y follow the timeline of both");

// the two parts of the color of a `slot`, and the channels of a color with its alpha and its dark color
#define REDDO_SKELETON_SLOT_COLOR 0u
#define REDDO_SKELETON_SLOT_ALPHA 1u
#define REDDO_SKELETON_SLOT_PARTS 2u
#define REDDO_SKELETON_SLOT_CHANNELS 7u
// the values of a key of a sequence
#define REDDO_SKELETON_SEQUENCE_VALUES (REDDO2D_SEQUENCE_DELAY + 1u)
// the bytes of the string of an event at most
#define REDDO_SKELETON_EVENT_BYTES 256u
// the bytes of the text of a long field, with its end
#define REDDO_SKELETON_FIELD_LONG REDDO_SKELETON_EVENT_BYTES

// The values of an event: its numbers at REDDO2D_EVENT_INT to REDDO2D_EVENT_BALANCE, and its string with a 0 at its
// end. `whole` is 0 for a string past the room, which no edit takes
typedef struct
{
    double amounts[REDDO2D_EVENT_VALUES];
    char string[REDDO_SKELETON_EVENT_BYTES];
    int whole;
} ReddoSkeletonEventValues;

// an event with a change: its place, its values, and 1 where the next put of keys keys it
typedef struct
{
    unsigned int event;
    unsigned int keying;
    ReddoSkeletonEventValues values;
} ReddoSkeletonEventChange;

typedef struct ReddoSkeletonKeyPutCfg ReddoSkeletonKeyPutCfg;

// Each put gives a key to each change with a bit in `bits_read` or `keying`, at the frame `frame` and the part `part`
// after it. The keys go into the take `take` of the animation `animation` of `skeleton`. A put with a key sets `any` to
// 1. The answer is 1, or 0 where the take has no room.
//
// `skeleton` can have the keys of that frame alone. `whole` then has each key, with its animation `whole_animation`. It
// is EMBED_NULL where `skeleton` has them
//
// the local values of each bone in `pose`, on the timelines whose bits `timelines` holds for the bone
int reddo_skeleton_key_put_bones(const ReddoSkeletonKeyPutCfg *args);
// the vertices of each attachment, from the table `deforms` of skeleton_deform.h
int reddo_skeleton_key_put_deforms(const ReddoSkeletonKeyPutCfg *args);
// the attachment of each `slot`, from its place in `places_read`
int reddo_skeleton_key_put_attachments(const ReddoSkeletonKeyPutCfg *args);
// the code of Inherit of each bone, from its place in `places_read`
int reddo_skeleton_key_put_inherits(const ReddoSkeletonKeyPutCfg *args);
// The color of each `slot` in `pose`. `keying` holds the bits of its parts, and `faded` is not 0 where the keys of the
// `slot` hold its color and its alpha apart
int reddo_skeleton_key_put_colors(const ReddoSkeletonKeyPutCfg *args);
// the draw order at `places_read`, EMBED_NULL for no change of it. The next one keys the `count` slots at
// `places_read`, the slots of a folder in their order
int reddo_skeleton_key_put_order(const ReddoSkeletonKeyPutCfg *args);
int reddo_skeleton_key_put_folder(const ReddoSkeletonKeyPutCfg *args);
// each of the `count` changes of events at `events`
int reddo_skeleton_key_put_events(const ReddoSkeletonKeyPutCfg *args);
// the values of each constraint at `values_read`, on the timelines whose bits `keying` holds from REDDO2D_TIMELINE_MIX
int reddo_skeleton_key_put_constraints(const ReddoSkeletonKeyPutCfg *args);
// the sequence of each attachment, from its values at `sequences`
int reddo_skeleton_key_put_sequences(const ReddoSkeletonKeyPutCfg *args);

// The bits of the timelines that key the values `changed` of a bone. A tool with its bit in `apart` keys X alone, Y
// alone, or each of them, and another tool keys both as one
unsigned int reddo_skeleton_key_put_timelines(const ReddoSkeletonKeyPutCfg *args);
// the bits of the tools whose values are among the values `changed` of a bone
unsigned int reddo_skeleton_key_put_tools(const ReddoSkeletonKeyPutCfg *args);
// the bits of the values of a bone that the keys of the timelines `changed` hold
unsigned int reddo_skeleton_key_put_values(const ReddoSkeletonKeyPutCfg *args);
// The bits of the timelines of each bone added to `timelines`, from the keys of the animation with a line of the
// `count` sorted lines at `places_read`. A key of a `slot` or of a constraint adds nothing
void reddo_skeleton_key_put_lines(const ReddoSkeletonKeyPutCfg *args);
// The timeline of the keys of the part `changed` of the color of the `slot` `at`, with the parts apart where `apart` is
// not 0. The dark color goes with the color. An animation whose keys of the `slot` have no dark color keeps its
// timeline
unsigned int reddo_skeleton_key_put_color_timeline(const ReddoSkeletonKeyPutCfg *args);

struct ReddoSkeletonKeyPutCfg
{
    ReddoSkeletonTake *take;
    const Reddo2dSkeleton *skeleton;
    unsigned int animation;
    const Reddo2dSkeleton *whole;
    unsigned int whole_animation;
    unsigned int frame;
    unsigned int part;
    const Reddo2dPose *pose;
    unsigned int *any;
    unsigned int *timelines;
    const unsigned long long *bits_read;
    const unsigned int *keying;
    const unsigned int *places_read;
    const unsigned int *faded;
    const float *deforms;
    const ReddoSkeletonEventChange *events;
    unsigned int count;
    const float (*values_read)[REDDO2D_CONSTRAINT_VALUES];
    const double (*sequences)[REDDO_SKELETON_SEQUENCE_VALUES];
    unsigned int changed;
    unsigned int apart;
    unsigned int at;
};

typedef struct
{
    int (*bones)(const ReddoSkeletonKeyPutCfg *args);
    int (*deforms)(const ReddoSkeletonKeyPutCfg *args);
    int (*attachments)(const ReddoSkeletonKeyPutCfg *args);
    int (*inherits)(const ReddoSkeletonKeyPutCfg *args);
    int (*colors)(const ReddoSkeletonKeyPutCfg *args);
    int (*order)(const ReddoSkeletonKeyPutCfg *args);
    int (*folder)(const ReddoSkeletonKeyPutCfg *args);
    int (*events)(const ReddoSkeletonKeyPutCfg *args);
    int (*constraints)(const ReddoSkeletonKeyPutCfg *args);
    int (*sequences)(const ReddoSkeletonKeyPutCfg *args);
    unsigned int (*timelines)(const ReddoSkeletonKeyPutCfg *args);
    unsigned int (*tools)(const ReddoSkeletonKeyPutCfg *args);
    unsigned int (*values)(const ReddoSkeletonKeyPutCfg *args);
    void (*lines)(const ReddoSkeletonKeyPutCfg *args);
    unsigned int (*color_timeline)(const ReddoSkeletonKeyPutCfg *args);
} ReddoSkeletonKeyPutNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonKeyPutNs, bones, deforms, attachments, inherits, colors, order, folder, events,
                   constraints, sequences, timelines, tools, values, lines, color_timeline);
EMBED_TABLE_STORAGE ReddoSkeletonKeyPutNs reddo_skeleton_key_put EMBED_UNUSED = {
    .bones = reddo_skeleton_key_put_bones,
    .deforms = reddo_skeleton_key_put_deforms,
    .attachments = reddo_skeleton_key_put_attachments,
    .inherits = reddo_skeleton_key_put_inherits,
    .colors = reddo_skeleton_key_put_colors,
    .order = reddo_skeleton_key_put_order,
    .folder = reddo_skeleton_key_put_folder,
    .events = reddo_skeleton_key_put_events,
    .constraints = reddo_skeleton_key_put_constraints,
    .sequences = reddo_skeleton_key_put_sequences,
    .timelines = reddo_skeleton_key_put_timelines,
    .tools = reddo_skeleton_key_put_tools,
    .values = reddo_skeleton_key_put_values,
    .lines = reddo_skeleton_key_put_lines,
    .color_timeline = reddo_skeleton_key_put_color_timeline,
};

#endif
