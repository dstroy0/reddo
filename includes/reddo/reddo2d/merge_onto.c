// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// merge_onto.c: a thing with a skeleton of its own on a bone of another skeleton (merge.h). A sword has one bone, and
// the place of the hand is on it. That bone becomes the bone of the hand. A name of the
// sword that begins with its own bone then begins with the bone of the hand. Its lines go into the other text as they
// are.
//
// The slots and the images go first, where the body does not have them. The
// animations come after them, by their names
#include "cellularum_laboro/cellularum_laboro.h"
#include "edit_internal.h"
#include "merge_internal.h"
#include "skeleton_word.h"

// A thing on its way to a bone: the values of the merge, the two skeletons, and the two names of its bone. `text` takes
// the lines
typedef struct
{
    const Reddo2dMergeCfg *args;
    const Reddo2dSkeleton *into;
    const Reddo2dSkeleton *from;
    const char *own;
    embed_word own_length;
    VerbaLinea *text;
} Onto;

// the lines of `walk` from its place to before the line `line`, as they are
static void onto_lines_put(MergeWalk *walk, VerbaLinea *text, unsigned int line)
{
    const unsigned int from = walk->at;
    merge_walked(walk, line);
    (void)mmgr_line_put_n(text, walk->text.text + from, walk->at - from);
    if ((walk->at > from) && (walk->text.text[walk->at - 1u] != '\n'))
    {
        mmgr_line_ch(text, '\n');
    }
}

// 1 where the chain at `chain`, with `left` bytes to the end of its text, begins with the bone of the thing
static int onto_begins(const Onto *onto, const char *chain, embed_word left)
{
    return (left > onto->own_length) &&
           EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = chain, .other = onto->own, .other_len = onto->own_length,
                      .cap = left) &&
           (chain[onto->own_length] == '.');
}

// The lines `first` to `last` of the thing with the bone of the hand in place of its own one. The chain of a line is at
// its start, or after its first word
static void onto_renamed_put(const Onto *onto, unsigned int first, unsigned int last)
{
    MergeWalk walk = {.text = onto->args->from, .at = 0u, .line = 1u};
    merge_walked(&walk, first);
    while ((walk.line <= last) && (walk.at < walk.text.length))
    {
        const char *const line = walk.text.text + walk.at;
        const unsigned int from = walk.at;
        merge_walked(&walk, walk.line + 1u);
        const embed_word length = walk.at - from;
        const char *const blank = EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = line, .cap = length, .byte = ' ');
        // the blank lies inside the line
        const embed_word word = (blank != EMBED_NULL) ? ((embed_word)(blank - line) + 1u) : 0u;
        const embed_word at = onto_begins(onto, line, length) ? 0u : word;
        const int renames = onto_begins(onto, line + at, length - at);
        (void)mmgr_line_put_n(onto->text, line, renames ? at : 0u);
        mmgr_line_put(onto->text, renames ? onto->args->onto : "");
        const embed_word kept = renames ? (at + onto->own_length) : 0u;
        (void)mmgr_line_put_n(onto->text, line + kept, length - kept);
        if (line[length - 1u] != '\n')
        {
            mmgr_line_ch(onto->text, '\n');
        }
    }
}

// 1 where the body has the `slot` `name` of the thing on the bone of the hand
static int onto_slot_held(const Onto *onto, const char *name)
{
    char chain[REDDO2D_CHAIN_BYTES];
    VerbaLinea line = mmgr_line_over(chain, EMBED_SIZEOF(chain));
    mmgr_line_put(&line, onto->args->onto);
    mmgr_line_put(&line, name + onto->own_length);
    int held = mmgr_line_finish(&line) == 0u;
    for (unsigned int at = 0u; !held && (at < onto->into->count.slots); at += 1u)
    {
        held = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = onto->into->slots[at].name, .other = chain,
                          .cap = REDDO2D_CHAIN_BYTES) != 0;
    }
    return held;
}

// The name of the skin `skin` of the thing in the body. The skin `default` gets the name of the thing, and it is then
// apart from the body
static const char *onto_skin_name(const Onto *onto, unsigned int skin)
{
    const char *const name = onto->from->skins[skin].name;
    const int plain = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = skeleton_word(SKELETON_WORD_DEFAULT),
                                 .cap = REDDO2D_CHAIN_BYTES) != 0;
    return plain ? onto->from->name : name;
}

// the skins of the thing that the body does not have
static void onto_skins_put(const Onto *onto)
{
    for (unsigned int skin = 0u; skin < onto->from->count.skins; skin += 1u)
    {
        const char *const name = onto_skin_name(onto, skin);
        int held = 0;
        for (unsigned int at = 0u; !held && (at < onto->into->count.skins); at += 1u)
        {
            held = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = onto->into->skins[at].name, .other = name,
                              .cap = REDDO2D_CHAIN_BYTES) != 0;
        }
        if (!held)
        {
            skeleton_statement_put(onto->text, SKELETON_RULES_SKIN);
            mmgr_line_put(onto->text, name);
            mmgr_line_ch(onto->text, '\n');
            onto_renamed_put(onto, onto->from->skins[skin].line + 1u, onto->from->skins[skin].end_line);
        }
    }
}

// The text of the body with the slots and the skins of the thing
static void onto_body_put(const Onto *onto)
{
    MergeWalk walk = {.text = onto->args->into, .at = 0u, .line = 1u};
    const unsigned int skins = edit_skin_line(onto->into);
    onto_lines_put(&walk, onto->text, edit_slot_line(onto->into));
    for (unsigned int slot = 0u; slot < onto->from->count.slots; slot += 1u)
    {
        if (!onto_slot_held(onto, onto->from->slots[slot].name))
        {
            onto_renamed_put(onto, onto->from->slots[slot].line, onto->from->slots[slot].line);
        }
    }
    // a line past the last one is the end of the text
    onto_lines_put(&walk, onto->text, (skins != 0u) ? skins : 0xffffffffu);
    onto_skins_put(onto);
    onto_lines_put(&walk, onto->text, 0xffffffffu);
}

// the bytes of `text` as the text of a merge. 1, or 0 where it has no room
static int onto_text_read(PlatformText *text, Reddo2dMergeText *out)
{
    const char *const bytes = platform_text_bytes(text);
    const unsigned long long size = platform_text_size(text);
    const int fits = (bytes != EMBED_NULL) && (size < REDDO2D_FILE_BYTES);
    // the size is under REDDO2D_FILE_BYTES, which an unsigned int holds
    *out = fits ? (Reddo2dMergeText){bytes, (unsigned int)size} : (Reddo2dMergeText){"", 0u};
    return fits;
}

// 1 where the animation `animation` of the thing has keys for its one bone alone. The bars of a thing stay out of the
// body, and an animation that turns them goes on a body by its views (turn_thing.c)
static int onto_flat(const Onto *onto, const Reddo2dAnimation *animation)
{
    int flat = 1;
    for (unsigned int at = 0u; flat && (at < animation->keys); at += 1u)
    {
        const unsigned int target = onto->from->keys[animation->first_key + at].target;
        flat = (REDDO2D_SKELETON_KIND(target) != REDDO2D_SKELETON_BONE) || (REDDO2D_SKELETON_INDEX(target) == 0u);
    }
    return flat;
}

// 1 where each bone of the thing `skeleton` but the first is a bar
static int onto_thing_is(const Reddo2dSkeleton *skeleton)
{
    int thing = skeleton->count.bones != 0u;
    for (unsigned int bone = 1u; thing && (bone < skeleton->count.bones); bone += 1u)
    {
        thing = skeleton->bones[bone].value[REDDO2D_BONE_BAR] != 0.0;
    }
    return thing;
}

// The text of the body `body` with the animations of the thing onto the text of the merge. One whose name the body has
// stays out, or takes the place of that one in its own lines
static unsigned int onto_animations_put(const Onto *onto, const Reddo2dMergeText *body)
{
    const Reddo2dMergeCfg *const args = onto->args;
    for (unsigned int at = 0u; at < args->names; at += 1u)
    {
        const unsigned int named = merge_found(onto->from, args->names_read[at]);
        const int known = named < onto->from->count.animations;
        if (!known || !onto_flat(onto, &onto->from->animations[named]))
        {
            *args->refused_out = REDDO2D_MERGE_FROM;
            return known ? REDDO2D_RANGE : REDDO2D_NAME_UNKNOWN;
        }
    }
    MergeRead read;
    unsigned int answer = merge_read(body, args->owner, &read, args->line_out);
    const Reddo2dSkeleton *const own = &read.skeleton;
    Onto to = *onto;
    to.text = &args->text_out->line;
    MergeWalk walk = {.text = *body, .at = 0u, .line = 1u};
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < own->count.animations); at += 1u)
    {
        const unsigned int other = merge_found(onto->from, own->animations[at].name);
        if ((other >= onto->from->count.animations) || !merge_picks(args, own->animations[at].name) ||
            !onto_flat(onto, &onto->from->animations[other]))
        {
            continue;
        }
        args->counts_out->kept += args->replaces ? 0u : 1u;
        if (args->replaces)
        {
            onto_lines_put(&walk, to.text, own->animations[at].line);
            onto_renamed_put(&to, onto->from->animations[other].line, onto->from->animations[other].end_line);
            merge_walked(&walk, own->animations[at].end_line + 1u);
            args->counts_out->replaced += 1u;
        }
    }
    onto_lines_put(&walk, to.text, 0xffffffffu);
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < onto->from->count.animations); at += 1u)
    {
        const Reddo2dAnimation *const other = &onto->from->animations[at];
        if (merge_picks(args, other->name) && onto_flat(onto, other) &&
            (merge_found(own, other->name) >= own->count.animations))
        {
            onto_renamed_put(&to, other->line, other->end_line);
            args->counts_out->added += 1u;
        }
    }
    merge_read_ended(&read, args->owner);
    // the new text reads whole, or the merge is a refusal
    Reddo2dMergeText whole;
    if ((answer == REDDO2D_READ) && !onto_text_read(args->text_out, &whole))
    {
        answer = REDDO2D_NO_CELL;
    }
    if (answer == REDDO2D_READ)
    {
        answer = merge_read(&whole, args->owner, &read, args->line_out);
        merge_read_ended(&read, args->owner);
    }
    // a line of a text that the call made is a line of no file
    *args->line_out = 0u;
    return answer;
}

unsigned int merge_onto(const Reddo2dMergeCfg *args)
{
    MergeRead into;
    MergeRead from = {.cell = EMBED_NULL};
    unsigned int answer = merge_read(&args->into, args->owner, &into, args->line_out);
    if (answer == REDDO2D_READ)
    {
        const unsigned int place =
            EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = &into.skeleton, .name = args->onto);
        const int bone = (place != REDDO2D_NONE) && (REDDO2D_SKELETON_KIND(place) == REDDO2D_SKELETON_BONE);
        answer = bone ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
    }
    if (answer == REDDO2D_READ)
    {
        answer = merge_read(&args->from, args->owner, &from, args->line_out);
        // a thing with more bones, which are no bars, is a body of its own
        answer = ((answer == REDDO2D_READ) && !onto_thing_is(&from.skeleton)) ? REDDO2D_RANGE : answer;
        *args->refused_out = (answer != REDDO2D_READ) ? REDDO2D_MERGE_FROM : REDDO2D_MERGE_INTO;
    }
    if (answer == REDDO2D_READ)
    {
        PlatformText body;
        platform_text_begun(&body, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        const char *const own = from.skeleton.bones[0].name;
        const Onto onto = {.args = args,
                           .into = &into.skeleton,
                           .from = &from.skeleton,
                           .own = own,
                           .own_length =
                               EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = own, .cap = REDDO2D_CHAIN_BYTES),
                           .text = &body.line};
        onto_body_put(&onto);
        Reddo2dMergeText whole;
        answer = onto_text_read(&body, &whole) ? onto_animations_put(&onto, &whole) : REDDO2D_NO_CELL;
        platform_text_ended(&body);
    }
    merge_read_ended(&from, args->owner);
    merge_read_ended(&into, args->owner);
    return answer;
}
