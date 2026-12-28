// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_export_preview.h: the state of the preview panel of the Export dialog, as Spine has it. The panel shows one
// frame of the export, with its size and about the size of the files. A worker of its own draws the frame, and thus an
// export does not wait for a preview. The window thread alone makes these calls (skeleton_export_preview.c)
#ifndef REDDO_SKELETON_EXPORT_PREVIEW_H
#define REDDO_SKELETON_EXPORT_PREVIEW_H
#include "../../../includes/reddo/reddo2d/export.h"
#include "window/image.h"

// What a press holds until its release. First are nothing, the slider of the frames, and the box of Crop. Then come the
// right edge and the low edge of the panel, and the corners of Crop. A corner adds a bit for the right side and a bit
// for the low side
#define REDDO_SKELETON_EXPORT_PREVIEW_FREE 0u
#define REDDO_SKELETON_EXPORT_PREVIEW_SLIDES 1u
#define REDDO_SKELETON_EXPORT_PREVIEW_MOVES 2u
#define REDDO_SKELETON_EXPORT_PREVIEW_ACROSS 3u
#define REDDO_SKELETON_EXPORT_PREVIEW_DOWN 4u
#define REDDO_SKELETON_EXPORT_PREVIEW_CORNER 5u
#define REDDO_SKELETON_EXPORT_PREVIEW_RIGHT 1u
#define REDDO_SKELETON_EXPORT_PREVIEW_LOW 2u
// the slider of the row `at` of the settings holds with this number and `at`
#define REDDO_SKELETON_EXPORT_PREVIEW_ROWS 16u

// the bytes of a refusal on show
#define REDDO_SKELETON_EXPORT_PREVIEW_BYTES 512u

// The panel on show. First are whether it is open, whether a draw runs, and whether it has a frame. Then come the facts
// of that frame, and the frame that the slider is at. Next are the zoom of its camera, 0 for the one that fits, with
// the place at its middle. Then come the size of the area of the frame at the scale 100, and what a press holds. Last
// is the refusal of the last draw, empty for none
typedef struct
{
    unsigned int open;
    unsigned int runs;
    unsigned int ready;
    Reddo2dExportPreview frame;
    unsigned int at;
    float camera[3];
    int size[2];
    unsigned int hold;
    const char *refusal;
} ReddoSkeletonExportPreviewShown;

typedef struct ReddoSkeletonExportPreviewCfg ReddoSkeletonExportPreviewCfg;

// the panel opened or closed
void reddo_skeleton_export_preview_turned(const ReddoSkeletonExportPreviewCfg *args);
// the panel put into `shown_out`
void reddo_skeleton_export_preview_shown(const ReddoSkeletonExportPreviewCfg *args);
// 1 where the panel needs a draw: it is open, no draw runs, and one of the facts of the call changed. The facts are the
// settings, the puts of the sheet, the name of the animation, the skins, and the frame. For an export of the current
// pose, the serial `poses` counts too. The panel takes the facts as drawn
int reddo_skeleton_export_preview_due(const ReddoSkeletonExportPreviewCfg *args);
// The frame of the panel drawn from the skeleton `skeleton_read`, by the settings `settings_read`. A `pose_read` that
// is not EMBED_NULL draws inside this call. Else a worker draws it from a copy of the skeleton, and `woken` runs at its
// end. 1, or 0 where a draw runs or no worker starts
int reddo_skeleton_export_preview_started(const ReddoSkeletonExportPreviewCfg *args);
// the end of a draw taken: 1 where one ended, and the panel then shows its frame or its refusal
int reddo_skeleton_export_preview_ticked(const ReddoSkeletonExportPreviewCfg *args);
// the frame `at` picked, the last one at most
void reddo_skeleton_export_preview_framed(const ReddoSkeletonExportPreviewCfg *args);
// the camera put at the zoom `zoom`, 0 for the one that fits, with the place `x`, `y` of the frame at its middle
void reddo_skeleton_export_preview_zoomed(const ReddoSkeletonExportPreviewCfg *args);
// A press at the pixel `x`, `y` that holds `at`, REDDO_SKELETON_EXPORT_PREVIEW_*. `scale` is the pixels of a unit of
// the world on the screen for Crop, and the scale of the window for an edge. Crop is that of the settings
// `settings_read`
void reddo_skeleton_export_preview_grabbed(const ReddoSkeletonExportPreviewCfg *args);
// The pointer at the pixel `x`, `y` while a press holds an edge or Crop. 1 where the box of Crop goes into `crop_out`:
// its place, then its size
int reddo_skeleton_export_preview_moved(const ReddoSkeletonExportPreviewCfg *args);
// the end of a press
void reddo_skeleton_export_preview_released(const ReddoSkeletonExportPreviewCfg *args);
// a row of the frame on show, for the draw of an image (image.h)
int reddo_skeleton_export_preview_row(const WindowImageRowCfg *args);
// the draw that runs waited for, and the pixels given back, before the program ends
void reddo_skeleton_export_preview_ended(const ReddoSkeletonExportPreviewCfg *args);

struct ReddoSkeletonExportPreviewCfg
{
    const Reddo2dExportSettings *settings_read;
    unsigned long long puts;
    unsigned long long poses;
    const char *name;
    unsigned int animation;
    unsigned int skin;
    const unsigned int *pins_read;
    unsigned int pins;
    const Reddo2dPose *pose_read;
    const Reddo2dSkeleton *skeleton_read;
    const char *path;
    const char *folder;
    void (*woken)(void);
    unsigned int at;
    float zoom;
    float x;
    float y;
    float scale;
    double *crop_out;
    ReddoSkeletonExportPreviewShown *shown_out;
};

typedef struct
{
    void (*turned)(const ReddoSkeletonExportPreviewCfg *args);
    void (*shown)(const ReddoSkeletonExportPreviewCfg *args);
    int (*due)(const ReddoSkeletonExportPreviewCfg *args);
    int (*started)(const ReddoSkeletonExportPreviewCfg *args);
    int (*ticked)(const ReddoSkeletonExportPreviewCfg *args);
    void (*framed)(const ReddoSkeletonExportPreviewCfg *args);
    void (*zoomed)(const ReddoSkeletonExportPreviewCfg *args);
    void (*grabbed)(const ReddoSkeletonExportPreviewCfg *args);
    int (*moved)(const ReddoSkeletonExportPreviewCfg *args);
    void (*released)(const ReddoSkeletonExportPreviewCfg *args);
    int (*row)(const WindowImageRowCfg *args);
    void (*ended)(const ReddoSkeletonExportPreviewCfg *args);
} ReddoSkeletonExportPreviewNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonExportPreviewNs, turned, shown, due, started, ticked, framed, zoomed, grabbed, moved,
                   released, row, ended);
EMBED_TABLE_STORAGE ReddoSkeletonExportPreviewNs reddo_skeleton_export_preview EMBED_UNUSED = {
    .turned = reddo_skeleton_export_preview_turned,
    .shown = reddo_skeleton_export_preview_shown,
    .due = reddo_skeleton_export_preview_due,
    .started = reddo_skeleton_export_preview_started,
    .ticked = reddo_skeleton_export_preview_ticked,
    .framed = reddo_skeleton_export_preview_framed,
    .zoomed = reddo_skeleton_export_preview_zoomed,
    .grabbed = reddo_skeleton_export_preview_grabbed,
    .moved = reddo_skeleton_export_preview_moved,
    .released = reddo_skeleton_export_preview_released,
    .row = reddo_skeleton_export_preview_row,
    .ended = reddo_skeleton_export_preview_ended,
};

#endif
