// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// merge_internal.h: what the merge and the mix share. They read a skeleton from a text, and they walk the lines of that
// text (merge.c, merge_mix.c)
#ifndef REDDO2D_MERGE_INTERNAL_H
#define REDDO2D_MERGE_INTERNAL_H
#include "merge.h"
#include "skeleton.h"
#include "verba_scribo/verba_linea.h"

// a skeleton read from a text, with the cell of its tables
typedef struct
{
    void *cell;
    Reddo2dSkeleton skeleton;
} MergeRead;

// The walk of a text: its bytes, and the byte and the line, from 1, of the place that the walk is at
typedef struct
{
    Reddo2dMergeText text;
    unsigned int at;
    unsigned int line;
} MergeWalk;

// The skeleton of the text `text` read into `read`. The answer is that of the read, with its line in `line_out`
// (merge.c)
unsigned int merge_read(const Reddo2dMergeText *text, const CellOwner *owner, MergeRead *read, unsigned int *line_out);
// the cell of the skeleton `read` given back (merge.c)
void merge_read_ended(MergeRead *read, const CellOwner *owner);
// the walk at the start of the line `line`, which is not before its place, or at the end of the text (merge.c)
void merge_walked(MergeWalk *walk, unsigned int line);
// The lines of `text`, the text of `skeleton`, before its first animation onto `out`. A slider stays out, as it names
// an animation that the new text does not have. The animations then go into the whole text by their names (merge.c)
void merge_head_put(const Reddo2dSkeleton *skeleton, const char *text, unsigned int length, VerbaLinea *out);
// the place of the animation `name` in `skeleton`, and the count of its animations for none (merge.c)
unsigned int merge_found(const Reddo2dSkeleton *skeleton, const char *name);
// 1 where the names of the merge pick the animation `name` (merge.c)
int merge_picks(const Reddo2dMergeCfg *args, const char *name);
// The merge of a thing on the bone `onto` of `args`. The answer is that of the merge (merge_onto.c)
unsigned int merge_onto(const Reddo2dMergeCfg *args);

#endif
