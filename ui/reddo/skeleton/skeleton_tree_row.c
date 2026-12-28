// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_tree_row.c: a row of the tree of the skeleton editor made from the skeleton
#include "skeleton_tree_row.h"
#include "../../../includes/reddo/reddo2d/tree_folder.h"
#include "skeleton_deform.h"

#include "cellularum_laboro/cellularum_laboro.h"

// the bytes of the end of the name of an image
#define TREE_END_BYTES 4u

// The filter that takes the row `row` of the hierarchy out, or REDDO_SKELETON_TREE_FILTERS for none
static unsigned int tree_filter_of(const Reddo2dSkeleton *skeleton, const Reddo2dTreeRow *row)
{
    // the filter of each type of attachment, in the order of REDDO2D_ATTACHMENT_REGION
    static const unsigned int s_filters[REDDO2D_ATTACHMENT_PLACEHOLDER + 1u] = {
        [REDDO2D_ATTACHMENT_REGION] = REDDO_SKELETON_TREE_FILTER_REGION,
        [REDDO2D_ATTACHMENT_BOUNDINGBOX] = REDDO_SKELETON_TREE_FILTER_BOUNDINGBOX,
        [REDDO2D_ATTACHMENT_POINT] = REDDO_SKELETON_TREE_FILTER_POINT,
        [REDDO2D_ATTACHMENT_CLIPPING] = REDDO_SKELETON_TREE_FILTER_CLIPPING,
        [REDDO2D_ATTACHMENT_MESH] = REDDO_SKELETON_TREE_FILTER_MESH,
        [REDDO2D_ATTACHMENT_LINKEDMESH] = REDDO_SKELETON_TREE_FILTER_MESH,
        [REDDO2D_ATTACHMENT_PATH] = REDDO_SKELETON_TREE_FILTER_PATH,
        [REDDO2D_ATTACHMENT_PLACEHOLDER] = REDDO_SKELETON_TREE_FILTER_PLACEHOLDERS};
    if ((row->kind == REDDO2D_TREE_ATTACHMENT) && (row->place < skeleton->count.attachments) &&
        (skeleton->attachments[row->place].type <= REDDO2D_ATTACHMENT_PLACEHOLDER))
    {
        return s_filters[skeleton->attachments[row->place].type];
    }
    const int placeholder = (row->kind == REDDO2D_TREE_PLACEHOLDER) || (row->kind == REDDO2D_TREE_VACANT);
    const unsigned int other = placeholder ? REDDO_SKELETON_TREE_FILTER_PLACEHOLDERS : REDDO_SKELETON_TREE_FILTERS;
    const int slotted =
        (row->kind == REDDO2D_TREE_SLOT) || ((row->kind == REDDO2D_TREE_FOLDER) && (row->records == REDDO2D_TREE_SLOT));
    const unsigned int slot = slotted ? REDDO_SKELETON_TREE_FILTER_SLOTS : other;
    return (row->kind == REDDO2D_TREE_BONE) ? REDDO_SKELETON_TREE_FILTER_BONES : slot;
}

// 1 where the row `row` of `skeleton` is a bone or a constraint with `skin true`, which shows the skin icon of Spine
static int tree_skinned(const Reddo2dSkeleton *skeleton, const Reddo2dTreeRow *row)
{
    const int bone = (row->kind == REDDO2D_TREE_BONE) && (row->place < skeleton->count.bones);
    const int constraint = (row->kind == REDDO2D_TREE_CONSTRAINT) && (row->place < skeleton->count.constraints);
    return (bone && (skeleton->bones[row->place].value[REDDO2D_BONE_SKIN] != 0.0)) ||
           (constraint && (skeleton->constraints[row->place].value[REDDO2D_CONSTRAINT_SKIN] != 0.0));
}

// The bytes at the start of `name` that Hide skin names leaves out: the name `skin` of the active skin and a slash. 0
// where the name does not start with them
static unsigned int tree_name_hidden(const char *name, const char *skin)
{
    const unsigned long long length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = skin, .cap = REDDO2D_CHAIN_BYTES);
    const int starts = (length != 0ULL) && EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = name,
                                                      .cap = REDDO2D_CHAIN_BYTES, .other = skin);
    // a length under REDDO2D_CHAIN_BYTES fits an unsigned int
    return (starts && (name[length] == '/')) ? ((unsigned int)length + 1u) : 0u;
}

// The name that the row of `args` shows. An attachment under a placeholder has a name of its own as in Spine, and
// `path` holds it for a region or a mesh. `plain` is the place of the skin `default`
static const char *tree_name_shown(const ReddoSkeletonTreeRowCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    const Reddo2dTreeRow *const row = args->from;
    const unsigned int plain = args->plain;
    const Reddo2dAttachment *const attachment =
        ((row->kind == REDDO2D_TREE_ATTACHMENT) && (row->place < skeleton->count.attachments))
            ? &skeleton->attachments[row->place]
            : EMBED_NULL;
    const int own = (attachment != EMBED_NULL) && (attachment->skin != plain) &&
                    ((attachment->type == REDDO2D_ATTACHMENT_REGION) || (attachment->type == REDDO2D_ATTACHMENT_MESH) ||
                     (attachment->type == REDDO2D_ATTACHMENT_LINKEDMESH));
    return own ? attachment->path
               : EMBED_CALL(reddo2d_tree.name, Reddo2dTreeCfg, .skeleton_read = skeleton, .row = row,
                            .images_read = args->media_read->files[REDDO2D_MEDIA_IMAGES],
                            .audio_read = args->media_read->files[REDDO2D_MEDIA_AUDIO]);
}

// 1 for the row `from` of a file under Images or Audio, else 0
static int tree_filed(const Reddo2dTreeRow *from)
{
    return ((from->kind == REDDO2D_TREE_IMAGE) || (from->kind == REDDO2D_TREE_SOUND)) &&
           (from->place < REDDO2D_MEDIA_MOST);
}

// the bit of the file of the row `from` in the words `bits` of the two nodes, 0 or 1
static unsigned int tree_file_bit(const unsigned long long *const bits[REDDO2D_MEDIA_KINDS], const Reddo2dTreeRow *from)
{
    const unsigned int kind = (from->kind == REDDO2D_TREE_IMAGE) ? REDDO2D_MEDIA_IMAGES : REDDO2D_MEDIA_AUDIO;
    // one bit of a word fits an unsigned int
    return (unsigned int)((bits[kind][from->place / 64u] >> (from->place % 64u)) & 1ULL);
}

// for the row `from` of a file under Images or Audio, 1 where the skeleton does not use it and 2 where it does, else 0
static unsigned int tree_media(const ReddoSkeletonMediaShown *media, const Reddo2dTreeRow *from)
{
    return tree_filed(from) ? (1u + tree_file_bit(media->used, from)) : 0u;
}

// 1 for the row `from` of a file in the selection, else 0
static unsigned int tree_media_lit(const ReddoSkeletonMediaShown *media, const Reddo2dTreeRow *from)
{
    return tree_filed(from) ? tree_file_bit(media->lit, from) : 0u;
}

// Mesh of the attachment, one of REDDO_SKELETON_MESH_*. A region of shapes has no image, and so no Mesh
static unsigned int tree_meshed(const Reddo2dAttachment *attachment)
{
    const int region = (attachment->type == REDDO2D_ATTACHMENT_REGION) && (attachment->shapes == 0u);
    const unsigned int plain = region ? REDDO_SKELETON_MESH_OFF : REDDO_SKELETON_MESH_NONE;
    const unsigned int linked =
        (attachment->type == REDDO2D_ATTACHMENT_LINKEDMESH) ? REDDO_SKELETON_MESH_LINKED : plain;
    return (attachment->type == REDDO2D_ATTACHMENT_MESH) ? REDDO_SKELETON_MESH_ON : linked;
}

// The annotations of the row `from` into `row`: one for each constraint that moves its bone, or that has its bone or
// its `slot` as the target. A row under a skin has none
static void tree_noted(const Reddo2dSkeleton *skeleton, const Reddo2dTreeRow *from, int in_skin,
                       ReddoSkeletonTreeRow *row)
{
    row->note_count = 0u;
    const int bone = from->kind == REDDO2D_TREE_BONE;
    if (in_skin || (!bone && (from->kind != REDDO2D_TREE_SLOT)))
    {
        return;
    }
    for (unsigned int at = 0u; at < skeleton->count.constraints; at += 1u)
    {
        const Reddo2dConstraint *const constraint = &skeleton->constraints[at];
        const int pathed = constraint->kind == REDDO2D_CONSTRAINT_PATH;
        // the target of a slider is an animation, and the bone that it reads has the annotation of a target
        const int slider = constraint->kind == REDDO2D_CONSTRAINT_SLIDER;
        const int aimed = !slider && (constraint->kind != REDDO2D_CONSTRAINT_PHYSICS) && (pathed != bone) &&
                          (REDDO2D_SKELETON_INDEX(constraint->target) == from->place);
        int linked = 0;
        for (unsigned int link = 0u; bone && (link < constraint->links); link += 1u)
        {
            linked |= REDDO2D_SKELETON_INDEX(skeleton->links[constraint->first_link + link]) == from->place;
        }
        const int moves = linked && !slider;
        const int targets = aimed || (linked && slider);
        if ((moves || targets) && (row->note_count < REDDO_SKELETON_NOTES))
        {
            row->notes[row->note_count] = at | (moves ? 0u : REDDO_SKELETON_NOTE_TARGET);
            row->note_count += 1u;
        }
    }
}

// The first mix and the last mix of each kind of constraint, in the order of REDDO2D_CONSTRAINT_*
static const unsigned int s_row_mixes[REDDO2D_CONSTRAINT_KINDS][2] = {
    {REDDO2D_IK_MIX, REDDO2D_IK_MIX},
    {REDDO2D_TRANSFORM_MIX_ROTATE, REDDO2D_TRANSFORM_MIX_SHEAR_Y},
    {REDDO2D_PATH_MIX_ROTATE, REDDO2D_PATH_MIX_Y},
    {REDDO2D_PHYSICS_MIX, REDDO2D_PHYSICS_MIX},
    {REDDO2D_SLIDER_MIX, REDDO2D_SLIDER_MIX}};

// 1 where a mix of `constraint` is not 0. A mix under 0 works too
static int tree_mixed(const Reddo2dConstraint *constraint)
{
    const unsigned int *const mixes = s_row_mixes[constraint->kind % REDDO2D_CONSTRAINT_KINDS];
    int mixed = 0;
    for (unsigned int at = mixes[0]; at <= mixes[1]; at += 1u)
    {
        mixed = mixed || (constraint->value[at] != 0.0);
    }
    return mixed;
}

// the warning of the row `from`, and the kind and the color of the icon of a constraint, into `row`
static void tree_warned(const Reddo2dSkeleton *skeleton, const Reddo2dWarnings *warnings,
                        const unsigned long long *active, const ReddoSkeletonMediaShown *media,
                        const Reddo2dTreeRow *from, ReddoSkeletonTreeRow *row)
{
    const unsigned int place = from->place;
    row->warned = 0u;
    row->inactive = 0u;
    row->constraint = REDDO2D_NONE;
    row->constraint_bone = REDDO2D_NONE;
    if ((from->kind == REDDO2D_TREE_ATTACHMENT) && (place < skeleton->count.attachments))
    {
        // one bit of a word, 0 or 1
        row->warned = (unsigned int)((warnings->attachments[place / 64u] >> (place % 64u)) & 1ULL);
    }
    else if ((from->kind == REDDO2D_TREE_GROUP) && (place == REDDO2D_TREE_IMAGES))
    {
        // the node of the images has the warning of its PSD files
        row->warned = (media->psds_missing != 0ULL) ? 1u : 0u;
    }
    else if ((from->kind == REDDO2D_TREE_CONSTRAINT) && (place < skeleton->count.constraints))
    {
        const Reddo2dConstraint *const constraint = &skeleton->constraints[place];
        const int colored = (constraint->kind == REDDO2D_CONSTRAINT_PATH) && (constraint->links != 0u);
        // one bit of a word, 0 or 1
        row->warned = (unsigned int)((warnings->constraints >> (place % 64u)) & 1ULL);
        row->constraint = constraint->kind;
        const int on = (active == EMBED_NULL) || (((active[place / 64u] >> (place % 64u)) & 1ULL) != 0ULL);
        row->inactive = (on && tree_mixed(constraint)) ? 0u : 1u;
        row->constraint_bone = colored ? REDDO2D_SKELETON_INDEX(skeleton->links[constraint->first_link]) : REDDO2D_NONE;
    }
}

int reddo_skeleton_tree_row_deforms(const ReddoSkeletonTreeRowCfg *args)
{
    const unsigned int type = args->type;
    return (type == REDDO2D_ATTACHMENT_MESH) || (type == REDDO2D_ATTACHMENT_LINKEDMESH) ||
           (type == REDDO2D_ATTACHMENT_PATH) || (type == REDDO2D_ATTACHMENT_BOUNDINGBOX) ||
           (type == REDDO2D_ATTACHMENT_CLIPPING);
}

// The property `Export` of the row `from`, one of REDDO_SKELETON_EXPORT_*. The skin `default`, at the place `plain`, is
// no node of Spine and has none
static unsigned int tree_exports(const Reddo2dSkeleton *skeleton, const Reddo2dTreeRow *from, unsigned int plain)
{
    const unsigned int place = from->place;
    if ((from->kind == REDDO2D_TREE_ATTACHMENT) && (place < skeleton->count.attachments))
    {
        return (skeleton->attachments[place].value[REDDO2D_ATTACHMENT_EXPORT] != 0.0) ? REDDO_SKELETON_EXPORT_ON
                                                                                      : REDDO_SKELETON_EXPORT_OFF;
    }
    if ((from->kind == REDDO2D_TREE_SKIN) && (place < skeleton->count.skins) && (place != plain))
    {
        return (skeleton->skins[place].exported != 0u) ? REDDO_SKELETON_EXPORT_ON : REDDO_SKELETON_EXPORT_OFF;
    }
    if ((from->kind == REDDO2D_TREE_ANIMATION) && (place < skeleton->count.animations))
    {
        return (skeleton->animations[place].exported != 0u) ? REDDO_SKELETON_EXPORT_ON : REDDO_SKELETON_EXPORT_OFF;
    }
    return REDDO_SKELETON_EXPORT_NONE;
}

// The kind of the records of the row `from`, a folder or a group of records. REDDO2D_NONE for another row
static unsigned int tree_records(const Reddo2dTreeRow *from)
{
    const int group = (from->kind == REDDO2D_TREE_GROUP) && (from->place <= REDDO2D_TREE_ANIMATIONS);
    return (from->kind == REDDO2D_TREE_FOLDER) ? from->records
                                               : (group ? (REDDO2D_TREE_SKIN + from->place) : REDDO2D_NONE);
}

// The bytes of the name of the row `from` that the folders over it show. A `slot` under its bone leaves them out too
static unsigned int tree_foldered(const Reddo2dTreeRow *from, int in_skin, const char *name)
{
    const int record = (from->kind == REDDO2D_TREE_SKIN) || (from->kind == REDDO2D_TREE_EVENT) ||
                       (from->kind == REDDO2D_TREE_ANIMATION) || (from->kind == REDDO2D_TREE_FOLDER) ||
                       (from->kind == REDDO2D_TREE_SLOT) || (from->kind == REDDO2D_TREE_DRAWN) ||
                       ((from->kind == REDDO2D_TREE_CONSTRAINT) && !in_skin);
    return record ? EMBED_CALL(reddo2d_tree_folder.path, Reddo2dTreeFolderCfg, .name = name) : 0u;
}

ReddoSkeletonTreeRow reddo_skeleton_tree_row_made(const ReddoSkeletonTreeRowCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    const Reddo2dTreeRow *const from = args->from;
    const Reddo2dAttachment *const attachment =
        ((from->kind == REDDO2D_TREE_ATTACHMENT) && (from->place < skeleton->count.attachments))
            ? &skeleton->attachments[from->place]
            : EMBED_NULL;
    const int animates = (from->kind == REDDO2D_TREE_ANIMATION) && (from->place < skeleton->count.animations);
    ReddoSkeletonTreeRow row = *args->row_read;
    row.kind = from->kind;
    row.depth = from->depth;
    row.line = from->line;
    row.filter = args->in_skin ? REDDO_SKELETON_TREE_FILTERS : tree_filter_of(skeleton, from);
    row.bone = (from->kind == REDDO2D_TREE_BONE) ? from->place : REDDO2D_NONE;
    row.dot =
        (!args->in_skin && tree_skinned(skeleton, from)) ? REDDO_SKELETON_TREE_DOT_SKIN : REDDO_SKELETON_TREE_DOT_NONE;
    row.layered = animates ? skeleton->animations[from->place].layered : 0u;
    row.exports = tree_exports(skeleton, from, args->plain);
    row.mesh = (attachment != EMBED_NULL) ? tree_meshed(attachment) : REDDO_SKELETON_MESH_NONE;
    row.wireframe = ((attachment != EMBED_NULL) && (attachment->value[REDDO2D_ATTACHMENT_WIREFRAME] != 0.0)) ? 1u : 0u;
    row.inherits = ((attachment != EMBED_NULL) && (row.mesh == REDDO_SKELETON_MESH_LINKED) &&
                    (attachment->value[REDDO2D_ATTACHMENT_TIMELINES] != 0.0))
                       ? 1u
                       : 0u;
    // the active skin has a row with no attachment under a placeholder that it does not fill
    const unsigned int vacant = (from->kind == REDDO2D_TREE_VACANT) ? args->active : REDDO2D_NONE;
    const unsigned int owner = (attachment != EMBED_NULL) ? attachment->skin : vacant;
    const int owned = args->every_skin && (owner < skeleton->count.skins) && (owner != args->plain);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = row.skin, .src = owned ? skeleton->skins[owner].name : "",
               .cap = REDDO2D_CHAIN_BYTES);
    embed_word named = EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = row.name, .src = tree_name_shown(args),
                                  .cap = REDDO2D_CHAIN_BYTES);
    // an image shows its name with no end, as an attachment names it
    const int image = (from->kind == REDDO2D_TREE_IMAGE) && (named > TREE_END_BYTES) &&
                      EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = row.name + named - TREE_END_BYTES,
                                 .cap = TREE_END_BYTES, .other = ".png", .ci = 1);
    named -= image ? TREE_END_BYTES : 0u;
    // the name of a folder is its path with no last slash
    named = (from->kind == REDDO2D_TREE_FOLDER) ? (embed_word)(from->path - 1u) : named;
    row.name[named] = '\0';
    row.records = tree_records(from);
    // the name of the skin can stand after the name of the skeleton
    const unsigned int skeletal = tree_name_hidden(row.name, args->hidden_skeleton);
    row.hidden = skeletal + tree_name_hidden(row.name + skeletal, args->hidden_skin);
    const unsigned int foldered = tree_foldered(from, args->in_skin, row.name);
    row.elided = (row.hidden > foldered) ? 1u : 0u;
    row.hidden = (row.elided != 0u) ? row.hidden : foldered;
    row.pathed = (args->pathed && (from->kind == REDDO2D_TREE_SLOT) && (foldered != 0u)) ? 1u : 0u;
    tree_noted(skeleton, from, args->in_skin, &row);
    tree_warned(skeleton, args->warnings_read, args->constraints_read, args->media_read, from, &row);
    if ((from->kind == REDDO2D_TREE_BONE) && (args->bones_read != EMBED_NULL) && (from->place < skeleton->count.bones))
    {
        // one bit of a word, 0 or 1
        row.inactive = (unsigned int)((~args->bones_read[from->place / 64u] >> (from->place % 64u)) & 1ULL);
    }
    row.media = tree_media(args->media_read, from);
    row.media_lit = tree_media_lit(args->media_read, from);
    const int image_file =
        tree_filed(from) && (from->kind == REDDO2D_TREE_IMAGE) && (args->media_read->psds_images != EMBED_NULL);
    // one bit of a word fits an unsigned int
    row.media_psd =
        image_file ? (unsigned int)((args->media_read->psds_images[from->place / 64u] >> (from->place % 64u)) & 1ULL)
                   : 0u;
    return row;
}

unsigned int reddo_skeleton_tree_row_shape(const ReddoSkeletonTreeRowCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    const unsigned int at = args->from->place;
    if ((args->from->kind != REDDO2D_TREE_ATTACHMENT) || (at >= skeleton->count.attachments))
    {
        return REDDO2D_NONE;
    }
    const Reddo2dAttachment *const attachment = &skeleton->attachments[at];
    const int shown = (attachment->skin == args->plain) || (attachment->skin == args->active);
    return (shown && EMBED_CALL(reddo_skeleton_tree_row_deforms, ReddoSkeletonTreeRowCfg, .type = attachment->type))
               ? EMBED_CALL(reddo_skeleton_deform.keyer, ReddoSkeletonDeformCfg, .skeleton = skeleton, .at = at)
               : REDDO2D_NONE;
}
