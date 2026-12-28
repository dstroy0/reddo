// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_command.c: the command of each button of the skeleton view that has one in the menus, for its tip. The
// tip shows the name of the command as Keyboard Shortcuts in Preferences lists it. A command with no keys shows its
// name too, as in Spine 4.3, and a person can find it there
#include "skeletonview_internal.h"

const char *reddo_skeletonview_command(const WorkCfg *args, Rect *anchor_out)
{
    static const char *const s_tools[REDDO_SKELETONVIEW_TOOLS] = {[REDDO2D_TOOL_ROTATE] = "rotate-tool",
                                                                  [REDDO2D_TOOL_TRANSLATE] = "translate-tool",
                                                                  [REDDO2D_TOOL_SCALE] = "scale-tool",
                                                                  [REDDO2D_TOOL_SHEAR] = "shear-tool"};
    static const char *const s_single[] = {"pose-tool", "create-tool", "weights-tool", "reddo-problems"};
    static const char *const s_modes[REDDO_SKELETONVIEW_MODES] = {"reddo-setup", "reddo-animate"};
    // no command goes to the last frame alone
    static const char *const s_controls[REDDO_SKELETONVIEW_CONTROLS] = {
        [REDDO_SKELETON_EDITOR_FIRST] = "first-frame",     [REDDO_SKELETON_EDITOR_PREVIOUS] = "previous-frame",
        [REDDO_SKELETON_EDITOR_REVERSE] = "play-backward", [REDDO_SKELETON_EDITOR_PLAY] = "play-forward",
        [REDDO_SKELETON_EDITOR_NEXT] = "next-frame",       [REDDO_SKELETON_EDITOR_LOOP] = "loop"};
    static const char *const s_tabs[REDDO_SKELETONVIEW_TABS] = {"reddo-dopesheet", "reddo-graph"};
    static const char *const s_camera[REDDO_SKELETONVIEW_CAMERA_PARTS] = {
        [REDDO_SKELETONVIEW_CAMERA_ACTUAL] = "zoom-whole", [REDDO_SKELETONVIEW_CAMERA_FIT] = "zoom-fit"};
    static const char *const s_clip[REDDO_SKELETONVIEW_CLIP_WORDS] = {"copy", "cut", "delete", "paste"};
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    unsigned int index = WORK_NOTHING;
    WorkCfg under = *args;
    under.index_out = &index;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = &under, .shown_out = &shown, .laid_out = &laid);
    if (!EMBED_CALL(skeletonview_found, SkeletonviewCtx, .work = &under, .shown = &shown, .laid = &laid))
    {
        return EMBED_NULL;
    }
    const Rect single[] = {laid.posing, laid.creating, laid.weighing, laid.problems};
    const unsigned int parts[] = {REDDO_SKELETONVIEW_POSING, REDDO_SKELETONVIEW_CREATING, REDDO_SKELETONVIEW_WEIGHING,
                                  REDDO_SKELETONVIEW_PROBLEMS};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(parts) / EMBED_SIZEOF(parts[0])); at += 1u)
    {
        if (index == parts[at])
        {
            *anchor_out = single[at];
            return s_single[at];
        }
    }
    // the buttons that stand in a row, with the part of the first of each
    const struct
    {
        const Rect *rects;
        const char *const *commands;
        unsigned int count;
        unsigned int first;
    } rows[] = {{laid.words, s_tools, REDDO_SKELETONVIEW_TOOLS, REDDO_SKELETONVIEW_WORD},
                {laid.modes, s_modes, REDDO_SKELETONVIEW_MODES, REDDO_SKELETONVIEW_MODE},
                {laid.controls, s_controls, REDDO_SKELETONVIEW_CONTROLS, REDDO_SKELETONVIEW_CONTROL},
                {laid.tabs, s_tabs, REDDO_SKELETONVIEW_TABS, REDDO_SKELETONVIEW_TAB},
                {laid.camera, s_camera, REDDO_SKELETONVIEW_CAMERA_PARTS, REDDO_SKELETONVIEW_CAMERA},
                {laid.clipping, s_clip, REDDO_SKELETONVIEW_CLIP_WORDS, REDDO_SKELETONVIEW_CLIPPING}};
    for (unsigned int row = 0u; row < (EMBED_SIZEOF(rows) / EMBED_SIZEOF(rows[0])); row += 1u)
    {
        if ((index >= rows[row].first) && (index < (rows[row].first + rows[row].count)))
        {
            *anchor_out = rows[row].rects[index - rows[row].first];
            return rows[row].commands[index - rows[row].first];
        }
    }
    return EMBED_NULL;
}
