// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_sequence.h: the sequence of an attachment in the properties: what they show, and the change that a press or
// a typed number gives. The calls hold no state (skeleton_sequence.c)
#ifndef REDDO_SKELETON_SEQUENCE_H
#define REDDO_SKELETON_SEQUENCE_H
#include "../../../includes/reddo/reddo2d/reddo2d.h"
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_constraint_rule.h"
#include "skeleton_key_put.h"
#include "skeleton_run.h"

// The rows: the check, and the range beside it. In animate mode the modes that go on come next, those that go in
// reverse, FPS, and Frame beside it. In setup mode Frame comes after the range. Last is the path of the image, in setup
// mode alone, which the attachment has with no sequence too
#define REDDO_SKELETON_SEQUENCE_CHECK 0u
#define REDDO_SKELETON_SEQUENCE_RANGE 1u
#define REDDO_SKELETON_SEQUENCE_MODES 2u
#define REDDO_SKELETON_SEQUENCE_REVERSES 3u
#define REDDO_SKELETON_SEQUENCE_FPS 4u
#define REDDO_SKELETON_SEQUENCE_FRAME 5u
#define REDDO_SKELETON_SEQUENCE_PATH 6u
#define REDDO_SKELETON_SEQUENCE_ROWS 7u

// The read of the selected attachment: whether it can take a sequence, its line and its path, and its sequence. Then
// comes the attachment that its keys name, REDDO2D_NONE where it takes none. A linked mesh with Timelines takes the
// keys of its parent. Last come the values of a key at the frame on show, whether that frame has a key, and the FPS of
// the skeleton
typedef struct
{
    unsigned int row_line;
    int found;
    char path[REDDO2D_CHAIN_BYTES];
    Reddo2dSequence sequence;
    unsigned int keyer;
    double amounts[REDDO_SKELETON_SEQUENCE_VALUES];
    int keyed;
    double fps;
} ReddoSkeletonSequenceRead;

// A new sequence for the attachment at the line `line`: the run of the text that it changes, and the sequence. `path`
// is its new path, EMBED_NULL where it keeps its path. `finds` is 1 where the art in `folder` gives the sequence
typedef struct
{
    ReddoSkeletonRun run;
    unsigned int line;
    Reddo2dSequence sequence;
    const char *path;
    int finds;
    const char *folder;
    char found[REDDO2D_CHAIN_BYTES];
} ReddoSkeletonSequenceWrite;

typedef struct ReddoSkeletonSequenceCfg ReddoSkeletonSequenceCfg;

// the count of the images of `attachment`, 0 for an attachment with no sequence
unsigned int reddo_skeleton_sequence_images(const ReddoSkeletonSequenceCfg *args);
// The attachment of `skeleton` at the line of the read into `read_out`, with the values of its key in the animation
// `animation` at the place `place`. That place is `frames` frames. An attachment whose bit is on in `changed_read` has
// the values of `changes_read`
void reddo_skeleton_sequence_read(const ReddoSkeletonSequenceCfg *args);
// The rows that the properties of `read` show into `rows_out`, in setup mode or where `animates` is 1. The answer is
// their count
unsigned int reddo_skeleton_sequence_rows(const ReddoSkeletonSequenceCfg *args);
// the text of the row `row` of `read` into the REDDO_SKELETON_FIELD_BYTES bytes at `text_out`
void reddo_skeleton_sequence_text(const ReddoSkeletonSequenceCfg *args);
// the FPS of the key of `read`. A key with no seconds takes the FPS of the skeleton
double reddo_skeleton_sequence_fps(const ReddoSkeletonSequenceCfg *args);
// the number of the row `row` of `read` on show, FPS or Frame
double reddo_skeleton_sequence_number(const ReddoSkeletonSequenceCfg *args);
// the number `number` inside the bounds of the row `row` of `read`. A frame is a whole one
double reddo_skeleton_sequence_ended(const ReddoSkeletonSequenceCfg *args);
// The range at the `length` bytes of `text`, two numbers with a `-` between them, as the sequence of `read` into
// `sequence_out`. One number alone is a range of one image. A first number with a 0 before it gives the least digits. 1
// where the range is another one
int reddo_skeleton_sequence_ranged(const ReddoSkeletonSequenceCfg *args);
// The path of the attachment of `read` with the number of its setup frame, into the REDDO2D_CHAIN_BYTES bytes at
// `text_out`. 1, or 0 where it has no room
int reddo_skeleton_sequence_path(const ReddoSkeletonSequenceCfg *args);
// The values of the key of `read` into `amounts_out`, with `number` for the value `row`. A mode that plays takes the
// seconds of the FPS on show
void reddo_skeleton_sequence_amounts(const ReddoSkeletonSequenceCfg *args);
// the run of a ReddoSkeletonSequenceWrite on `skeleton`, for skeleton_run.h
void reddo_skeleton_sequence_made(const Reddo2dSkeleton *skeleton, void *context);

// The changes of the attachments in the pose `pose`: each `slot` that shows one of `changed_read` takes the image of
// its amounts in `changes_read`
void reddo_skeleton_sequence_posed(const ReddoSkeletonSequenceCfg *args);

// 1 where the row `row` takes no change now. The check and the range belong to setup mode, and the other rows need
// setup mode or an animation with `keys` at 1
int reddo_skeleton_sequence_locked(const ReddoSkeletonSequenceCfg *args);
// the mode of the word `word` of the row `row`, one of REDDO2D_SEQUENCE_*, or REDDO2D_NONE for no such word
unsigned int reddo_skeleton_sequence_moded(const ReddoSkeletonSequenceCfg *args);
// The `count` rows at `rows_read` with their texts at `texts_read`, as the properties of a constraint show them, into
// `shown_out`. The attachments with a change have their bits in `changed_read`
void reddo_skeleton_sequence_shown(const ReddoSkeletonSequenceCfg *args);

struct ReddoSkeletonSequenceCfg
{
    const Reddo2dSkeleton *skeleton;
    const Reddo2dAttachment *attachment;
    const ReddoSkeletonSequenceRead *read;
    unsigned int animation;
    unsigned int place;
    float frames;
    const unsigned long long *changed_read;
    const double (*changes_read)[REDDO_SKELETON_SEQUENCE_VALUES];
    int animates;
    unsigned int row;
    double number;
    const char *text;
    unsigned long long length;
    ReddoSkeletonSequenceRead *read_out;
    unsigned int *rows_out;
    char *text_out;
    double *amounts_out;
    Reddo2dSequence *sequence_out;
    Reddo2dPose *pose;
    int setup;
    int keys;
    unsigned int word;
    const unsigned int *rows_read;
    const char (*texts_read)[REDDO_SKELETON_FIELD_BYTES];
    unsigned int count;
    ReddoSkeletonConstraintShown *shown_out;
};

typedef struct
{
    unsigned int (*images)(const ReddoSkeletonSequenceCfg *args);
    void (*read)(const ReddoSkeletonSequenceCfg *args);
    unsigned int (*rows)(const ReddoSkeletonSequenceCfg *args);
    void (*text)(const ReddoSkeletonSequenceCfg *args);
    double (*fps)(const ReddoSkeletonSequenceCfg *args);
    double (*number)(const ReddoSkeletonSequenceCfg *args);
    double (*ended)(const ReddoSkeletonSequenceCfg *args);
    int (*ranged)(const ReddoSkeletonSequenceCfg *args);
    int (*path)(const ReddoSkeletonSequenceCfg *args);
    void (*amounts)(const ReddoSkeletonSequenceCfg *args);
    void (*posed)(const ReddoSkeletonSequenceCfg *args);
    int (*locked)(const ReddoSkeletonSequenceCfg *args);
    unsigned int (*moded)(const ReddoSkeletonSequenceCfg *args);
    void (*shown)(const ReddoSkeletonSequenceCfg *args);
} ReddoSkeletonSequenceNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSequenceNs, images, read, rows, text, fps, number, ended, ranged, path, amounts, posed,
                   locked, moded, shown);
EMBED_TABLE_STORAGE ReddoSkeletonSequenceNs reddo_skeleton_sequence EMBED_UNUSED = {
    .images = reddo_skeleton_sequence_images,
    .read = reddo_skeleton_sequence_read,
    .rows = reddo_skeleton_sequence_rows,
    .text = reddo_skeleton_sequence_text,
    .fps = reddo_skeleton_sequence_fps,
    .number = reddo_skeleton_sequence_number,
    .ended = reddo_skeleton_sequence_ended,
    .ranged = reddo_skeleton_sequence_ranged,
    .path = reddo_skeleton_sequence_path,
    .amounts = reddo_skeleton_sequence_amounts,
    .posed = reddo_skeleton_sequence_posed,
    .locked = reddo_skeleton_sequence_locked,
    .moded = reddo_skeleton_sequence_moded,
    .shown = reddo_skeleton_sequence_shown,
};

#endif
