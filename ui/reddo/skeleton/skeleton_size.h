// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_size.h: the settings of the skeleton editor that are numbers, as Spine names them. Each has its range and
// the value that it starts with. Preferences sets them, and the views take them (skeleton_size.c)
#ifndef REDDO_SKELETON_SIZE_H
#define REDDO_SKELETON_SIZE_H
#include "base/callback_cfg/callback_cfg.h"

// The settings, the first two in unscaled pixels. The first is the height of a row of the Dopesheet and of the Graph.
// The second is the way that a depth of the tree steps in. The third is the size of the bones in the viewport, in
// percent.
//
// The fourth is the size of the checkers of the viewport. The fifth is Smoothing, a step of raster_smooth.h. The sixth
// is Automatic backup, the minutes between two backups (reddo_backup.h), 0 for off. The seventh is Default timeline
// FPS, the frames a second of a new skeleton. The eighth is Editor frame rate, the frames a second that reddo draws at
// most, 0 for each refresh of the display.
//
// The five after it are choices. Toolbar position is the place of the main toolbar in its row, left, center or right.
// Toolbar text labels are automatic, shown or hidden. Default curve is the curve of a new key: linear, stepped, bezier,
// or the one that the curve buttons of the Graph gave last.
//
// Sync mode is the view that the other one follows while Sync is on. Only pinned skins, 0 or 1, is the part of Show all
// skin attachments that leaves the other skins out. Breadcrumbs is the most parents of the selection that the viewport
// shows, 0 for no breadcrumbs. The last is Fewer ticks, 0 or 1, for the rulers of the timeline (skeleton_ticks.h). Then
// the count of the settings
#define REDDO_SKELETON_SIZE_ROW 0u
#define REDDO_SKELETON_SIZE_INDENT 1u
#define REDDO_SKELETON_SIZE_BONE 2u
#define REDDO_SKELETON_SIZE_CHECKERS 3u
#define REDDO_SKELETON_SIZE_SMOOTHING 4u
#define REDDO_SKELETON_SIZE_BACKUP 5u
#define REDDO_SKELETON_SIZE_FPS 6u
#define REDDO_SKELETON_SIZE_RATE 7u
#define REDDO_SKELETON_SIZE_TOOLBAR 8u
#define REDDO_SKELETON_SIZE_LABELS 9u
#define REDDO_SKELETON_SIZE_CURVE 10u
#define REDDO_SKELETON_SIZE_SYNC 11u
#define REDDO_SKELETON_SIZE_PINNED 12u
#define REDDO_SKELETON_SIZE_CRUMBS 13u
#define REDDO_SKELETON_SIZE_TICKS 14u
#define REDDO_SKELETON_SIZE_ANIMATE_BAR 15u
#define REDDO_SKELETON_SIZES 16u
// the most parents that the breadcrumbs of the viewport show
#define REDDO_SKELETON_CRUMBS 32u

// the words of Sync mode: the Dopesheet follows the curves of the Graph, or the Graph the keys of the Dopesheet
#define REDDO_SKELETON_SYNC_GRAPH 0u
#define REDDO_SKELETON_SYNC_SHEET 1u

// the word of Default curve after those of REDDO2D_CURVE_*: the curve that a button gave last
#define REDDO_SKELETON_CURVE_LAST 3u

// the words of the text labels of the main toolbar: hidden where the toolbar does not fit with them, shown, or hidden
#define REDDO_SKELETON_LABELS_AUTOMATIC 0u
#define REDDO_SKELETON_LABELS_SHOWN 1u
#define REDDO_SKELETON_LABELS_HIDDEN 2u

// the least and the greatest value of a setting, and the value that it starts with
typedef struct
{
    unsigned int least;
    unsigned int most;
    unsigned int first;
} ReddoSkeletonSizeRange;

typedef struct
{
    unsigned int at;
    unsigned int value;
} ReddoSkeletonSizeCfg;

// the value of the setting `at` now, 0 past the last setting
unsigned int reddo_skeleton_size_value(const ReddoSkeletonSizeCfg *args);
// the setting `at` set to `value`, or to the end of its range that `value` is past
void reddo_skeleton_size_put(const ReddoSkeletonSizeCfg *args);
// the range of the setting `at`, all 0 past the last setting
ReddoSkeletonSizeRange reddo_skeleton_size_range(const ReddoSkeletonSizeCfg *args);

typedef struct
{
    unsigned int (*value)(const ReddoSkeletonSizeCfg *args);
    void (*put)(const ReddoSkeletonSizeCfg *args);
    ReddoSkeletonSizeRange (*range)(const ReddoSkeletonSizeCfg *args);
} ReddoSkeletonSizeNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSizeNs, value, put, range);
EMBED_TABLE_STORAGE ReddoSkeletonSizeNs reddo_skeleton_size EMBED_UNUSED = {
    .value = reddo_skeleton_size_value,
    .put = reddo_skeleton_size_put,
    .range = reddo_skeleton_size_range,
};

#endif
