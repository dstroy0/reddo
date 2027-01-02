// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_statement.c: the statements of the first walk of a skeleton. These are the head, the records that declare a
// name, and the skins. A record takes its keys through its rules (skeleton_rules.c). The names of a record
// stay as text until the sort of the names, and skeleton_resolve.c finds what they name. The attachments of a skin
// and their bodies go to skeleton_attachment.c. The block of an animation goes by, and the second walk reads it
// (skeleton_animation.c)
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "skeleton_internal.h"

// One fact of the head, a row `key` of its record in the ruleset. The answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_head_read(Reddo2dSkeleton *skeleton, const StatementKey *key, StatementWord word)
{
    if (key->type == STATEMENT_TEXT)
    {
        char *const texts[SKELETON_HEAD_TEXTS] = {skeleton->images, skeleton->audio, skeleton->hash, skeleton->spine};
        const unsigned int images = (key->place == SKELETON_HEAD_IMAGES) ? REDDO2D_HEAD_IMAGES : 0u;
        const unsigned int bit = (key->place == SKELETON_HEAD_AUDIO) ? REDDO2D_HEAD_AUDIO : images;
        skeleton->emptied |= (word.length == 0u) ? bit : 0u;
        return (key->place < SKELETON_HEAD_TEXTS) ? statement_name_set(texts[key->place], word) : REDDO2D_UNKNOWN;
    }
    double value = 0.0;
    if (key->type == STATEMENT_TRUTH)
    {
        unsigned int *const truths[] = {&skeleton->images_enabled, &skeleton->audio_enabled, &skeleton->blend_amounts};
        // a place below the first truth wraps past the last one
        const unsigned int at = key->place - SKELETON_HEAD_IMAGES_ENABLED;
        const int known = at < (SKELETON_HEAD_VALUES - SKELETON_HEAD_IMAGES_ENABLED);
        const unsigned int answer = known ? statement_truth(word, &value) : REDDO2D_UNKNOWN;
        if (answer == REDDO2D_READ)
        {
            *truths[at] = (value != 0.0) ? 1u : 0u;
        }
        return answer;
    }
    double *const numbers[] = {&skeleton->x, &skeleton->y, &skeleton->fps, &skeleton->reference_scale};
    const int known = key->place < SKELETON_HEAD_IMAGES_ENABLED;
    const unsigned int answer = known ? statement_number(word, &value) : REDDO2D_UNKNOWN;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    *numbers[key->place] = value;
    const int rate = key->place == SKELETON_HEAD_FPS;
    skeleton->emptied |= rate ? REDDO2D_HEAD_FPS : 0u;
    return (rate && ((value < 1.0) || (value > 240.0))) ? REDDO2D_RANGE : REDDO2D_READ;
}

// The size of the head from its `count` words, the width and the height. The answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_size_read(Reddo2dSkeleton *skeleton, const StatementWord *words, unsigned int count)
{
    double width = 0.0;
    double height = 0.0;
    unsigned int answer = (count == 3u) ? statement_number(words[1], &width) : REDDO2D_WORD_COUNT;
    answer = (answer == REDDO2D_READ) ? statement_number(words[2], &height) : answer;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if ((width == 0.0) && (height == 0.0))
    {
        // a file of Spine can have no size, and the head then takes the one of its setup pose
        skeleton->emptied |= REDDO2D_HEAD_SIZE;
        return REDDO2D_READ;
    }
    skeleton->width = width;
    skeleton->height = height;
    return ((width <= 0.0) || (height <= 0.0)) ? REDDO2D_RANGE : REDDO2D_READ;
}

// The layout of the file of Spine, a count of columns or of members. The answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_layout_read(SkeletonRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dSkeleton *const skeleton = read->skeleton;
    double value[SKELETON_LAYOUTS] = {0.0, 0.0};
    unsigned int given = 0u;
    const StatementRecord record = statement_record(SKELETON_RULED(SKELETON_RULES_LAYOUT), value, &given);
    const unsigned int answer = (count == 3u)
                                    ? statement_keys_read(read->text, skeleton_words(), words + 1u, count - 1u, &record)
                                    : REDDO2D_WORD_COUNT;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const int columns = (given & (1u << SKELETON_LAYOUT_COLUMNS)) != 0u;
    const double first = value[columns ? SKELETON_LAYOUT_COLUMNS : (SKELETON_LAYOUTS - 1u)];
    // the bounds come first, and thus the cast holds the count
    const unsigned int most = ((first >= 0.0) && (first <= 1000.0)) ? (unsigned int)first : 0u;
    skeleton->layout_columns = columns ? most : 0u;
    skeleton->layout_members = columns ? 0u : most;
    return (most == 0u) ? REDDO2D_RANGE : REDDO2D_READ;
}

// A bone, a `slot` or an event, with its keys. The answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_record_read(SkeletonRead *read, unsigned int statement, const StatementWord *words,
                                         unsigned int count)
{
    Reddo2dSkeleton *const skeleton = read->skeleton;
    unsigned int answer = REDDO2D_READ;
    if (statement == SKELETON_RULES_BONE)
    {
        if (skeleton->count.bones == skeleton->room.bones)
        {
            return REDDO2D_TABLE_FULL;
        }
        Reddo2dBone *const bone = &skeleton->bones[skeleton->count.bones];
        EMBED_CALL(memor.set, MemoriaCfg, .dst = bone, .val = 0, .bytes = EMBED_SIZEOF(*bone));
        answer = statement_named(words, count, bone->name);
        StatementRecord record = statement_record(SKELETON_RULED(SKELETON_RULES_BONE), bone->value, &bone->given);
        record.name = bone->icon;
        bone->line = read->line;
        skeleton->count.bones += (answer == REDDO2D_READ) ? 1u : 0u;
        return (answer == REDDO2D_READ)
                   ? statement_keys_read(read->text, skeleton_words(), words + 2u, count - 2u, &record)
                   : answer;
    }
    if (statement == SKELETON_RULES_SLOT)
    {
        if (skeleton->count.slots == skeleton->room.slots)
        {
            return REDDO2D_TABLE_FULL;
        }
        Reddo2dSlot *const slot = &skeleton->slots[skeleton->count.slots];
        EMBED_CALL(memor.set, MemoriaCfg, .dst = slot, .val = 0, .bytes = EMBED_SIZEOF(*slot));
        answer = statement_named(words, count, slot->name);
        StatementRecord record = statement_record(SKELETON_RULED(SKELETON_RULES_SLOT), slot->value, &slot->given);
        record.name = slot->attachment;
        slot->line = read->line;
        skeleton->count.slots += (answer == REDDO2D_READ) ? 1u : 0u;
        return (answer == REDDO2D_READ)
                   ? statement_keys_read(read->text, skeleton_words(), words + 2u, count - 2u, &record)
                   : answer;
    }
    if (skeleton->count.events == skeleton->room.events)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dEvent *const event = &skeleton->events[skeleton->count.events];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = event, .val = 0, .bytes = EMBED_SIZEOF(*event));
    answer = statement_named(words, count, event->name);
    // an event that gives no volume plays its audio at the whole volume, as in Spine
    event->value[REDDO2D_EVENT_VOLUME] = skeleton_rules(SKELETON_RULES_EVENT)->defaults[REDDO2D_EVENT_VOLUME];
    unsigned int given = 0u;
    StatementRecord record = statement_record(SKELETON_RULED(SKELETON_RULES_EVENT), event->value, &given);
    record.text = event->text;
    event->line = read->line;
    skeleton->count.events += (answer == REDDO2D_READ) ? 1u : 0u;
    return (answer == REDDO2D_READ) ? statement_keys_read(read->text, skeleton_words(), words + 2u, count - 2u, &record)
                                    : answer;
}

// The map that the word `word` names, as the property of the target, a dot, and the property of the bones, into `map`.
// 1, or 0 for a word that names none
static int skeleton_map_named(StatementWord word, Reddo2dTransformMap *map)
{
    const StatementWords *const properties = &skeleton_words()[SKELETON_WORDS_PROPERTY];
    const char *const dot = (const char *)EMBED_CALL(memor.chr, MemoriaCfg, .src = word.text, .val = (unsigned char)'.',
                                                     .bytes = word.length);
    if (dot == EMBED_NULL)
    {
        return 0;
    }
    // the dot lies inside the word, which is below REDDO2D_STATEMENT bytes
    const unsigned int length = (unsigned int)(dot - word.text);
    const StatementWord from = {.text = word.text, .length = length};
    const StatementWord to = {.text = dot + 1, .length = word.length - length - 1u};
    return (statement_code(from, properties, &map->from) == REDDO2D_READ) &&
           (statement_code(to, properties, &map->to) == REDDO2D_READ);
}

// The four numbers of the word `word` of a map into `map`. The answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_map_read(StatementWord word, Reddo2dTransformMap *map)
{
    float *const numbers[SKELETON_MAP_NUMBERS] = {&map->from_offset, &map->offset, &map->max, &map->scale};
    StatementWord words[SKELETON_MAP_NUMBERS];
    unsigned int count = 0u;
    // a word past the numbers of a map would pass the table
    for (unsigned int at = 0u; at < word.length;)
    {
        at += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = word.text + at, .cap = word.length - at,
                                       .other = " \t");
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at,
                                                             .cap = word.length - at, .other = " \t");
        if ((length != 0u) && (count == SKELETON_MAP_NUMBERS))
        {
            return REDDO2D_WORD_COUNT;
        }
        if (length != 0u)
        {
            words[count] = (StatementWord){.text = word.text + at, .length = length};
            count += 1u;
        }
        at += length;
    }
    unsigned int answer = (count == SKELETON_MAP_NUMBERS) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < SKELETON_MAP_NUMBERS); at += 1u)
    {
        double number = 0.0;
        answer = statement_number(words[at], &number);
        // a place, a turn and a scale are far inside the range of a float
        *numbers[at] = (float)number;
    }
    return answer;
}

// The maps of the transform `constraint` from the `count` words `words` of its keys. The other words go to `left`, and
// their count to `left_count`. A map is a key with one word, and thus the list of the bones ends before it. The answer
// is REDDO2D_READ, or a refusal
static unsigned int skeleton_maps_read(const StatementWord *words, unsigned int count, Reddo2dConstraint *constraint,
                                       StatementWord *left, unsigned int *left_count)
{
    unsigned int answer = REDDO2D_READ;
    *left_count = 0u;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < count); at += 1u)
    {
        Reddo2dTransformMap map;
        if (!skeleton_map_named(words[at], &map))
        {
            left[*left_count] = words[at];
            *left_count += 1u;
            continue;
        }
        at += 1u;
        answer = (at < count) ? skeleton_map_read(words[at], &map) : REDDO2D_WORD_COUNT;
        for (unsigned int own = 0u; (answer == REDDO2D_READ) && (own < constraint->maps); own += 1u)
        {
            const int same = (constraint->map[own].from == map.from) && (constraint->map[own].to == map.to);
            answer = same ? REDDO2D_TWICE : answer;
        }
        if (answer == REDDO2D_READ)
        {
            // each pair of properties comes once, and thus the table has room for it
            constraint->map[constraint->maps] = map;
            constraint->maps += 1u;
        }
    }
    return answer;
}

// A skin, which opens its block, or a constraint of the kind `kind`, with their keys. The answer is REDDO2D_READ, or a
// refusal
static unsigned int skeleton_linked_read(SkeletonRead *read, const StatementWord *words, unsigned int count,
                                         unsigned int kind)
{
    Reddo2dSkeleton *const skeleton = read->skeleton;
    StatementRecord record = {
        .links = skeleton->links, .links_room = skeleton->room.links, .links_count = &skeleton->count.links};
    unsigned int answer = REDDO2D_READ;
    if (kind == REDDO2D_NONE)
    {
        if (skeleton->count.skins == skeleton->room.skins)
        {
            return REDDO2D_TABLE_FULL;
        }
        Reddo2dSkin *const skin = &skeleton->skins[skeleton->count.skins];
        EMBED_CALL(memor.set, MemoriaCfg, .dst = skin, .val = 0, .bytes = EMBED_SIZEOF(*skin));
        answer = statement_named(words, count, skin->name);
        skin->line = read->line;
        record.keys = skeleton_rules(SKELETON_RULES_SKIN)->keys;
        record.keys_count = skeleton_rules(SKELETON_RULES_SKIN)->count;
        record.links_keyed = 1;
        record.first_link = &skin->first_link;
        record.link_count = &skin->links;
        double exports = 1.0;
        unsigned int given = 0u;
        record.value = &exports;
        record.given = &given;
        read->skin = skeleton->count.skins;
        read->block = SKELETON_SKIN;
        skeleton->count.skins += (answer == REDDO2D_READ) ? 1u : 0u;
        answer = (answer == REDDO2D_READ)
                     ? statement_keys_read(read->text, skeleton_words(), words + 2u, count - 2u, &record)
                     : answer;
        skin->exported = (exports != 0.0) ? 1u : 0u;
        return answer;
    }
    if (skeleton->count.constraints == skeleton->room.constraints)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dConstraint *const constraint = &skeleton->constraints[skeleton->count.constraints];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = constraint, .val = 0, .bytes = EMBED_SIZEOF(*constraint));
    answer = statement_named(words, count, constraint->name);
    constraint->kind = kind;
    constraint->line = read->line;
    record.keys = skeleton_rules(SKELETON_RULES_IK + kind)->keys;
    record.keys_count = skeleton_rules(SKELETON_RULES_IK + kind)->count;
    record.value = constraint->value;
    record.given = &constraint->given;
    record.name = constraint->target_name;
    record.first_link = &constraint->first_link;
    record.link_count = &constraint->links;
    skeleton->count.constraints += (answer == REDDO2D_READ) ? 1u : 0u;
    if ((answer != REDDO2D_READ) || (kind != REDDO2D_CONSTRAINT_TRANSFORM))
    {
        return (answer == REDDO2D_READ)
                   ? statement_keys_read(read->text, skeleton_words(), words + 2u, count - 2u, &record)
                   : answer;
    }
    StatementWord left[REDDO2D_WORDS];
    unsigned int left_count = 0u;
    answer = skeleton_maps_read(words + 2u, count - 2u, constraint, left, &left_count);
    return (answer == REDDO2D_READ) ? statement_keys_read(read->text, skeleton_words(), left, left_count, &record)
                                    : answer;
}

// The keys of an animation from the `count` words at `words`. The answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_animation_keys(const SkeletonRead *read, const StatementWord *words, unsigned int count,
                                            Reddo2dAnimation *animation)
{
    const double *const defaults = skeleton_rules(SKELETON_RULES_ANIMATION)->defaults;
    double value[SKELETON_SEQUENCE_VALUES] = {defaults[SKELETON_SEQUENCE_START], defaults[SKELETON_SEQUENCE_LAYERED],
                                              defaults[SKELETON_SEQUENCE_EXPORT], defaults[SKELETON_SEQUENCE_ADDITIVE]};
    unsigned int given = 0u;
    const StatementRecord record = statement_record(SKELETON_RULED(SKELETON_RULES_ANIMATION), value, &given);
    const unsigned int answer = statement_keys_read(read->text, skeleton_words(), words, count, &record);
    animation->start = value[SKELETON_SEQUENCE_START];
    animation->layered = (value[SKELETON_SEQUENCE_LAYERED] != 0.0) ? 1u : 0u;
    animation->exported = (value[SKELETON_SEQUENCE_EXPORT] != 0.0) ? 1u : 0u;
    animation->additive = (value[SKELETON_SEQUENCE_ADDITIVE] != 0.0) ? 1u : 0u;
    return ((answer == REDDO2D_READ) && (animation->start < 0.0)) ? REDDO2D_RANGE : answer;
}

// An animation, which opens its block for the second walk, or a tag of frames. The answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_sequence_read(SkeletonRead *read, unsigned int statement, const StatementWord *words,
                                           unsigned int count, unsigned int next)
{
    Reddo2dSkeleton *const skeleton = read->skeleton;
    if (statement == SKELETON_RULES_ANIMATION)
    {
        if (skeleton->count.animations == skeleton->room.animations)
        {
            return REDDO2D_TABLE_FULL;
        }
        Reddo2dAnimation *const animation = &skeleton->animations[skeleton->count.animations];
        EMBED_CALL(memor.set, MemoriaCfg, .dst = animation, .val = 0, .bytes = EMBED_SIZEOF(*animation));
        unsigned int answer = statement_named(words, count, animation->name);
        animation->line = read->line;
        animation->from = next;
        read->animation = skeleton->count.animations;
        read->block = SKELETON_ANIMATION;
        answer = (answer == REDDO2D_READ) ? skeleton_animation_keys(read, words + 2u, count - 2u, animation) : answer;
        skeleton->count.animations += (answer == REDDO2D_READ) ? 1u : 0u;
        return answer;
    }
    if (skeleton->count.tags == skeleton->room.tags)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dTag *const tag = &skeleton->tags[skeleton->count.tags];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = tag, .val = 0, .bytes = EMBED_SIZEOF(*tag));
    unsigned int answer = statement_named(words, count, tag->name);
    double value[3] = {0.0, 0.0, 0.0};
    unsigned int given = 0u;
    const StatementRecord record = statement_record(SKELETON_RULED(SKELETON_RULES_TAG), value, &given);
    answer = (answer == REDDO2D_READ)
                 ? statement_keys_read(read->text, skeleton_words(), words + 2u, count - 2u, &record)
                 : answer;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if ((given & 3u) != 3u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if ((value[0] < 0.0) || (value[1] < value[0]) || (value[1] > 4294967295.0))
    {
        return REDDO2D_RANGE;
    }
    // the frames lie from 0 to 2^32 - 1, which the check above holds
    tag->from = (unsigned int)value[0];
    tag->to = (unsigned int)value[1];
    tag->direction = (unsigned int)value[2];
    tag->line = read->line;
    skeleton->count.tags += 1u;
    return REDDO2D_READ;
}

// A PSD file of the skeleton, with the settings of its import. The answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_psd_read(SkeletonRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dSkeleton *const skeleton = read->skeleton;
    if (skeleton->count.psds == skeleton->room.psds)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dPsd *const psd = &skeleton->psds[skeleton->count.psds];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = psd, .val = 0, .bytes = EMBED_SIZEOF(*psd));
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = psd->value, .src = skeleton_rules(SKELETON_RULES_PSD)->defaults,
               .bytes = EMBED_SIZEOF(psd->value));
    unsigned int answer = statement_named(words, count, psd->path);
    unsigned int given = 0u;
    const StatementRecord record = statement_record(SKELETON_RULED(SKELETON_RULES_PSD), psd->value, &given);
    psd->line = read->line;
    answer = (answer == REDDO2D_READ)
                 ? statement_keys_read(read->text, skeleton_words(), words + 2u, count - 2u, &record)
                 : answer;
    const double scale = psd->value[REDDO2D_PSD_FILE_SCALE];
    const double pad = psd->value[REDDO2D_PSD_FILE_PAD];
    const int fits = (scale >= (double)REDDO2D_PSD_SCALE_LEAST) && (scale <= (double)REDDO2D_PSD_SCALE_MOST) &&
                     (pad >= 0.0) && (pad <= (double)REDDO2D_PSD_PAD_MOST);
    answer = ((answer == REDDO2D_READ) && !fits) ? REDDO2D_RANGE : answer;
    skeleton->count.psds += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
}

// A line of `strings`, with texts of the table of a binary. The lines lie together, and the read keeps their bytes. The
// answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_table_read(SkeletonRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dSkeleton *const skeleton = read->skeleton;
    const StatementWord last = words[count - 1u];
    // a word in quotes ends before its quote
    const char *const end = last.text + last.length + ((last.text[last.length] == '"') ? 1 : 0);
    // the words lie inside of the text, which is below REDDO2D_FILE_BYTES
    const unsigned int at = (unsigned int)(words[0].text - read->text);
    // one line end parts two lines of the run
    if ((skeleton->table_length != 0u) && (at > (skeleton->table + skeleton->table_length + 2u)))
    {
        return REDDO2D_BLOCK;
    }
    skeleton->table = (skeleton->table_length == 0u) ? at : skeleton->table;
    skeleton->table_length = (unsigned int)(end - read->text) - skeleton->table;
    return (count < 2u) ? REDDO2D_WORD_COUNT : REDDO2D_READ;
}

// A statement at the top. The answer is REDDO2D_READ, or a refusal
static unsigned int skeleton_top_read(SkeletonRead *read, const StatementWord *words, unsigned int count,
                                      unsigned int next)
{
    const unsigned int statement = skeleton_statement(words[0]);
    if (!read->headed && (statement != SKELETON_RULES_HEAD))
    {
        return REDDO2D_NO_HEAD;
    }
    const StatementRecord head = statement_record(SKELETON_RULED(SKELETON_RULES_HEAD), EMBED_NULL, EMBED_NULL);
    const StatementKey *const key = statement_key_found(&head, words[0]);
    if (key != EMBED_NULL)
    {
        return (count == 2u) ? skeleton_head_read(read->skeleton, key, words[1]) : REDDO2D_WORD_COUNT;
    }
    const unsigned int kind = statement - SKELETON_RULES_IK;
    if (kind < REDDO2D_CONSTRAINT_KINDS)
    {
        return skeleton_linked_read(read, words, count, kind);
    }
    switch (statement)
    {
    case SKELETON_RULES_HEAD:
        if (read->headed || (count != 2u))
        {
            return read->headed ? REDDO2D_TWICE : REDDO2D_WORD_COUNT;
        }
        read->headed = 1;
        return statement_name_set(read->skeleton->name, words[1]);
    case SKELETON_RULES_SIZE:
        return skeleton_size_read(read->skeleton, words, count);
    case SKELETON_RULES_LAYOUT:
        return skeleton_layout_read(read, words, count);
    case SKELETON_RULES_STRINGS:
        return skeleton_table_read(read, words, count);
    case SKELETON_RULES_SKIN:
        return skeleton_linked_read(read, words, count, REDDO2D_NONE);
    case SKELETON_RULES_PLACEHOLDER:
        return skeleton_placeholder_read(read, words, count);
    case SKELETON_RULES_BONE:
    case SKELETON_RULES_SLOT:
    case SKELETON_RULES_EVENT:
        return skeleton_record_read(read, statement, words, count);
    case SKELETON_RULES_ANIMATION:
    case SKELETON_RULES_TAG:
        return skeleton_sequence_read(read, statement, words, count, next);
    case SKELETON_RULES_PSD:
        return skeleton_psd_read(read, words, count);
    default:
        return (statement == SKELETON_RULES_END) ? REDDO2D_BLOCK : REDDO2D_UNKNOWN;
    }
}

unsigned int skeleton_statement_read(SkeletonRead *read, const StatementWord *words, unsigned int count,
                                     unsigned int at, unsigned int next)
{
    const int end = (count == 1u) && statement_word_is(words[0], skeleton_rules(SKELETON_RULES_END)->word);
    if (read->block == SKELETON_ATTACHMENT)
    {
        const unsigned int answer = skeleton_body_read(read, words, count);
        if (answer != REDDO2D_NONE)
        {
            return answer;
        }
        // the statement after an attachment with no body lies in the skin
        read->block = SKELETON_SKIN;
    }
    switch (read->block)
    {
    case SKELETON_ANIMATION:
        if (end)
        {
            read->skeleton->animations[read->animation].to = at;
            read->skeleton->animations[read->animation].end_line = read->line;
            read->block = SKELETON_TOP;
        }
        return REDDO2D_READ;
    case SKELETON_BODY:
        if (end)
        {
            read->skeleton->attachments[read->attachment].end_line = read->line;
            read->block = SKELETON_SKIN;
            return REDDO2D_READ;
        }
        {
            const unsigned int answer = skeleton_body_read(read, words, count);
            return (answer == REDDO2D_NONE) ? REDDO2D_UNKNOWN : answer;
        }
    case SKELETON_SKIN:
        if (end)
        {
            // a run of lines of a skin has no record of the skin
            if (read->skin < read->skeleton->count.skins)
            {
                read->skeleton->skins[read->skin].end_line = read->line;
            }
            read->block = SKELETON_TOP;
            return REDDO2D_READ;
        }
        return statement_word_is(words[0], skeleton_rules(SKELETON_RULES_ATTACHMENT)->word)
                   ? skeleton_attachment_read(read, words, count)
                   : REDDO2D_UNKNOWN;
    default:
        return skeleton_top_read(read, words, count, next);
    }
}
