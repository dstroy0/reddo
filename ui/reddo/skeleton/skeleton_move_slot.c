// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_move_slot.c: the changes of the slots, the constraints and the events
#include "skeleton_move.h"

int skeleton_move_slot_blended_called(const SkeletonMoveCfg *args)
{
    if (args->args->at >= REDDO_SKELETON_SLOT_BLENDS)
    {
        return 0;
    }
    return skeleton_step_slots_written(&(SkeletonStepCfg){
        .state = args->state,
        .owns = args->owns,
        .key_word = skeleton_key_word(SKELETON_RULES_SLOT, STATEMENT_NUMBER, REDDO2D_SLOT_BLEND),
        .word = (args->args->at != REDDO2D_BLEND_NORMAL) ? skeleton_code_word(SKELETON_WORDS_BLEND, args->args->at)
                                                         : EMBED_NULL,
        .tinted = 0,
        .drag = REDDO_TEXT_ALONE});
}
