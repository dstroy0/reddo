// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_change.h: the changes of the setup of a skeleton. Each call is a use of a skeleton (skeleton_run.h). It
// takes one of the records here as its context, and it makes the run of that record. A record whose run has the line 0
// changes nothing. The calls hold no state (skeleton_change.c)
#ifndef REDDO_SKELETON_CHANGE_H
#define REDDO_SKELETON_CHANGE_H
#include "../../../includes/reddo/reddo2d/edit.h"
#include "skeleton_run.h"

// A new attachment: its run, its type, and the `slot` or the bone that it goes to. A new linked mesh has the line of
// its mesh in place of them
typedef struct
{
    ReddoSkeletonRun run;
    unsigned int type;
    unsigned int slot;
    unsigned int bone;
    unsigned int line;
} ReddoSkeletonChangeAttachment;

// A change of some bones: the line from 1 of the statement that keeps the cursor, and the count of the bones. Then come
// the place of each bone in the table, its values at the press and its new values. The bits of the values that change
// follow. Then come the changes of attachments with their count. Last comes the bone that each `slot` has at the press,
// EMBED_NULL where each one keeps its bone
typedef struct
{
    unsigned int line;
    unsigned int count;
    unsigned int bones[REDDO2D_BONES];
    Reddo2dPoseValues from[REDDO2D_BONES];
    Reddo2dPoseValues values[REDDO2D_BONES];
    unsigned int changed[REDDO2D_BONES];
    unsigned int items;
    Reddo2dEditItem item[REDDO2D_SLOTS];
    const unsigned int *rode;
} ReddoSkeletonBonesSet;

// the statements of the bones of `set`, as one run
typedef struct
{
    ReddoSkeletonRun run;
    const ReddoSkeletonBonesSet *set;
} ReddoSkeletonChangeBones;

// A new order of the constraints: its run, the constraint that moves, and the one that it goes before. The last one is
// REDDO2D_NONE for the end of the list. Both are REDDO2D_NONE for Reset. `folder` is then the path of the folder that
// Reset takes, with its last slash, and EMBED_NULL for each constraint
typedef struct
{
    ReddoSkeletonRun run;
    unsigned int moved;
    unsigned int before;
    const char *folder;
} ReddoSkeletonChangeOrder;

// An edit of the `count` sorted nodes at `nodes` of the kinds that take it. The node of the lead row of the selection
// is `lead`
typedef struct
{
    ReddoSkeletonRun run;
    const unsigned int *nodes;
    unsigned int count;
    unsigned int lead;
} ReddoSkeletonChangeNodes;

// the text at the Timeline FPS `fps`
typedef struct
{
    ReddoSkeletonRun run;
    double fps;
} ReddoSkeletonChangeRate;

// A new block of statements: its run, the `slot` of a placeholder, and the call of the edits that writes the block
typedef struct
{
    ReddoSkeletonRun run;
    unsigned int slot;
    int (*block_made)(const Reddo2dEditCfg *);
    // the audio file of a new event, EMBED_NULL for none
    const char *word;
} ReddoSkeletonChangeBlock;

// Region attachments for `count` images: the run, the names of the images, and the place of them. That is a `slot`, or
// a bone where `slot` is REDDO2D_NONE. A region at `attachment` gives its transform. With `pose_read`, an image of a
// bone takes the place `x`, `y` in the world
typedef struct
{
    ReddoSkeletonRun run;
    const char *const *words;
    unsigned int count;
    unsigned int slot;
    unsigned int bone;
    unsigned int attachment;
    const Reddo2dPose *pose_read;
    float x;
    float y;
} ReddoSkeletonChangeImages;

// A change of the statement `key_word` of the head, `images` or `audio`, which takes the name `word`. `moves` is then
// the count of the lines that the text gains: 1, 0 or -1
typedef struct
{
    ReddoSkeletonRun run;
    const char *key_word;
    const char *word;
    int moves;
} ReddoSkeletonChangeHead;

// a turn of Tint Black: its run, the `slot`, and 1 to turn it on
typedef struct
{
    ReddoSkeletonRun run;
    unsigned int slot;
    unsigned int tint;
} ReddoSkeletonChangeTint;

// A change of the statement of a `slot` in setup mode: the run of the text that it changes, and the `slot`. Then comes
// the attachment to show, REDDO2D_NONE for none. Where `key_word` is not EMBED_NULL, that key takes the value `word` in
// place of the attachment, and EMBED_NULL takes the key out. `line` is the line of another statement that takes the
// key, 0 for that of the `slot`
typedef struct
{
    ReddoSkeletonRun run;
    unsigned int slot;
    unsigned int attachment;
    const char *key_word;
    const char *word;
    unsigned int line;
} ReddoSkeletonChangeWord;

// A step of the picked bones in the order that they draw in: its run, the lead bone, and 1 for a step down. Then come
// the bits of the bones, which take their new places
typedef struct
{
    ReddoSkeletonRun run;
    unsigned int bone;
    unsigned int down;
    unsigned long long picks[REDDO2D_BONES / 64u];
} ReddoSkeletonChangeSteps;

// the change of a ReddoSkeletonChangeAttachment
void reddo_skeleton_change_attachment(const Reddo2dSkeleton *skeleton, void *context);
// the change of a ReddoSkeletonChangeBones
void reddo_skeleton_change_bones(const Reddo2dSkeleton *skeleton, void *context);
// the change of a ReddoSkeletonChangeOrder
void reddo_skeleton_change_order(const Reddo2dSkeleton *skeleton, void *context);
// Clean Up of a ReddoSkeletonChangeNodes: each key that changes no pose goes (dopesheet_clean.c)
void reddo_skeleton_change_cleaned(const Reddo2dSkeleton *skeleton, void *context);
// the keys of the frame of the slider constraint of a ReddoSkeletonChangeNodes deleted (edit_tree_delete.c)
void reddo_skeleton_change_unframed(const Reddo2dSkeleton *skeleton, void *context);
// `Layered` of a ReddoSkeletonChangeNodes: each animation takes the state that the lead one goes to
void reddo_skeleton_change_layered(const Reddo2dSkeleton *skeleton, void *context);
// `Export` of a ReddoSkeletonChangeNodes: each skin, attachment and animation takes the state that the lead one goes to
void reddo_skeleton_change_exported(const Reddo2dSkeleton *skeleton, void *context);
// the change of a ReddoSkeletonChangeRate
void reddo_skeleton_change_rate(const Reddo2dSkeleton *skeleton, void *context);
// The change of a ReddoSkeletonChangeBlock. A place past the last line is the end of the text. A text with no line
// break at its end takes one before the block
void reddo_skeleton_change_block(const Reddo2dSkeleton *skeleton, void *context);
// the change of a ReddoSkeletonChangeImages
void reddo_skeleton_change_images(const Reddo2dSkeleton *skeleton, void *context);
// the change of a ReddoSkeletonChangeHead
void reddo_skeleton_change_head(const Reddo2dSkeleton *skeleton, void *context);
// the change of a ReddoSkeletonChangeTint: the statement of the `slot` and its color keys in each animation
void reddo_skeleton_change_tint(const Reddo2dSkeleton *skeleton, void *context);
// the change of a ReddoSkeletonChangeWord
void reddo_skeleton_change_word(const Reddo2dSkeleton *skeleton, void *context);

// One key in the statement of each picked bone, `slot` or attachment. First come the run, and the count of the bones,
// of the slots or of the attachments at the last read. Then come the word of the key, the bits of the picked ones, and
// the word of each value, EMBED_NULL for the default. Last comes the line that the cursor takes, 0 for the first line
// that changes
typedef struct
{
    ReddoSkeletonRun run;
    unsigned int count;
    const char *key_word;
    unsigned long long picks[REDDO2D_ATTACHMENTS / 64u];
    const char *words[REDDO2D_ATTACHMENTS];
    unsigned int line;
} ReddoSkeletonChangeKeys;
_Static_assert(REDDO2D_SLOTS <= REDDO2D_BONES, "skeleton_change.h: the picks and the words have room for each slot");

// A new draw order of the setup pose. First come its run and the count of the slots at the last read. Then come the
// order, and the line that the cursor takes
typedef struct
{
    ReddoSkeletonRun run;
    unsigned int slots;
    const unsigned int *order;
    unsigned int line;
} ReddoSkeletonChangeDrawn;

// the bytes of a statement of a bone that a drag writes at most
#define REDDO_SKELETON_LINE_BYTES 1024u

// New values in the statement of a bone or of a region. First come the values, the bits of those that change, and the
// line of the statement from 0. Then come the new line with its length, and the UTF-16 units of the line that it
// replaces. Last comes 1 where the line changes
typedef struct
{
    const Reddo2dPoseValues *values;
    unsigned int changed;
    unsigned long long line;
    char put[REDDO_SKELETON_LINE_BYTES];
    unsigned long long length;
    unsigned long long units;
    int differs;
} ReddoSkeletonChangeLine;

// the change of a ReddoSkeletonChangeKeys on the bones. A text with another count of bones takes no change
void reddo_skeleton_change_boned(const Reddo2dSkeleton *skeleton, void *context);
// the change of a ReddoSkeletonChangeKeys on the slots. A text with another count of slots takes no change
void reddo_skeleton_change_slotted(const Reddo2dSkeleton *skeleton, void *context);
void reddo_skeleton_change_attached(const Reddo2dSkeleton *skeleton, void *context);
// The change of a ReddoSkeletonChangeDrawn: the `slot` statements and the keys of the draw order
void reddo_skeleton_change_drawn(const Reddo2dSkeleton *skeleton, void *context);
// The new line of a ReddoSkeletonChangeLine, the context of `args`, from the text of `args`. The caller puts it into
// the view after the walk of the text
void reddo_skeleton_change_stated(const EachTextLengthCfg *args);
// the change of a ReddoSkeletonChangeSteps
void reddo_skeleton_change_stepped(const Reddo2dSkeleton *skeleton, void *context);

typedef struct
{
    void (*attachment)(const Reddo2dSkeleton *skeleton, void *context);
    void (*bones)(const Reddo2dSkeleton *skeleton, void *context);
    void (*order)(const Reddo2dSkeleton *skeleton, void *context);
    void (*cleaned)(const Reddo2dSkeleton *skeleton, void *context);
    void (*unframed)(const Reddo2dSkeleton *skeleton, void *context);
    void (*layered)(const Reddo2dSkeleton *skeleton, void *context);
    void (*exported)(const Reddo2dSkeleton *skeleton, void *context);
    void (*rate)(const Reddo2dSkeleton *skeleton, void *context);
    void (*block)(const Reddo2dSkeleton *skeleton, void *context);
    void (*tint)(const Reddo2dSkeleton *skeleton, void *context);
    void (*word)(const Reddo2dSkeleton *skeleton, void *context);
    void (*boned)(const Reddo2dSkeleton *skeleton, void *context);
    void (*slotted)(const Reddo2dSkeleton *skeleton, void *context);
    void (*attached)(const Reddo2dSkeleton *skeleton, void *context);
    void (*drawn)(const Reddo2dSkeleton *skeleton, void *context);
    void (*stated)(const EachTextLengthCfg *args);
    void (*head)(const Reddo2dSkeleton *skeleton, void *context);
    void (*images)(const Reddo2dSkeleton *skeleton, void *context);
    void (*stepped)(const Reddo2dSkeleton *skeleton, void *context);
} ReddoSkeletonChangeNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonChangeNs, attachment, bones, order, cleaned, unframed, layered, exported, rate, block,
                   tint, word, boned, slotted, attached, drawn, stated, head, images, stepped);
EMBED_TABLE_STORAGE ReddoSkeletonChangeNs reddo_skeleton_change EMBED_UNUSED = {
    .attachment = reddo_skeleton_change_attachment,
    .bones = reddo_skeleton_change_bones,
    .order = reddo_skeleton_change_order,
    .cleaned = reddo_skeleton_change_cleaned,
    .unframed = reddo_skeleton_change_unframed,
    .layered = reddo_skeleton_change_layered,
    .exported = reddo_skeleton_change_exported,
    .rate = reddo_skeleton_change_rate,
    .block = reddo_skeleton_change_block,
    .tint = reddo_skeleton_change_tint,
    .word = reddo_skeleton_change_word,
    .boned = reddo_skeleton_change_boned,
    .slotted = reddo_skeleton_change_slotted,
    .attached = reddo_skeleton_change_attached,
    .drawn = reddo_skeleton_change_drawn,
    .stated = reddo_skeleton_change_stated,
    .head = reddo_skeleton_change_head,
    .images = reddo_skeleton_change_images,
    .stepped = reddo_skeleton_change_stepped,
};

#endif
