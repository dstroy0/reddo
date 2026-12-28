// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_tree_search.h: the text search of the tree, as Spine has it. The text matches a part of a name without case.
// `*` in it is any characters and `?` is any one character. `\` before one of them, before `/` or before itself takes
// the character itself. A text with `/` at both ends is a regular expression. A group and a row of Draw Order never
// match.
//
// Each call reads what its caller gives and holds no state (skeleton_tree_search.c)
#ifndef REDDO_SKELETON_TREE_SEARCH_H
#define REDDO_SKELETON_TREE_SEARCH_H
#include "platform/platform_pool.h"
#include "skeleton_tree_row.h"

typedef struct ReddoSkeletonTreeSearchCfg ReddoSkeletonTreeSearchCfg;

// the bytes of the text of a search at most, with its end
#define REDDO_SKELETON_SEARCH_BYTES 256u

// 1 for each of the `rows` rows at `rows_read` that the `length` bytes at `text` match, and else 0, into `matched_out`.
// No text matches no row. 1, or 0 where the text is no regular expression or passes REDDO_SKELETON_SEARCH_BYTES. Its
// cell comes from `owner`, and a pool with no room gives no match
int reddo_skeleton_tree_search_matched(const ReddoSkeletonTreeSearchCfg *args);
// the wildcards of the `length` bytes at `text`, and each other character of it, put on `line_out` as a regular
// expression
void reddo_skeleton_tree_search_wild(const ReddoSkeletonTreeSearchCfg *args);
// The next row with a match after the row `at`, or the one before it where `forward` is 0. The step goes round the
// tree and passes the rows that a filter leaves out. An `at` past the rows begins at an end of the tree. REDDO2D_NONE
// for no such row
unsigned int reddo_skeleton_tree_search_stepped(const ReddoSkeletonTreeSearchCfg *args);

struct ReddoSkeletonTreeSearchCfg
{
    const ReddoSkeletonTreeRow *rows_read;
    unsigned int rows;
    const char *text;
    unsigned long long length;
    unsigned int at;
    int forward;
    unsigned int *matched_out;
    VerbaLinea *line_out;
    const CellOwner *owner;
};

typedef struct
{
    int (*matched)(const ReddoSkeletonTreeSearchCfg *args);
    unsigned int (*stepped)(const ReddoSkeletonTreeSearchCfg *args);
    void (*wild)(const ReddoSkeletonTreeSearchCfg *args);
} ReddoSkeletonTreeSearchNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTreeSearchNs, matched, stepped, wild);
EMBED_TABLE_STORAGE ReddoSkeletonTreeSearchNs reddo_skeleton_tree_search EMBED_UNUSED = {
    .matched = reddo_skeleton_tree_search_matched,
    .stepped = reddo_skeleton_tree_search_stepped,
    .wild = reddo_skeleton_tree_search_wild,
};

#endif
