// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// spine_write.c: the walk of a skeleton for its export to Spine. It gives each bone and each `slot` its name first.
// Then it writes the head, the bones, the `slot` records, the constraints (spine_write_constraint.c), the skins and the
// events. Each record of the skeleton becomes a source, and the rows of the ruleset take its values
// (spine_write_row.c). The animations come last (spine_write_animation.c)
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "pose_internal.h"
#include "spine_internal.h"
#include "spine_write_internal.h"

// The numbers of the head: x, the bottom of the box, its sides, the frames in a second, and the scale of reference. The
// last two are whether the editor shows the images and plays the audio. The box of Spine has its place at its bottom,
// as y goes up there
#define SPINE_HEAD_VALUES 8u
static const StatementKey s_head_keys[SPINE_HEAD_VALUES] = {{"x", 0u, STATEMENT_NUMBER, 0u},
                                                            {"bottom", 1u, STATEMENT_NUMBER, 0u},
                                                            {"width", 2u, STATEMENT_NUMBER, 0u},
                                                            {"height", 3u, STATEMENT_NUMBER, 0u},
                                                            {"fps", 4u, STATEMENT_NUMBER, 0u},
                                                            {"referenceScale", 5u, STATEMENT_NUMBER, 0u},
                                                            {"imagesEnabled", 6u, STATEMENT_TRUTH, 0u},
                                                            {"audioEnabled", 7u, STATEMENT_TRUTH, 0u}};

// each value of a row given
#define SPINE_GIVEN_EACH 0xffffffffu

// The text at the place and the length `text` of the text of the skeleton under the key `key`
static SpineWriteText spine_placed(const SpineWrite *write, const char *key, const unsigned int *text)
{
    return (SpineWriteText){.key = key, .text = write->skeleton->strings + text[0], .length = text[1]};
}

// each byte `from` of the terminated `text` put as `to`, each found by a jump to it
static void spine_changed(char *text, char from, char to)
{
    char *found = text;
    while (found != EMBED_NULL)
    {
        // the text has REDDO2D_CHAIN_BYTES bytes, and each byte found lies inside it
        const embed_word left = REDDO2D_CHAIN_BYTES - (embed_word)(found - text);
        const char *const next =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = found, .cap = left, .byte = (embed_u8)from);
        found = (next != EMBED_NULL) ? (text + (next - text)) : EMBED_NULL;
        if (found != EMBED_NULL)
        {
            *found = to;
        }
    }
}

// The signs `%2e` and `%25` of the link `name` as a dot and as a `%`, as the import put them (spine.c)
static void spine_link_read(char *name)
{
    char read[REDDO2D_CHAIN_BYTES];
    VerbaLinea line = mmgr_line_over(read, EMBED_SIZEOF(read));
    // a name is below REDDO2D_CHAIN_BYTES bytes
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    embed_word at = 0u;
    while (at < length)
    {
        const embed_word plain =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = name + at, .cap = length - at, .other = "%");
        (void)mmgr_line_put_n(&line, name + at, plain);
        at += plain;
        const embed_bool two = ((at + 2u) < length) && (name[at + 1u] == '2');
        const embed_bool dot = two && (name[at + 2u] == 'e');
        const embed_bool sign = two && (name[at + 2u] == '5');
        mmgr_line_put(&line, dot ? "." : ((at < length) ? "%" : ""));
        at += (dot || sign) ? 3u : ((at < length) ? 1u : 0u);
    }
    // the name that a read gives is no longer than the link
    const embed_word whole = mmgr_line_finish(&line);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = name, .val = 0, .bytes = REDDO2D_CHAIN_BYTES);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = name, .src = read, .bytes = whole);
}

// The last `links` links of `chain` into `name`, with a `-` for each dot between them. The answer is 1 where the chain
// has more links before them, else 0
static int spine_name_cut(const char *chain, unsigned int links, char *name)
{
    // a chain is below REDDO2D_CHAIN_BYTES bytes
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = chain, .cap = REDDO2D_CHAIN_BYTES);
    unsigned int from = length;
    int more = 1;
    for (unsigned int link = 0u; more && (link < links); link += 1u)
    {
        const char *const dot = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = chain, .cap = from, .byte = '.');
        more = dot != EMBED_NULL;
        // the dot lies inside the chain, and the next find ends before it
        from = more ? (unsigned int)(dot - chain) : 0u;
    }
    const unsigned int first = more ? (from + 1u) : 0u;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = name, .val = 0, .bytes = REDDO2D_CHAIN_BYTES);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = name, .src = chain + first, .bytes = length - first);
    spine_changed(name, '.', '-');
    spine_link_read(name);
    return more;
}

// the order of two names by their bytes, then by the places of their records
static int spine_name_order(const void *left, const void *right)
{
    const SpineName *const one = (const SpineName *)left;
    const SpineName *const other = (const SpineName *)right;
    const embed_iword names =
        EMBED_CALL(memor.cmp, MemoriaCfg, .src = one->name, .other = other->name, .bytes = REDDO2D_CHAIN_BYTES);
    return (names != 0) ? ((names < 0) ? -1 : 1)
                        : ((one->place < other->place) ? -1 : ((one->place > other->place) ? 1 : 0));
}

// The chain of the bone or of the `slot` at `place`
static const char *spine_chain(const Reddo2dSkeleton *skeleton, int bone, unsigned int place)
{
    return bone ? skeleton->bones[place].name : skeleton->slots[place].name;
}

// The names of the `count` bones or `slot` records into `names`, in the order of the skeleton. `sorted` has the same
// room. Each name begins as the last link of its chain. Each name that another record has takes one more link, until no
// two are the same. The answer is REDDO2D_READ, REDDO2D_NO_CELL, or REDDO2D_TWICE where the whole chains give one name
static unsigned int spine_names_found(SpineWrite *write, int bone, SpineName *names, SpineName *sorted,
                                      unsigned int count, const CellOwner *owner)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        names[at].links = 1u;
        names[at].place = at;
    }
    for (;;)
    {
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            (void)spine_name_cut(spine_chain(write->skeleton, bone, at), names[at].links, names[at].name);
        }
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = sorted, .src = names,
                   .bytes = (embed_word)count * EMBED_SIZEOF(SpineName));
        if (statement_sorted(sorted, count, EMBED_SIZEOF(SpineName), spine_name_order, owner) == REDDO2D_NONE)
        {
            return REDDO2D_NO_CELL;
        }
        int twice = 0;
        int longer = 0;
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            const int before =
                (at != 0u) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = sorted[at].name, .other = sorted[at - 1u].name,
                                          .bytes = REDDO2D_CHAIN_BYTES) == 0);
            const int after =
                ((at + 1u) < count) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = sorted[at].name,
                                                   .other = sorted[at + 1u].name, .bytes = REDDO2D_CHAIN_BYTES) == 0);
            if (before || after)
            {
                char name[REDDO2D_CHAIN_BYTES];
                SpineName *const record = &names[sorted[at].place];
                const int more = spine_name_cut(spine_chain(write->skeleton, bone, record->place), record->links, name);
                record->links += more ? 1u : 0u;
                write->line =
                    bone ? write->skeleton->bones[record->place].line : write->skeleton->slots[record->place].line;
                twice = 1;
                longer = longer || more;
            }
        }
        if (!twice || !longer)
        {
            return twice ? REDDO2D_TWICE : REDDO2D_READ;
        }
    }
}

// The version of the head: the one of the export of Spine that the skeleton comes from, where it is a version of the
// ruleset. Else it is that of the ruleset
const char *spine_version_whole(const SpineWrite *write)
{
    const char *const own = write->skeleton->spine;
    const char *const version = write->rules->version;
    const unsigned int length = spine_write_length(version);
    const int begins =
        EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = own, .other = version, .cap = REDDO2D_CHAIN_BYTES) ? 1 : 0;
    return (begins && (own[length] == '.')) ? own : version;
}

// The build of a beta version of the head, the number after its second dot. A release, and a version of the ruleset, is
// past each build
unsigned int spine_build_found(const SpineWrite *write)
{
    const char *const own = spine_version_whole(write);
    const unsigned int length = spine_write_length(write->rules->version);
    const char *end = EMBED_NULL;
    if (own[length] != '.')
    {
        return REDDO2D_NONE;
    }
    const embed_word build = EMBED_CALL(cellul.to_ulong, TransfiguroCfg, .src = &own[length + 1u], .end = &end);
    // a release counts from 0 again, and it comes after each beta
    const int beta =
        EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = end, .other = "-beta", .cap = REDDO2D_CHAIN_BYTES) ? 1 : 0;
    // the bound comes first, and thus the cast holds the build
    return (beta && (build < REDDO2D_NONE)) ? (unsigned int)build : REDDO2D_NONE;
}

// The suffix that the import gives a `slot` with the name of a child bone taken off each name of `names`, of the
// `count` slots. Spine has the names of the slots apart from those of the bones. A name that another `slot` has keeps
// its suffix
static void spine_slots_bared(const SpineWrite *write, SpineName *names, unsigned int count)
{
    const Reddo2dSkeleton *const skeleton = write->skeleton;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        SpineName bared = names[at];
        char chain[REDDO2D_CHAIN_BYTES];
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = chain, .src = skeleton->slots[at].name, .bytes = REDDO2D_CHAIN_BYTES);
        if (!spine_slot_bared(bared.name) || !spine_slot_bared(chain))
        {
            continue;
        }
        const unsigned int bone = EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = skeleton,
                                             .name = chain, .scopes = REDDO2D_SCOPE_BIT(REDDO2D_SCOPE_CHAIN));
        int alone = (bone != REDDO2D_NONE) && (REDDO2D_SKELETON_KIND(bone) == REDDO2D_SKELETON_BONE);
        for (unsigned int other = 0u; alone && (other < count); other += 1u)
        {
            alone = EMBED_CALL(memor.cmp, MemoriaCfg, .src = names[other].name, .other = bared.name,
                               .bytes = REDDO2D_CHAIN_BYTES) != 0;
        }
        names[at] = alone ? bared : names[at];
    }
}

// The head, whose `y` is the bottom of the box
static void spine_head_put(SpineWrite *write)
{
    const Reddo2dSkeleton *const skeleton = write->skeleton;
    const unsigned int record = spine_write_record(write, "head", EMBED_NULL, EMBED_NULL);
    if (record == REDDO2D_NONE)
    {
        return;
    }
    double values[SPINE_HEAD_VALUES] = {skeleton->x,
                                        skeleton->y + skeleton->height,
                                        skeleton->width,
                                        skeleton->height,
                                        skeleton->fps,
                                        skeleton->reference_scale,
                                        (double)skeleton->images_enabled,
                                        (double)skeleton->audio_enabled};
    SpineSource source = {
        .keys = s_head_keys,
        .keys_count = SPINE_HEAD_VALUES,
        .value = values,
        .given = SPINE_GIVEN_EACH,
        .texts = {spine_write_named("hash", skeleton->hash), spine_write_named("spine", spine_version_whole(write)),
                  spine_write_named("images", skeleton->images), spine_write_named("audio", skeleton->audio)}};
    source.texts[2].emptied = (skeleton->emptied & REDDO2D_HEAD_IMAGES) != 0u;
    source.texts[3].emptied = (skeleton->emptied & REDDO2D_HEAD_AUDIO) != 0u;
    // the frames in a second go out where the text gives them, and a head with no size has no place
    const int sized = (skeleton->emptied & REDDO2D_HEAD_SIZE) == 0u;
    for (unsigned int at = 0u; !sized && (at < 4u); at += 1u)
    {
        values[at] = 0.0;
    }
    source.forced = ((skeleton->emptied & REDDO2D_HEAD_FPS) != 0u) ? (1u << 4u) : 0u;
    // a version whose row of x has no default has no place in its heads
    const unsigned int across =
        EMBED_CALL(reddo2d_rules.found, Reddo2dRulesCfg, .rules_read = write->rules, .record = record, .key = "x");
    const int placed = (across != REDDO2D_NONE) && (write->rules->rules[across].defaulted != 0u);
    source.absent = placed ? 0u : 3u;
    spine_write_opened(write, write->rules->records[record].at, '{');
    spine_write_record_put(write, record, &source);
    spine_write_closed(write, '}');
}

// The bones, each with its parent
static void spine_bones_put(SpineWrite *write)
{
    const Reddo2dSkeleton *const skeleton = write->skeleton;
    const unsigned int record = spine_write_record(write, "bone", EMBED_NULL, EMBED_NULL);
    if (record == REDDO2D_NONE)
    {
        return;
    }
    SpineSource source = {.given = 0u};
    source.keys = skeleton_record_keys(REDDO2D_SKELETON_BONE, 0u, &source.keys_count);
    spine_write_opened(write, write->rules->records[record].at, '[');
    for (unsigned int at = 0u; (write->answer == REDDO2D_READ) && (at < skeleton->count.bones); at += 1u)
    {
        const Reddo2dBone *const bone = &skeleton->bones[at];
        const int rooted = bone->parent == REDDO2D_NONE;
        write->line = bone->line;
        source.value = bone->value;
        source.given = bone->given;
        source.texts[0] = spine_write_named("chain", write->bones[at].name);
        source.texts[1] = spine_write_named("parent", rooted ? "" : write->bones[bone->parent].name);
        source.texts[2] = spine_write_named("icon", bone->icon);
        spine_write_opened(write, EMBED_NULL, '{');
        spine_write_record_put(write, record, &source);
        spine_write_closed(write, '}');
    }
    spine_write_closed(write, ']');
}

// The `slot` records, each with its bone
static void spine_slots_put(SpineWrite *write)
{
    const Reddo2dSkeleton *const skeleton = write->skeleton;
    const unsigned int record = spine_write_record(write, "slot", EMBED_NULL, EMBED_NULL);
    if ((record == REDDO2D_NONE) || (skeleton->count.slots == 0u))
    {
        return;
    }
    SpineSource source = {.given = 0u};
    source.keys = skeleton_record_keys(REDDO2D_SKELETON_SLOT, 0u, &source.keys_count);
    spine_write_opened(write, write->rules->records[record].at, '[');
    for (unsigned int at = 0u; (write->answer == REDDO2D_READ) && (at < skeleton->count.slots); at += 1u)
    {
        const Reddo2dSlot *const slot = &skeleton->slots[at];
        write->line = slot->line;
        source.value = slot->value;
        source.given = slot->given;
        source.texts[0] = spine_write_named("chain", write->slots[at].name);
        source.texts[1] = spine_write_named("bone", write->bones[slot->bone].name);
        source.texts[2] = spine_write_named("attachment", slot->attachment);
        spine_write_opened(write, EMBED_NULL, '{');
        spine_write_record_put(write, record, &source);
        spine_write_closed(write, '}');
    }
    spine_write_closed(write, ']');
}

// The numbers of the list of `count` numbers from `first` under the key `key`
static SpineWriteList spine_listed(const SpineWrite *write, const char *key, unsigned int first, unsigned int count)
{
    return (SpineWriteList){.key = key, .numbers = &write->skeleton->numbers[first], .count = count};
}

// The `lengths` of the path `path` into `lengths`, measured in the setup pose. A path of constant speed can have none
// in the text, and each version of Spine takes one for each knot. The first of those paths makes the pose
static void spine_path_measured(SpineWrite *write, const Reddo2dAttachment *path, float *lengths)
{
    const Reddo2dSkeleton *const skeleton = write->skeleton;
    if (write->pose == EMBED_NULL)
    {
        write->pose = (Reddo2dPose *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(Reddo2dPose), write->owner);
        spine_write_refused(write, write->pose == EMBED_NULL, REDDO2D_NO_CELL);
        if (write->pose == EMBED_NULL)
        {
            return;
        }
        EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = write->pose,
                   .skin = REDDO2D_NONE, .every_bone = 1u);
        EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = write->pose);
    }
    float places[2u * REDDO2D_PATH_VERTICES];
    // the place of an attachment in its table is below REDDO2D_ATTACHMENTS
    write->pose->slots[path->slot].attachment = (unsigned int)(path - skeleton->attachments);
    if (EMBED_CALL(reddo2d_pose.vertices, Reddo2dPoseCfg, .pose_read = write->pose, .slot = path->slot,
                   .positions_out = places, .room = 2u * REDDO2D_PATH_VERTICES) != 0u)
    {
        pose_path_lengths(places, path->vertices, path->value[REDDO2D_ATTACHMENT_CLOSED] != 0.0, lengths);
    }
}

// The sequence of the attachment whose source is `source`, as the member of its record
static void spine_sequence_put(SpineWrite *write, const SpineSource *source)
{
    const unsigned int images = spine_write_record(write, "sequence", EMBED_NULL, EMBED_NULL);
    if (images == REDDO2D_NONE)
    {
        return;
    }
    // the keys of the attachment that are no part of the sequence have no row in its record
    SpineSource own = *source;
    own.extra_key[0] = EMBED_NULL;
    own.extra_key[1] = EMBED_NULL;
    const Reddo2dRuleRecord *const rows = &write->rules->records[images];
    spine_write_opened(write, rows->at, '{');
    spine_write_rows(write, rows->first_rule, rows->rules, &own);
    spine_write_closed(write, '}');
}

// The count of the first vertices of `attachment` that go out with no weight. The text gives how many the file had, and
// such a vertex has a weight of 1 on the bone of its `slot` alone. A vertex that an edit gave another weight ends them
static unsigned int spine_leading_found(const Reddo2dSkeleton *skeleton, const Reddo2dAttachment *attachment)
{
    // the read of the skeleton holds the count to the vertices
    const unsigned int most =
        (attachment->weighted != 0u) ? (unsigned int)attachment->value[REDDO2D_ATTACHMENT_UNWEIGHTED] : 0u;
    const float *const number = &skeleton->numbers[attachment->first_number];
    const unsigned int *const link = &skeleton->links[attachment->first_link];
    const unsigned int bone = skeleton->slots[attachment->slot].bone;
    unsigned int count = 0u;
    // a vertex of one bone has its count, x, y and the weight
    while ((count < most) && (number[4u * count] == 1.0f) && (number[(4u * count) + 3u] == 1.0f) &&
           (REDDO2D_SKELETON_INDEX(link[count]) == bone))
    {
        count += 1u;
    }
    return count;
}

// The attachment `attachment` as the member of its name
static void spine_attachment_put(SpineWrite *write, const Reddo2dAttachment *attachment)
{
    const unsigned int type = attachment->type;
    const char *const word = skeleton_words()[SKELETON_WORDS_TYPE].words[type];
    write->line = attachment->line;
    const unsigned int record = spine_write_record(write, "attachment", EMBED_NULL, word);
    if (record == REDDO2D_NONE)
    {
        return;
    }
    const int imaged = (type == REDDO2D_ATTACHMENT_REGION) || (type == REDDO2D_ATTACHMENT_MESH) ||
                       (type == REDDO2D_ATTACHMENT_LINKEDMESH);
    const int mesh = type == REDDO2D_ATTACHMENT_MESH;
    const int path = type == REDDO2D_ATTACHMENT_PATH;
    const int listed =
        mesh || path || (type == REDDO2D_ATTACHMENT_BOUNDINGBOX) || (type == REDDO2D_ATTACHMENT_CLIPPING);
    const int sequence = imaged && ((attachment->given & (1u << REDDO2D_ATTACHMENT_SEQUENCE_COUNT)) != 0u);
    // the name of an image in Spine has a slash for each dot of its chain
    char image[REDDO2D_CHAIN_BYTES];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = image, .src = attachment->path, .bytes = REDDO2D_CHAIN_BYTES);
    spine_changed(image, '.', '/');
    // the image of an attachment is that of its own name, else that of its name in the skin
    const SpineWriteText named = imaged ? spine_placed(write, "name", &attachment->text[2u * REDDO2D_LINKED_NAME])
                                        : (SpineWriteText){.key = EMBED_NULL};
    char imaged_name[REDDO2D_CHAIN_BYTES];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = imaged_name, .src = attachment->name, .bytes = REDDO2D_CHAIN_BYTES);
    if (named.length != 0u)
    {
        // the text of a name is a word of the skeleton, and the bound holds one past it
        const unsigned int length = (named.length < REDDO2D_CHAIN_BYTES) ? named.length : (REDDO2D_CHAIN_BYTES - 1u);
        EMBED_CALL(memor.set, MemoriaCfg, .dst = imaged_name, .val = 0, .bytes = REDDO2D_CHAIN_BYTES);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = imaged_name, .src = named.text, .bytes = length);
    }
    const int own =
        EMBED_CALL(memor.cmp, MemoriaCfg, .src = image, .other = imaged_name, .bytes = REDDO2D_CHAIN_BYTES) == 0;
    const int ended = (type == REDDO2D_ATTACHMENT_CLIPPING) && (attachment->end_slot != REDDO2D_NONE);
    // the image of an attachment, or the last `slot` that a clip covers
    const char *const linked = (imaged && !own) ? image : (ended ? write->slots[attachment->end_slot].name : "");
    // the name of a `slot` in Spine is not its chain
    const Reddo2dAttachment *const parent =
        (type == REDDO2D_ATTACHMENT_LINKEDMESH) ? &write->skeleton->attachments[attachment->parent] : attachment;
    const char *const across = (parent->slot != attachment->slot) ? write->slots[parent->slot].name : "";
    const int ruled = EMBED_CALL(reddo2d_rules.found, Reddo2dRulesCfg, .rules_read = write->rules, .record = record,
                                 .key = "slot") != REDDO2D_NONE;
    if ((across[0] != '\0') && !ruled)
    {
        // a version before 4.3 finds the mesh of a linked mesh in its own `slot`
        spine_write_lost(write, "attachment", "slot");
        return;
    }
    const int parted = EMBED_CALL(reddo2d_rules.found, Reddo2dRulesCfg, .rules_read = write->rules, .record = record,
                                  .key = "weighted") != REDDO2D_NONE;
    const unsigned int leading = parted ? spine_leading_found(write->skeleton, attachment) : 0u;
    SpineSource source = {.value = attachment->value,
                          .given = attachment->given,
                          .extra_key = {"count", "weighted"},
                          .extra = {(double)attachment->vertices,
                                    (attachment->weighted != 0u) ? (double)(attachment->vertices - leading) : 0.0},
                          .leading = leading,
                          .texts = {spine_write_named("type", word), spine_write_named(imaged ? "path" : "end", linked),
                                    spine_placed(write, "parent", &attachment->text[2u * REDDO2D_LINKED_PARENT]),
                                    spine_placed(write, "skin", &attachment->text[2u * REDDO2D_LINKED_SKIN]),
                                    spine_write_named("slot", across), named},
                          .weighted = (attachment->weighted != 0u) ? attachment : EMBED_NULL,
                          .held = (attachment->shapes != 0u) ? "shape" : (sequence ? "sequence" : EMBED_NULL)};
    source.keys = skeleton_attachment_keys(type, &source.keys_count);
    if (listed)
    {
        source.lists[0] = spine_listed(write, "vertices", attachment->first_number, attachment->numbers);
        // the numbers of a vertex with weights go out with the places of its bones
        source.lists[0].numbers = (attachment->weighted != 0u) ? EMBED_NULL : source.lists[0].numbers;
    }
    if (mesh)
    {
        source.lists[1] = spine_listed(write, "uvs", attachment->first_uv, attachment->uvs);
        source.lists[2] = spine_listed(write, "triangles", attachment->first_triangle, attachment->triangles);
        source.lists[3] = (attachment->edges != 0u)
                              ? spine_listed(write, "edges", attachment->first_edge, attachment->edges)
                              : (SpineWriteList){.key = EMBED_NULL};
    }
    float lengths[REDDO2D_PATH_VERTICES / 3u] = {0.0f};
    if (path)
    {
        source.lists[1] = spine_listed(write, "lengths", attachment->first_length, attachment->lengths);
        if (attachment->lengths == 0u)
        {
            spine_path_measured(write, attachment, lengths);
            source.lists[1] =
                (SpineWriteList){.key = "lengths", .numbers = lengths, .count = attachment->vertices / 3u};
        }
    }
    source.nested = sequence ? spine_sequence_put : EMBED_NULL;
    if (sequence && (spine_write_record(write, "sequence", EMBED_NULL, EMBED_NULL) == REDDO2D_NONE))
    {
        source.nested = EMBED_NULL;
    }
    spine_write_opened(write, attachment->name, '{');
    spine_write_record_put(write, record, &source);
    spine_write_closed(write, '}');
}

// The skins, each with the attachments of each `slot`. A ruleset with no name of a skin in its record has the skins as
// the members of an object, each with its `slot` records alone. The attachments go in the order of skin, `slot` and
// name, and a placeholder has no skin and comes after each of them
static void spine_skins_put(SpineWrite *write)
{
    const Reddo2dSkeleton *const skeleton = write->skeleton;
    const unsigned int record = spine_write_record(write, "skin", EMBED_NULL, EMBED_NULL);
    const unsigned int held = spine_write_record(write, "attachment", EMBED_NULL, EMBED_NULL);
    if ((record == REDDO2D_NONE) || (held == REDDO2D_NONE) || (skeleton->count.skins == 0u))
    {
        return;
    }
    const int listed = EMBED_CALL(reddo2d_rules.found, Reddo2dRulesCfg, .rules_read = write->rules, .record = record,
                                  .key = "chain") != REDDO2D_NONE;
    SpineOrderLine *const lines = spine_order_attachments(write);
    spine_write_refused(write, lines == EMBED_NULL, REDDO2D_NO_CELL);
    if (lines == EMBED_NULL)
    {
        return;
    }
    spine_write_opened(write, write->rules->records[record].at, listed ? '[' : '{');
    unsigned int at = 0u;
    for (unsigned int skin = 0u; (write->answer == REDDO2D_READ) && (skin < skeleton->count.skins); skin += 1u)
    {
        const unsigned int *const links = &skeleton->links[skeleton->skins[skin].first_link];
        const unsigned int count = skeleton->skins[skin].links;
        write->line = skeleton->skins[skin].line;
        const SpineSource source = {.texts = {spine_write_named("chain", skeleton->skins[skin].name)},
                                    .links = {{"bones", links, count},
                                              {"ik", links, count},
                                              {"transform", links, count},
                                              {"path", links, count},
                                              {"physics", links, count},
                                              {"slider", links, count}}};
        spine_write_opened(write, listed ? EMBED_NULL : skeleton->skins[skin].name, '{');
        if (listed)
        {
            spine_write_record_put(write, record, &source);
        }
        else if (count != 0u)
        {
            spine_write_lost(write, "skin", "bones");
        }
        const int filled = (at < skeleton->count.attachments) && (skeleton->attachments[at].skin == skin);
        if (filled && listed)
        {
            spine_write_opened(write, write->rules->records[held].at, '{');
        }
        unsigned int slot = REDDO2D_NONE;
        for (; (write->answer == REDDO2D_READ) && (at < skeleton->count.attachments) &&
               (skeleton->attachments[at].skin == skin);
             at += 1u)
        {
            const Reddo2dAttachment *const attachment = &skeleton->attachments[lines[at].place];
            if (attachment->slot != slot)
            {
                if (slot != REDDO2D_NONE)
                {
                    spine_write_closed(write, '}');
                }
                slot = attachment->slot;
                spine_write_opened(write, write->slots[slot].name, '{');
            }
            spine_attachment_put(write, attachment);
        }
        if (filled)
        {
            spine_write_closed(write, '}');
        }
        if (filled && listed)
        {
            spine_write_closed(write, '}');
        }
        spine_write_closed(write, '}');
    }
    spine_write_closed(write, listed ? ']' : '}');
    g_platform_guard->buf_release(lines, write->owner);
}

// The events, each as the member of its name
static void spine_events_put(SpineWrite *write)
{
    const Reddo2dSkeleton *const skeleton = write->skeleton;
    const unsigned int record = spine_write_record(write, "event", EMBED_NULL, EMBED_NULL);
    if ((record == REDDO2D_NONE) || (skeleton->count.events == 0u))
    {
        return;
    }
    SpineSource source = {.given = SPINE_GIVEN_EACH};
    source.keys = skeleton_record_keys(REDDO2D_SKELETON_EVENT, 0u, &source.keys_count);
    spine_write_opened(write, write->rules->records[record].at, '{');
    for (unsigned int at = 0u; (write->answer == REDDO2D_READ) && (at < skeleton->count.events); at += 1u)
    {
        const Reddo2dEvent *const event = &skeleton->events[at];
        write->line = event->line;
        source.value = event->value;
        source.texts[0] = spine_placed(write, "string", &event->text[2u * REDDO2D_EVENT_STRING]);
        source.texts[1] = spine_placed(write, "audio", &event->text[2u * REDDO2D_EVENT_AUDIO]);
        spine_write_opened(write, event->name, '{');
        spine_write_record_put(write, record, &source);
        spine_write_closed(write, '}');
    }
    spine_write_closed(write, '}');
}

unsigned int reddo2d_spine_written(const Reddo2dSpineWriteCfg *args)
{
    if (args->pretty)
    {
        return spine_write_laid(args);
    }
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    const unsigned long long size = reddo2d_shadow_size(args->text_out);
    const unsigned int bones = skeleton->count.bones;
    const unsigned int slots = skeleton->count.slots;
    const unsigned int most = (bones > slots) ? bones : slots;
    *args->line_out = 0u;
    // The names of the bones, the names of the `slot` records, and the room of their sort. The read holds the counts to
    // their bounds, and thus the bytes fit a size
    SpineName *const names = (SpineName *)g_platform_guard->temporary_buf_alloc(
        (((embed_word)bones + slots + most) * EMBED_SIZEOF(SpineName)) + 8u, args->owner);
    if (names == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    SpineWrite write = {.skeleton = skeleton,
                        .newest = args->newest_read,
                        .notes = (args->notes_out != EMBED_NULL) ? &args->notes_out->line : EMBED_NULL,
                        .data_format = args->data_format,
                        .essential = args->essential,
                        .rules = args->rules_read,
                        .whole = args->whole,
                        .out = &args->text_out->line,
                        .first = 1,
                        .bones = names,
                        .slots = names + bones,
                        .answer = REDDO2D_READ,
                        .owner = args->owner};
    SpineName *const sorted = names + bones + slots;
    write.answer = spine_names_found(&write, 1, names, sorted, bones, args->owner);
    write.answer = (write.answer == REDDO2D_READ)
                       ? spine_names_found(&write, 0, names + bones, sorted, slots, args->owner)
                       : write.answer;
    if (write.answer == REDDO2D_READ)
    {
        spine_slots_bared(&write, names + bones, slots);
        write.build = spine_build_found(&write);
        write.line = 0u;
        spine_write_opened(&write, EMBED_NULL, '{');
        spine_head_put(&write);
        spine_bones_put(&write);
        spine_slots_put(&write);
        spine_write_constraints(&write);
        spine_skins_put(&write);
        spine_events_put(&write);
        spine_write_animations(&write, args->owner);
        spine_write_closed(&write, '}');
    }
    if (write.pose != EMBED_NULL)
    {
        g_platform_guard->buf_release(write.pose, args->owner);
    }
    g_platform_guard->buf_release(names, args->owner);
    // the line of a text past its bound fills, and its bytes are then not whole
    const int whole = (write.answer != REDDO2D_READ) || mmgr_line_ok(write.out);
    *args->line_out = (whole && (write.answer != REDDO2D_READ) && (write.answer != REDDO2D_NO_CELL)) ? write.line : 0u;
    const unsigned int answer = whole ? write.answer : REDDO2D_TOO_LARGE;
    if (answer != REDDO2D_READ)
    {
        reddo2d_shadow_cut(args->text_out, size);
    }
    return answer;
}
