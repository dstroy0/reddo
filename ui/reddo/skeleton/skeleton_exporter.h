// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_exporter.h: the state of the Export dialog, the Texture Packer, the Texture Unpacker and the Pack Settings
// dialog. It keeps the settings of each format and those of the Texture Packer. It runs one task at a time on a worker:
// an export, a pack, an unpack, or a picker of the system. The window answers while the task runs. The window thread
// alone makes these calls (skeleton_exporter.c)
#ifndef REDDO_SKELETON_EXPORTER_H
#define REDDO_SKELETON_EXPORTER_H
#include "../../../includes/reddo/reddo2d/export.h"
#include "../../../includes/reddo/reddo2d/export_settings.h"
#include "../../../includes/reddo/reddo2d/psd_import.h"
#include "skeleton_export.h"
#include "skeleton_export_preview.h"
#include "verba_scribo/verba_linea.h"

// the tasks of the worker, and none. The pickers of the packer give its two folders, and Load and Save of its settings.
// Those of the unpacker give its atlas and its folder
#define REDDO_SKELETON_EXPORTER_NONE 0u
#define REDDO_SKELETON_EXPORTER_EXPORT 1u
#define REDDO_SKELETON_EXPORTER_FOLDER 2u
#define REDDO_SKELETON_EXPORTER_LOAD 3u
#define REDDO_SKELETON_EXPORTER_SAVE 4u
#define REDDO_SKELETON_EXPORTER_PACK 5u
#define REDDO_SKELETON_EXPORTER_PACK_INPUT 6u
#define REDDO_SKELETON_EXPORTER_PACK_OUTPUT 7u
#define REDDO_SKELETON_EXPORTER_PACK_LOAD 8u
#define REDDO_SKELETON_EXPORTER_PACK_SAVE 9u
#define REDDO_SKELETON_EXPORTER_UNPACK 10u
#define REDDO_SKELETON_EXPORTER_UNPACK_ATLAS 11u
#define REDDO_SKELETON_EXPORTER_UNPACK_OUTPUT 12u
// the picker of the folder of Images or of Audio (skeleton_editor.h)
#define REDDO_SKELETON_EXPORTER_MEDIA_FOLDER 13u
// Import of the Import PSD pane, and the picker of its file
#define REDDO_SKELETON_EXPORTER_PSD 14u
#define REDDO_SKELETON_EXPORTER_PSD_FILE 15u
// the picker of the image of an attachment, whose path goes to REDDO_SKELETON_EXPORTER_MEDIA too
#define REDDO_SKELETON_EXPORTER_IMAGE_FILE 16u
#define REDDO_SKELETON_EXPORTER_TASKS 17u

// the dialogs: Export, Pack Settings, the Texture Packer, the Texture Unpacker and Import PSD
#define REDDO_SKELETON_EXPORTER_EXPORTS 0u
#define REDDO_SKELETON_EXPORTER_SETTINGS 1u
#define REDDO_SKELETON_EXPORTER_PACKS 2u
#define REDDO_SKELETON_EXPORTER_UNPACKS 3u
#define REDDO_SKELETON_EXPORTER_PSDS 4u

// The texts of the dialogs that no row has, past the rows. First is the output folder of Export. Then come the input
// folder, the output folder and the name of the atlas of the packer. Then come the atlas and the output folder of the
// unpacker. Then comes the folder that a person chose for Images or for Audio, empty until then. Last are the file, the
// scale and the padding of Import PSD
#define REDDO_SKELETON_EXPORTER_OUTPUT REDDO_SKELETON_EXPORT_ROWS
#define REDDO_SKELETON_EXPORTER_INPUT (REDDO_SKELETON_EXPORTER_OUTPUT + 1u)
#define REDDO_SKELETON_EXPORTER_PACKED (REDDO_SKELETON_EXPORTER_OUTPUT + 2u)
#define REDDO_SKELETON_EXPORTER_NAME (REDDO_SKELETON_EXPORTER_OUTPUT + 3u)
#define REDDO_SKELETON_EXPORTER_ATLAS (REDDO_SKELETON_EXPORTER_OUTPUT + 4u)
#define REDDO_SKELETON_EXPORTER_UNPACKED (REDDO_SKELETON_EXPORTER_OUTPUT + 5u)
#define REDDO_SKELETON_EXPORTER_MEDIA (REDDO_SKELETON_EXPORTER_OUTPUT + 6u)
#define REDDO_SKELETON_EXPORTER_PSD_PATH (REDDO_SKELETON_EXPORTER_OUTPUT + 7u)
#define REDDO_SKELETON_EXPORTER_PSD_SCALE (REDDO_SKELETON_EXPORTER_OUTPUT + 8u)
#define REDDO_SKELETON_EXPORTER_PSD_PAD (REDDO_SKELETON_EXPORTER_OUTPUT + 9u)
#define REDDO_SKELETON_EXPORTER_FIELDS (REDDO_SKELETON_EXPORTER_OUTPUT + 10u)
#define REDDO_SKELETON_EXPORTER_TEXTS (REDDO_SKELETON_EXPORTER_FIELDS - REDDO_SKELETON_EXPORTER_INPUT)

// The dialogs on show. First are the settings of the format of Export. `packer` has the settings that Pack Settings
// shows, and `packs` is 1 where they are those of the Texture Packer. Then come the texts from
// REDDO_SKELETON_EXPORTER_INPUT on, whether Unpremultiply alpha is on, and the settings of Import PSD. Next are the
// task that runs, the dialog of the last task and its refusal, empty for none. Last are the warnings of the last
// export, and the preview panel
typedef struct
{
    const Reddo2dExportSettings *settings;
    const Reddo2dExportSettings *packer;
    unsigned int packs;
    const char *texts[REDDO_SKELETON_EXPORTER_TEXTS];
    unsigned int straight;
    Reddo2dPsdSettings psd;
    unsigned int task;
    unsigned int dialog;
    const char *refusal;
    const char *warnings;
    unsigned int warnings_count;
    ReddoSkeletonExportPreviewShown preview;
} ReddoSkeletonExporterShown;

typedef struct ReddoSkeletonExporterCfg ReddoSkeletonExporterCfg;

// The skeleton at `path` as the one that the dialog exports. An output that has no folder takes the folder `export`
// beside the skeleton. The atlas of the packer takes the name of the skeleton file. `woken` runs on the worker at the
// end of a task, and wakes the window.
//
// `opened` opens the folder at a path in the program of the system. It answers 1, or 0 with the reason on `said`. It
// runs on the window thread at the end of an export with Open after export. With no such call, no folder opens.
//
// `imported` imports the PSD file at a whole path with its settings, and shows each refusal on its own. It answers 1,
// or 0 for a refusal
void reddo_skeleton_exporter_begun(const ReddoSkeletonExporterCfg *args);
// the dialog put into `shown_out`
void reddo_skeleton_exporter_shown(const ReddoSkeletonExporterCfg *args);
// the format `at` on show. A format with no writer changes nothing
void reddo_skeleton_exporter_formatted(const ReddoSkeletonExporterCfg *args);
// a press on the row `at` of the table of skeleton_export.h
void reddo_skeleton_exporter_pressed(const ReddoSkeletonExporterCfg *args);
// the choice `at` put to its word `word`, and the number `at` put at the place `share` of its slider
void reddo_skeleton_exporter_chose(const ReddoSkeletonExporterCfg *args);
void reddo_skeleton_exporter_slid(const ReddoSkeletonExporterCfg *args);
// The text of the row `at` for its field, or one of the texts from REDDO_SKELETON_EXPORTER_OUTPUT on. A row that takes
// no typed text gives EMBED_NULL. The text lasts until the next call
const char *reddo_skeleton_exporter_text(const ReddoSkeletonExporterCfg *args);
// the `length` bytes at `text` put into the row `at`, or into one of the texts
void reddo_skeleton_exporter_typed(const ReddoSkeletonExporterCfg *args);
// Defaults: the settings of the format on show put back, with their output folder kept. With an `at` of
// REDDO_SKELETON_EXPORT_SHOWN, only the settings on show in Pack Settings go back
void reddo_skeleton_exporter_defaulted(const ReddoSkeletonExporterCfg *args);
// the settings that Pack Settings shows: those of Export for an `at` of 0, and those of the Texture Packer for 1
void reddo_skeleton_exporter_packing(const ReddoSkeletonExporterCfg *args);
// Unpremultiply alpha of the Texture Unpacker turned
void reddo_skeleton_exporter_straightened(const ReddoSkeletonExporterCfg *args);
// The task `at` given to the worker: Pack, Unpack, or a picker of the system. 1, or 0 while a task runs and where no
// worker starts. Pack and Unpack answer 0 too where a text that they need is empty. Import of Import PSD runs inside
// this call, as it opens the window of the skeleton
int reddo_skeleton_exporter_asked(const ReddoSkeletonExporterCfg *args);
// A check of Import PSD turned: Trim whitespace for an `at` of 0, then Ignore hidden layers, New project, Replace
// attachments and Delete previous PNG files
void reddo_skeleton_exporter_checked(const ReddoSkeletonExporterCfg *args);
// The PSD file `psd_read` of the skeleton imported into it again with its settings, inside this call. 1, or 0 for a
// refusal, and while a task runs
int reddo_skeleton_exporter_synced(const ReddoSkeletonExporterCfg *args);
// the PSD file `psd_read` of the skeleton and its settings into Import PSD
void reddo_skeleton_exporter_settled(const ReddoSkeletonExporterCfg *args);
// The export of the format on show, or that of the last export where `again` is 1. It takes a copy of the
// skeleton `skeleton_read`. The current animation is `animation`, and the current skins are `skin` with the `pins`
// skins at `pins_read`.
//
// An export of images of the current pose draws `pose_read` inside this call. A pose points into its skeleton, and thus
// it does not go to the worker. 1, or 0 while a task runs and where no worker starts. With `preview` at 1, the frame of
// the preview panel draws in the same way, and no export runs
int reddo_skeleton_exporter_started(const ReddoSkeletonExporterCfg *args);
// Crop of the format on show put at `crop_read`: its place, then its size
void reddo_skeleton_exporter_cropped(const ReddoSkeletonExporterCfg *args);
// The end of a task taken: the path that a person chose, the settings that Load reads, or the file that Save writes.
// 1 where a task ended, and the dialog then has its refusal
int reddo_skeleton_exporter_ticked(const ReddoSkeletonExporterCfg *args);
// The task that runs waited for where it is an export, a pack or an unpack, before the program ends. The draw of the
// preview panel ends too. No call waits for a picker
void reddo_skeleton_exporter_ended(const ReddoSkeletonExporterCfg *args);

struct ReddoSkeletonExporterCfg
{
    const Reddo2dSkeleton *skeleton_read;
    const char *path;
    void (*woken)(void);
    int (*opened)(const char *path, VerbaLinea *said);
    int (*imported)(const char *path, const Reddo2dPsdSettings *settings);
    unsigned int at;
    unsigned int word;
    float share;
    int again;
    int preview;
    const double *crop_read;
    const char *text;
    unsigned int length;
    unsigned int animation;
    unsigned int skin;
    const unsigned int *pins_read;
    unsigned int pins;
    const Reddo2dPose *pose_read;
    ReddoSkeletonExporterShown *shown_out;
    const Reddo2dPsd *psd_read;
    const char *key;
};

typedef struct
{
    void (*begun)(const ReddoSkeletonExporterCfg *args);
    void (*shown)(const ReddoSkeletonExporterCfg *args);
    void (*formatted)(const ReddoSkeletonExporterCfg *args);
    void (*pressed)(const ReddoSkeletonExporterCfg *args);
    const char *(*text)(const ReddoSkeletonExporterCfg *args);
    void (*typed)(const ReddoSkeletonExporterCfg *args);
    void (*defaulted)(const ReddoSkeletonExporterCfg *args);
    void (*packing)(const ReddoSkeletonExporterCfg *args);
    void (*straightened)(const ReddoSkeletonExporterCfg *args);
    int (*asked)(const ReddoSkeletonExporterCfg *args);
    int (*started)(const ReddoSkeletonExporterCfg *args);
    void (*cropped)(const ReddoSkeletonExporterCfg *args);
    int (*ticked)(const ReddoSkeletonExporterCfg *args);
    void (*ended)(const ReddoSkeletonExporterCfg *args);
    void (*chose)(const ReddoSkeletonExporterCfg *args);
    void (*slid)(const ReddoSkeletonExporterCfg *args);
    void (*checked)(const ReddoSkeletonExporterCfg *args);
    int (*synced)(const ReddoSkeletonExporterCfg *args);
    void (*settled)(const ReddoSkeletonExporterCfg *args);
} ReddoSkeletonExporterNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonExporterNs, begun, shown, formatted, pressed, text, typed, defaulted, packing,
                   straightened, asked, started, cropped, ticked, ended, chose, slid, checked, synced, settled);
EMBED_TABLE_STORAGE ReddoSkeletonExporterNs reddo_skeleton_exporter EMBED_UNUSED = {
    .begun = reddo_skeleton_exporter_begun,
    .shown = reddo_skeleton_exporter_shown,
    .formatted = reddo_skeleton_exporter_formatted,
    .pressed = reddo_skeleton_exporter_pressed,
    .text = reddo_skeleton_exporter_text,
    .typed = reddo_skeleton_exporter_typed,
    .defaulted = reddo_skeleton_exporter_defaulted,
    .packing = reddo_skeleton_exporter_packing,
    .straightened = reddo_skeleton_exporter_straightened,
    .asked = reddo_skeleton_exporter_asked,
    .started = reddo_skeleton_exporter_started,
    .cropped = reddo_skeleton_exporter_cropped,
    .ticked = reddo_skeleton_exporter_ticked,
    .ended = reddo_skeleton_exporter_ended,
    .chose = reddo_skeleton_exporter_chose,
    .slid = reddo_skeleton_exporter_slid,
    .checked = reddo_skeleton_exporter_checked,
    .synced = reddo_skeleton_exporter_synced,
    .settled = reddo_skeleton_exporter_settled,
};

#endif
