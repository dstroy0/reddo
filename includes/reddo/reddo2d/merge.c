// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// merge.c: the animations of one skeleton put into the text of another one (merge.h). An animation is a block of lines
// from its statement to its `end`, and the block goes as it is. The read of the new text then says whether each name
// in it is there. A table keeps the line of each block in the new text, and a refusal gets its line in the text
// that gave the block
#include "carry.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "edit_tree.h"
#include "memoria_operor/memoria_operor.h"
#include "merge_internal.h"
#include "turn.h"

// The merge: its values, its two skeletons, and the walk of the text that takes the animations. `blocks` has the line
// of the new text where each animation of `from` begins, 0 for one that stays out. `out_line` is the next line there
typedef struct
{
    const Reddo2dMergeCfg *args;
    const Reddo2dSkeleton *into;
    const Reddo2dSkeleton *from;
    MergeWalk walk;
    unsigned int *blocks;
    unsigned int out_line;
} Merge;

unsigned int merge_read(const Reddo2dMergeText *text, const CellOwner *owner, MergeRead *read, unsigned int *line_out)
{
    Reddo2dSkeletonCounts counts;
    *line_out = 0u;
    read->cell = EMBED_NULL;
    const unsigned int counted = EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text->text,
                                            .length = text->length, .counts_out = &counts);
    if (counted != REDDO2D_READ)
    {
        return counted;
    }
    // the tables of a text under REDDO2D_FILE_BYTES fit an embed_word
    const embed_word bytes = (embed_word)EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts);
    read->cell = g_platform_guard->temporary_buf_alloc(bytes, owner);
    if (read->cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = read->cell,
               .skeleton = &read->skeleton);
    return EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text->text, .length = text->length,
                      .skeleton = &read->skeleton, .owner = owner, .line_out = line_out);
}

void merge_read_ended(MergeRead *read, const CellOwner *owner)
{
    if (read->cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(read->cell, owner);
        read->cell = EMBED_NULL;
    }
}

void merge_walked(MergeWalk *walk, unsigned int line)
{
    while ((walk->line < line) && (walk->at < walk->text.length))
    {
        const char *const here = walk->text.text + walk->at;
        const embed_word left = walk->text.length - walk->at;
        const char *const end = EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = here, .cap = left, .byte = '\n');
        // the end lies inside the text, whose length fits an unsigned int
        walk->at += (end != EMBED_NULL) ? ((unsigned int)(end - here) + 1u) : (unsigned int)left;
        walk->line += 1u;
    }
}

void merge_head_put(const Reddo2dSkeleton *skeleton, const char *text, unsigned int length, VerbaLinea *out)
{
    MergeWalk walk = {.text = {text, length}, .at = 0u, .line = 1u};
    // the table of a text has its constraints in the order of their lines
    for (unsigned int at = 0u; at < skeleton->count.constraints; at += 1u)
    {
        if (skeleton->constraints[at].kind == REDDO2D_CONSTRAINT_SLIDER)
        {
            const unsigned int from = walk.at;
            merge_walked(&walk, skeleton->constraints[at].line);
            (void)mmgr_line_put_n(out, text + from, walk.at - from);
            merge_walked(&walk, skeleton->constraints[at].line + 1u);
        }
    }
    const unsigned int from = walk.at;
    // a line past the last one is the end of the text
    merge_walked(&walk, (skeleton->count.animations != 0u) ? skeleton->animations[0].line : 0xffffffffu);
    (void)mmgr_line_put_n(out, text + from, walk.at - from);
    if ((walk.at > from) && (text[walk.at - 1u] != '\n'))
    {
        mmgr_line_ch(out, '\n');
    }
}

unsigned int merge_found(const Reddo2dSkeleton *skeleton, const char *name)
{
    unsigned int at = 0u;
    while ((at < skeleton->count.animations) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = skeleton->animations[at].name, .other = name,
                       .cap = REDDO2D_CHAIN_BYTES))
    {
        at += 1u;
    }
    return at;
}

int merge_picks(const Reddo2dMergeCfg *args, const char *name)
{
    int picks = args->names == 0u;
    for (unsigned int at = 0u; !picks && (at < args->names); at += 1u)
    {
        picks = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->names_read[at], .other = name,
                           .cap = REDDO2D_CHAIN_BYTES) != 0;
    }
    return picks;
}

// The bytes of the new text from `from`, `bytes` of them, with a line end after them where they have none at their end
static void merge_bytes_put(const Merge *merge, const char *from, unsigned int bytes)
{
    VerbaLinea *const line = &merge->args->text_out->line;
    (void)mmgr_line_put_n(line, from, bytes);
    if ((bytes != 0u) && (from[bytes - 1u] != '\n'))
    {
        mmgr_line_ch(line, '\n');
    }
}

// the lines of the text that takes the animations, from the place of the walk to the line `line`
static void merge_kept_put(Merge *merge, unsigned int line)
{
    const unsigned int from = merge->walk.at;
    const unsigned int first = merge->walk.line;
    merge_walked(&merge->walk, line);
    merge_bytes_put(merge, merge->walk.text.text + from, merge->walk.at - from);
    merge->out_line += merge->walk.line - first;
}

// the block of the animation `at` of the text that gives them
static void merge_block_put(Merge *merge, unsigned int at)
{
    const Reddo2dAnimation *const animation = &merge->from->animations[at];
    MergeWalk walk = {.text = merge->args->from, .at = 0u, .line = 1u};
    merge_walked(&walk, animation->line);
    const unsigned int from = walk.at;
    merge_walked(&walk, animation->end_line + 1u);
    merge_bytes_put(merge, walk.text.text + from, walk.at - from);
    merge->blocks[at] = merge->out_line;
    merge->out_line += (animation->end_line - animation->line) + 1u;
}

// The new text written, and the animations counted into `counts`
static void merge_written(Merge *merge, Reddo2dMergeCounts *counts)
{
    const Reddo2dMergeCfg *const args = merge->args;
    for (unsigned int at = 0u; at < merge->into->count.animations; at += 1u)
    {
        const Reddo2dAnimation *const own = &merge->into->animations[at];
        const unsigned int other = merge_found(merge->from, own->name);
        if ((other >= merge->from->count.animations) || !merge_picks(args, own->name))
        {
            continue;
        }
        counts->kept += args->replaces ? 0u : 1u;
        if (args->replaces)
        {
            // the table of a text has its animations in the order of their lines
            merge_kept_put(merge, own->line);
            merge_block_put(merge, other);
            merge_walked(&merge->walk, own->end_line + 1u);
            counts->replaced += 1u;
        }
    }
    // a line past the last one is the end of the text
    merge_kept_put(merge, 0xffffffffu);
    for (unsigned int at = 0u; at < merge->from->count.animations; at += 1u)
    {
        const char *const name = merge->from->animations[at].name;
        if (merge_picks(args, name) && (merge_found(merge->into, name) >= merge->into->count.animations))
        {
            merge_block_put(merge, at);
            counts->added += 1u;
        }
    }
}

// The new text read whole. A refusal in the block of an animation gets its line in the text that gave the block
static unsigned int merge_checked(const Merge *merge, unsigned int *line_out)
{
    const Reddo2dMergeCfg *const args = merge->args;
    const char *const bytes = platform_text_bytes(args->text_out);
    const unsigned long long size = platform_text_size(args->text_out);
    if ((bytes == EMBED_NULL) || (size >= REDDO2D_FILE_BYTES))
    {
        return (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TOO_LARGE;
    }
    MergeRead read;
    // the size is under REDDO2D_FILE_BYTES, which an unsigned int holds
    const Reddo2dMergeText whole = {.text = bytes, .length = (unsigned int)size};
    unsigned int line = 0u;
    const unsigned int answer = merge_read(&whole, args->owner, &read, &line);
    merge_read_ended(&read, args->owner);
    for (unsigned int at = 0u; (answer != REDDO2D_READ) && (at < merge->from->count.animations); at += 1u)
    {
        const Reddo2dAnimation *const animation = &merge->from->animations[at];
        const unsigned int first = merge->blocks[at];
        if ((first != 0u) && (line >= first) && ((line - first) <= (animation->end_line - animation->line)))
        {
            *args->refused_out = REDDO2D_MERGE_FROM;
            *line_out = animation->line + (line - first);
        }
    }
    return answer;
}

// the merge of the two skeletons, both of which read
static unsigned int merge_done(Merge *merge)
{
    const Reddo2dMergeCfg *const args = merge->args;
    for (unsigned int at = 0u; at < args->names; at += 1u)
    {
        if (merge_found(merge->from, args->names_read[at]) >= merge->from->count.animations)
        {
            *args->refused_out = REDDO2D_MERGE_FROM;
            return REDDO2D_NAME_UNKNOWN;
        }
    }
    // a skeleton has REDDO2D_ANIMATIONS animations at most, and one more place makes a cell for none
    const embed_word bytes = ((embed_word)merge->from->count.animations + 1u) * EMBED_SIZEOF(unsigned int);
    merge->blocks = g_platform_guard->temporary_buf_alloc(bytes, args->owner);
    if (merge->blocks == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = merge->blocks, .val = 0u, .bytes = bytes);
    merge_written(merge, args->counts_out);
    const unsigned int answer = merge_checked(merge, args->line_out);
    g_platform_guard->buf_release(merge->blocks, args->owner);
    return answer;
}

// The merge of the animations of the skeleton in `text`, which has the bones of `into`. The answer is that of the merge
static unsigned int merge_own(const Reddo2dMergeCfg *args, const MergeRead *into, PlatformText *text)
{
    const unsigned long long size = platform_text_size(text);
    if ((platform_text_bytes(text) == EMBED_NULL) || (size >= REDDO2D_FILE_BYTES))
    {
        return (platform_text_bytes(text) == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TOO_LARGE;
    }
    Reddo2dMergeCfg given = *args;
    // the size is under REDDO2D_FILE_BYTES, which an unsigned int holds
    given.from = (Reddo2dMergeText){platform_text_bytes(text), (unsigned int)size};
    MergeRead made;
    unsigned int answer = merge_read(&given.from, args->owner, &made, args->line_out);
    if (answer == REDDO2D_READ)
    {
        Merge merge = {.args = &given,
                       .into = &into->skeleton,
                       .from = &made.skeleton,
                       .walk = {.text = args->into, .at = 0u, .line = 1u},
                       .out_line = 1u};
        answer = merge_done(&merge);
    }
    merge_read_ended(&made, args->owner);
    return answer;
}

// The merge of the animations of `from` on the bones of `into`, by what the bones do. Those animations make a skeleton
// of their own on the bones of `into`, and its animations then go as each other one does. `text` takes its text
static unsigned int merge_carried(const Reddo2dMergeCfg *args, const MergeRead *into, const MergeRead *from,
                                  PlatformText *text)
{
    unsigned int lost = 0u;
    unsigned int answer = EMBED_CALL(reddo2d_carry.carried, Reddo2dCarryCfg, .from_read = &from->skeleton,
                                     .into_read = &into->skeleton, .text = args->into.text, .length = args->into.length,
                                     .text_out = text, .lost_out = &lost, .limb = args->limb, .owner = args->owner);
    answer = (answer == REDDO2D_READ) ? merge_own(args, into, text) : answer;
    args->counts_out->carried = args->counts_out->added + args->counts_out->replaced;
    args->counts_out->lost = lost;
    return answer;
}

unsigned int reddo2d_merge_animations(const Reddo2dMergeCfg *args)
{
    *args->counts_out = (Reddo2dMergeCounts){0u, 0u, 0u, 0u, 0u};
    *args->refused_out = REDDO2D_MERGE_INTO;
    *args->line_out = 0u;
    if (args->onto != EMBED_NULL)
    {
        return merge_onto(args);
    }
    MergeRead into;
    MergeRead from = {.cell = EMBED_NULL};
    unsigned int answer = merge_read(&args->into, args->owner, &into, args->line_out);
    if (answer == REDDO2D_READ)
    {
        answer = merge_read(&args->from, args->owner, &from, args->line_out);
        *args->refused_out = (answer != REDDO2D_READ) ? REDDO2D_MERGE_FROM : REDDO2D_MERGE_INTO;
    }
    const int carries =
        (answer == REDDO2D_READ) && EMBED_CALL(reddo2d_carry.needed, Reddo2dCarryCfg, .from_read = &from.skeleton,
                                               .into_read = &into.skeleton, .limb = args->limb);
    if (carries)
    {
        PlatformText text;
        platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        answer = merge_carried(args, &into, &from, &text);
        platform_text_ended(&text);
    }
    else if (answer == REDDO2D_READ)
    {
        Merge merge = {.args = args,
                       .into = &into.skeleton,
                       .from = &from.skeleton,
                       .walk = {.text = args->into, .at = 0u, .line = 1u},
                       .out_line = 1u};
        answer = merge_done(&merge);
    }
    merge_read_ended(&from, args->owner);
    merge_read_ended(&into, args->owner);
    return answer;
}

unsigned int reddo2d_merge_turned(const Reddo2dMergeCfg *args)
{
    unsigned int refused = REDDO2D_MERGE_INTO;
    *args->counts_out = (Reddo2dMergeCounts){0u, 0u, 0u, 0u, 0u};
    *args->line_out = 0u;
    MergeRead into;
    unsigned int answer = merge_read(&args->into, args->owner, &into, args->line_out);
    if (answer == REDDO2D_READ)
    {
        PlatformText text;
        platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        answer = EMBED_CALL(reddo2d_turn.turned, Reddo2dTurnCfg, .skeleton_read = &into.skeleton,
                            .text = args->into.text, .length = args->into.length, .names_read = args->names_read,
                            .names = args->names, .yaws_read = args->yaws_read, .yaws = args->yaws,
                            .pitch = args->pitch, .hold = args->hold, .holds_read = args->holds_read,
                            .holds = args->holds, .sway = args->sway, .text_out = &text, .owner = args->owner);
        // each animation of the turn goes, and it takes the place of the one before it
        Reddo2dMergeCfg given = *args;
        given.names = 0u;
        given.replaces = 1;
        given.refused_out = &refused;
        answer = (answer == REDDO2D_READ) ? merge_own(&given, &into, &text) : answer;
        platform_text_ended(&text);
    }
    merge_read_ended(&into, args->owner);
    return answer;
}

// The text `args->into` with its lines `places` taken by the bytes of `change`, onto the text of `args`. The second
// place is 0 where the change goes to the end of the text
static unsigned int merge_changed(const Reddo2dMergeCfg *args, const unsigned int *places, PlatformText *change)
{
    const Reddo2dMergeText *const into = &args->into;
    MergeWalk walk = {.text = *into, .at = 0u, .line = 1u};
    VerbaLinea *const line = &args->text_out->line;
    merge_walked(&walk, places[0]);
    (void)mmgr_line_put_n(line, into->text, walk.at);
    const char *const bytes = platform_text_bytes(change);
    // a change of lines alone that go has no bytes
    (void)mmgr_line_put_n(line, (bytes != EMBED_NULL) ? bytes : "", platform_text_size(change));
    if (places[1] != 0u)
    {
        merge_walked(&walk, places[1]);
        (void)mmgr_line_put_n(line, into->text + walk.at, into->length - walk.at);
    }
    const char *const whole = platform_text_bytes(args->text_out);
    return (whole != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
}

unsigned int reddo2d_merge_cleaned(const Reddo2dMergeCfg *args)
{
    *args->line_out = 0u;
    *args->cleaned_out = 0u;
    MergeRead read;
    unsigned int answer = merge_read(&args->into, args->owner, &read, args->line_out);
    if (answer == REDDO2D_READ)
    {
        unsigned long long picked[REDDO2D_ANIMATIONS / 64u];
        EMBED_CALL(memor.set, MemoriaCfg, .dst = picked, .val = 0xffu, .bytes = EMBED_SIZEOF(picked));
        PlatformText change;
        platform_text_begun(&change, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        PlatformArray pieces;
        platform_array_begun(&pieces, EMBED_SIZEOF(Reddo2dSkeletonPiece), platform_owner_place(args->owner),
                             PLATFORM_TIER_MOVABLE);
        unsigned int places[2] = {0u, 0u};
        const int cleans =
            EMBED_CALL(reddo2d_edit_tree.cleaned, Reddo2dEditTreeCfg, .skeleton_read = &read.skeleton,
                       .animations_read = picked, .text = args->into.text, .length = args->into.length,
                       .out = &change.line, .places_out = places, .pieces_out = &pieces, .owner = args->owner);
        answer = cleans ? merge_changed(args, places, &change) : answer;
        platform_array_ended(&pieces);
        platform_text_ended(&change);
        const unsigned int keys = read.skeleton.count.keys;
        MergeRead after = {.cell = EMBED_NULL};
        if (cleans && (answer == REDDO2D_READ))
        {
            // the new text is no longer than the text before it, whose length an unsigned int holds
            const Reddo2dMergeText whole = {.text = platform_text_bytes(args->text_out),
                                            .length = (unsigned int)platform_text_size(args->text_out)};
            answer = merge_read(&whole, args->owner, &after, args->line_out);
            *args->cleaned_out = (answer == REDDO2D_READ) ? (keys - after.skeleton.count.keys) : 0u;
        }
        merge_read_ended(&after, args->owner);
    }
    merge_read_ended(&read, args->owner);
    return answer;
}
