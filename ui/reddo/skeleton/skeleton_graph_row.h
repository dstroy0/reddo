// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_graph_row.h: the names and the dots of the rows of the Graph, as in Spine. A property has one name and one
// dot, and each of its curves follows the first one with no name of its own. The calls hold no state
// (skeleton_graph_row.c)
#ifndef REDDO_SKELETON_GRAPH_ROW_H
#define REDDO_SKELETON_GRAPH_ROW_H
#include "skeleton_curves.h"

typedef struct ReddoSkeletonGraphRowCfg ReddoSkeletonGraphRowCfg;

// The row with a name that stands `steps` names after the row `at`, or before it where `steps` is negative. With 0
// steps, a curve with no name gives the row of its name. The answer is `count` past the last name, and 0 before the
// first one
unsigned int reddo_skeleton_graph_row_stepped(const ReddoSkeletonGraphRowCfg *args);
// 1 where the row `at` keeps a dot of its own: a row of a property, of an event or of the draw order. Else 0, as the
// dot of the overview and the dot of a bone show those of their rows
int reddo_skeleton_graph_row_dotted(const ReddoSkeletonGraphRowCfg *args);
// The row after the last row that the dot of the row `at` sets. The dot of the overview sets each row, the dot of a
// bone its properties, and the dot of a property its curves
unsigned int reddo_skeleton_graph_row_reached(const ReddoSkeletonGraphRowCfg *args);
// 1 where each dot that the row `at` sets is on, and each other dot is off
int reddo_skeleton_graph_row_alone(const ReddoSkeletonGraphRowCfg *args);

struct ReddoSkeletonGraphRowCfg
{
    const ReddoSkeletonGraphRow *rows;
    unsigned int count;
    unsigned int at;
    long long steps;
};

typedef struct
{
    unsigned int (*stepped)(const ReddoSkeletonGraphRowCfg *args);
    int (*dotted)(const ReddoSkeletonGraphRowCfg *args);
    unsigned int (*reached)(const ReddoSkeletonGraphRowCfg *args);
    int (*alone)(const ReddoSkeletonGraphRowCfg *args);
} ReddoSkeletonGraphRowNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonGraphRowNs, stepped, dotted, reached, alone);
EMBED_TABLE_STORAGE ReddoSkeletonGraphRowNs reddo_skeleton_graph_row EMBED_UNUSED = {
    .stepped = reddo_skeleton_graph_row_stepped,
    .dotted = reddo_skeleton_graph_row_dotted,
    .reached = reddo_skeleton_graph_row_reached,
    .alone = reddo_skeleton_graph_row_alone,
};

#endif
