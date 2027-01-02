// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// armature_convert.h: an armature of DragonBones as a skeleton of Spine, and its texture atlas as an atlas of Spine.
// The import of Spine (spine.h) then gives the text of a skeleton, and cuts the images of the atlas.
//
// Each member does what it does in the runtime of DragonBones 5.7. Both programs add the keys of a bone to its
// setup pose. DragonBones puts y down and Spine puts y up, and thus each y, each turn and each skew changes its sign.
//
// These things have no match in Spine, and the conversion gives a note for each:
// - an armature inside an armature, which becomes a point
// - a surface, which becomes a bone, and an animation that blends other ones
// - a blend mode other than normal, add, multiply and screen
#ifndef REDDO2D_ARMATURE_CONVERT_H
#define REDDO2D_ARMATURE_CONVERT_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dArmatureConvertCfg Reddo2dArmatureConvertCfg;

// The armature `armature` of the `length` bytes at `text` as the JSON of Spine 4.2 onto `text_out`. `text` is the text
// of a skeleton of DragonBones (json_text.h). The `atlas_length` bytes at `atlas` are the text of its texture atlas,
// which gives each image its size. With EMBED_NULL no image has a size.
//
// The name of the armature goes into `name_out` of REDDO2D_CHAIN_BYTES, and the count of the armatures into
// `count_out`. A note `<name>: <text>` goes onto `notes_out` for a thing that has no match. The answer is REDDO2D_READ,
// or one of these refusals at the line in `line_out`:
// - REDDO2D_NAME_UNKNOWN for a skeleton with no such armature
// - REDDO2D_TOO_LARGE for more bones or slots than a skeleton holds, or REDDO2D_NO_CELL
// - REDDO2D_RANGE for a mesh whose lists do not fit each other
// - a refusal of the read of the text (json_text.h)
unsigned int reddo2d_armature_convert_skeleton(const Reddo2dArmatureConvertCfg *args);
// The `atlas_length` bytes at `atlas`, the text of a texture atlas, as the text of an atlas of Spine onto `text_out`.
// The answer is REDDO2D_READ, or a refusal of the read of the text
unsigned int reddo2d_armature_convert_atlas(const Reddo2dArmatureConvertCfg *args);

struct Reddo2dArmatureConvertCfg
{
    const char *text;
    unsigned int length;
    const char *atlas;
    unsigned int atlas_length;
    unsigned int armature;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    char *name_out;
    unsigned int *count_out;
    const CellOwner *owner;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*skeleton)(const Reddo2dArmatureConvertCfg *args);
    unsigned int (*atlas)(const Reddo2dArmatureConvertCfg *args);
} Reddo2dArmatureConvertNs;
EMBED_TABLE_LAYOUT(Reddo2dArmatureConvertNs, skeleton, atlas);
EMBED_TABLE_STORAGE Reddo2dArmatureConvertNs reddo2d_armature_convert EMBED_UNUSED = {
    .skeleton = reddo2d_armature_convert_skeleton,
    .atlas = reddo2d_armature_convert_atlas,
};

#endif
