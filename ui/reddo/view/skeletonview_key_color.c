// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_key_color.c: the color of each type of key, as in Spine. Rotate is green, Translate blue, Scale red and
// Shear yellow. Keys of several types at one frame are white
#include "../skeleton/skeleton_key_type.h"
#include "skeletonview_internal.h"

Color skeletonview_key_color(const Palette *palette, unsigned int type)
{
    const Color colors[REDDO_SKELETON_KEY_TYPES] = {
        [REDDO_SKELETON_KEY_ROTATE] = palette->mark[1],
        [REDDO_SKELETON_KEY_TRANSLATE] = palette->mark[3],
        [REDDO_SKELETON_KEY_SCALE] = palette->error,
        [REDDO_SKELETON_KEY_SHEAR] = palette->warning,
        [REDDO_SKELETON_KEY_INHERIT] = palette->note,
        [REDDO_SKELETON_KEY_ATTACH] = palette->text_2,
        [REDDO_SKELETON_KEY_SEQUENCE] = palette->mark[7],
        [REDDO_SKELETON_KEY_DEFORM] = palette->mark[5],
        [REDDO_SKELETON_KEY_RGBA] = palette->terminal[13],
        [REDDO_SKELETON_KEY_RGB] = palette->fuse_fire,
        [REDDO_SKELETON_KEY_ALPHA] = palette->work_line,
        [REDDO_SKELETON_KEY_EVENT] = palette->mark[4],
        [REDDO_SKELETON_KEY_DRAWORDER] = palette->terminal[12],
        [REDDO_SKELETON_KEY_IK] = palette->terminal[9],
        [REDDO_SKELETON_KEY_TRANSFORM] = palette->terminal[10],
        [REDDO_SKELETON_KEY_PATH] = palette->terminal[11],
        [REDDO_SKELETON_KEY_PHYSICS] = palette->terminal[14],
        [REDDO_SKELETON_KEY_SLIDER] = palette->mark[6],
        [REDDO_SKELETON_KEY_MIXED] = palette->text,
    };
    return colors[(type < REDDO_SKELETON_KEY_TYPES) ? type : REDDO_SKELETON_KEY_MIXED];
}
