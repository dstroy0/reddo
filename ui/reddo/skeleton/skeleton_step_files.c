// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_step_files.c: the lines of an import put into the text of the open skeleton, as one step of undo. The import
// gets the skeleton and its text, and it gives the lines with their two ends (psd_import.h). The rows of the PSD files
// of the node Images start an import too
#include "skeleton_step.h"

// The call of the import with its context, the run that its lines go into, and its answer
typedef struct
{
    ReddoSkeletonLinesGiven *given;
    void *context;
    ReddoSkeletonRun run;
    int made;
} FilesMerge;

static void files_merge_used(const Reddo2dSkeleton *skeleton, void *context)
{
    FilesMerge *const merge = (FilesMerge *)context;
    ReddoSkeletonRun *const run = &merge->run;
    PlatformText lines;
    unsigned int places[2] = {0u, 0u};
    platform_text_begun(&lines, REDDO2D_FILE_BYTES, platform_owner_place(run->owner), PLATFORM_TIER_MOVABLE);
    merge->made = merge->given(&(ReddoSkeletonLinesCfg){.skeleton_read = skeleton,
                                                        .text = run->text,
                                                        .length = run->length,
                                                        .lines_out = &lines,
                                                        .places_out = places,
                                                        .context = merge->context});
    const int changes = merge->made && (platform_text_size(&lines) != 0ULL);
    const int filled =
        EMBED_CALL(reddo_skeleton_run.filled, ReddoSkeletonRunCfg, .run = run, .text_out = &lines, .made = changes);
    if (filled)
    {
        EMBED_CALL(reddo_skeleton_run.made, ReddoSkeletonRunCfg, .run = run, .places_read = places, .bytes = run->bytes,
                   .line = 1u);
    }
    // lines that find no cell do not go
    merge->made = merge->made && (filled || !changes);
}

int skeleton_step_files_merged_called(const SkeletonStepCfg *args)
{
    FilesMerge merge = {.given = args->args->lines, .context = args->args->context, .run = {.drag = REDDO_TEXT_ALONE}};
    const char *const key = args->args->key;
    skeleton_text_used(&(SkeletonTextCfg){.key = key, .use = files_merge_used, .context = &merge, .run = &merge.run});
    const int changes = merge.run.line != 0u;
    const int written =
        skeleton_read_run_put(&(SkeletonReadCfg){.state = args->state, .key = key, .run = &merge.run}) != 0u;
    if (merge.made)
    {
        EMBED_CALL(reddo_skeleton_media.refreshed, ReddoSkeletonMediaCfg, .kind = 0u);
        job_ring_run(args->state->jobs->ring, args->state->jobs->tree_read, EMBED_NULL);
    }
    return merge.made && (written || !changes);
}

// The PSD file of the row `at` of the node Images into `psd_out`. The import reads the files again, and thus the record
// is a copy. 1, or 0 for a row of no PSD file
static int files_psd_read(unsigned int at, Reddo2dPsd *psd_out)
{
    ReddoSkeletonMediaShown media;
    EMBED_CALL(reddo_skeleton_media.shown, ReddoSkeletonMediaCfg, .shown_out = &media);
    const int listed = (at >= FILES_ROWS) && (((at - FILES_ROWS) / FILES_PSD_ROWS) < media.psds_count);
    if (listed)
    {
        *psd_out = media.psds[(at - FILES_ROWS) / FILES_PSD_ROWS];
    }
    return listed;
}

int skeleton_step_files_synced(const SkeletonStepCfg *args)
{
    Reddo2dPsd psd;
    return files_psd_read(args->at, &psd) &&
           EMBED_CALL(reddo_skeleton_exporter.synced, ReddoSkeletonExporterCfg, .psd_read = &psd);
}

void skeleton_step_files_settled(const SkeletonStepCfg *args)
{
    Reddo2dPsd psd;
    if (!files_psd_read(args->at, &psd))
    {
        return;
    }
    EMBED_CALL(reddo_skeleton_exporter.settled, ReddoSkeletonExporterCfg, .psd_read = &psd);
    if (!args->owns->panes->pane[REDDO_SKELETON_PANE_PSD].open)
    {
        skeleton_act_panes_turned_called(
            &(SkeletonActCfg){.state = args->state,
                              .owns = args->owns,
                              .args = &(ReddoSkeletonEditorCfg){.at = REDDO_SKELETON_PANE_PSD}});
    }
}
