// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// merge_mix.c: an animation that plays other animations of its skeleton at one time (merge.h). A slider constraint
// plays each of them, in the order of the constraints. Its mix is 0 in the setup pose, and thus it changes no other
// animation. The new animation has a key of the mix of each slider, and keys of its time at the start and at the end.
//
// A slider that goes round starts again at the end of its animation. Thus a part as long as the mix does not go round.
// The last frame of the mix is then the last frame of that part
#include "cellularum_laboro/cellularum_laboro.h"
#include "dopesheet_internal.h"
#include "edit_internal.h"
#include "merge_internal.h"

// the record of a slider in the ruleset
#define MIX_SLIDER (SKELETON_RULES_IK + REDDO2D_CONSTRAINT_SLIDER)

// The mix: its values, its skeleton and its seconds. Each part has its animation and the name of its slider. `made` is
// the first part with a new slider, and each part after it has a new one too. `freed` is 1 for each constraint that
// goes out with the animation that the mix takes the place of
typedef struct
{
    const Reddo2dMergeCfg *args;
    const Reddo2dSkeleton *skeleton;
    double seconds;
    unsigned int animation[REDDO2D_MIX_PARTS];
    char slider[REDDO2D_MIX_PARTS][REDDO2D_CHAIN_BYTES];
    unsigned int made;
    unsigned char freed[REDDO2D_CONSTRAINTS];
} Mix;

// 1 where the animation `animation` has a key of a slider. The sliders before its own slider have no more work then
static int mix_slides(const Reddo2dSkeleton *skeleton, const Reddo2dAnimation *animation)
{
    int slides = 0;
    for (unsigned int at = 0u; !slides && (at < animation->keys); at += 1u)
    {
        const unsigned int target = skeleton->keys[animation->first_key + at].target;
        slides = (REDDO2D_SKELETON_KIND(target) == REDDO2D_SKELETON_CONSTRAINT) &&
                 (skeleton->constraints[REDDO2D_SKELETON_INDEX(target)].kind == REDDO2D_CONSTRAINT_SLIDER);
    }
    return slides;
}

// The animation of each part found, and the seconds of the mix. The answer is REDDO2D_READ, or a refusal
static unsigned int mix_parts_found(Mix *mix)
{
    const Reddo2dMergeCfg *const args = mix->args;
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const unsigned int own = merge_found(skeleton, args->name);
    if ((args->parts == 0u) || (args->parts > REDDO2D_MIX_PARTS) || (args->seconds < 0.0))
    {
        return REDDO2D_RANGE;
    }
    if ((own < skeleton->count.animations) && !args->replaces)
    {
        *args->line_out = skeleton->animations[own].line;
        return REDDO2D_TWICE;
    }
    double longest = 0.0;
    for (unsigned int at = 0u; at < args->parts; at += 1u)
    {
        const unsigned int found = merge_found(skeleton, args->parts_read[at].name);
        *args->refused_out = at;
        if (found >= skeleton->count.animations)
        {
            return REDDO2D_NAME_UNKNOWN;
        }
        const Reddo2dAnimation *const animation = &skeleton->animations[found];
        if ((found == own) || mix_slides(skeleton, animation))
        {
            *args->line_out = animation->line;
            return REDDO2D_RANGE;
        }
        mix->animation[at] = found;
        longest = (animation->duration > longest) ? animation->duration : longest;
    }
    mix->seconds = (args->seconds > 0.0) ? args->seconds : longest;
    return REDDO2D_READ;
}

// 1 where the part `part` goes round in the mix
static int mix_repeats(const Mix *mix, unsigned int part)
{
    const double duration = mix->skeleton->animations[mix->animation[part]].duration;
    return (duration > 0.0) && (duration < mix->seconds);
}

// 1 where the part `part` adds its change, as its animation says or as the caller says
static int mix_adds(const Mix *mix, unsigned int part)
{
    return (mix->args->parts_read[part].additive != 0u) ||
           (mix->skeleton->animations[mix->animation[part]].additive != 0u);
}

// the first constraint from `from` on that does the work of the part `part`, and the count of the constraints for none
static unsigned int mix_slider_found(const Mix *mix, unsigned int part, unsigned int from)
{
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const double order = edit_constraint_order(skeleton);
    unsigned int at = from;
    for (int found = 0; at < skeleton->count.constraints; at += 1u)
    {
        const Reddo2dConstraint *const own = &skeleton->constraints[at];
        found = (own->kind == REDDO2D_CONSTRAINT_SLIDER) && (own->links == 0u) &&
                (REDDO2D_SKELETON_INDEX(own->target) == mix->animation[part]) &&
                (own->value[REDDO2D_SLIDER_MIX] == 0.0) &&
                ((own->value[REDDO2D_SLIDER_LOOP] != 0.0) == mix_repeats(mix, part)) &&
                ((own->value[REDDO2D_SLIDER_ADDITIVE] != 0.0) == (mix_adds(mix, part))) &&
                (own->value[REDDO2D_CONSTRAINT_ORDER] == order);
        if (found)
        {
            break;
        }
    }
    return at;
}

// Each slider that the animation `own` alone has a key of marked in `freed`. A slider that a skin names, or that
// changes the setup pose, stays
static void mix_sliders_freed(Mix *mix, unsigned int own)
{
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    unsigned char keyed[REDDO2D_CONSTRAINTS] = {0u};
    unsigned char held[REDDO2D_CONSTRAINTS] = {0u};
    for (unsigned int animation = 0u; animation < skeleton->count.animations; animation += 1u)
    {
        const Reddo2dAnimation *const read = &skeleton->animations[animation];
        unsigned char *const marks = (animation == own) ? keyed : held;
        for (unsigned int key = 0u; key < read->keys; key += 1u)
        {
            const unsigned int target = skeleton->keys[read->first_key + key].target;
            if (REDDO2D_SKELETON_KIND(target) == REDDO2D_SKELETON_CONSTRAINT)
            {
                marks[REDDO2D_SKELETON_INDEX(target)] = 1u;
            }
        }
    }
    for (unsigned int skin = 0u; skin < skeleton->count.skins; skin += 1u)
    {
        const Reddo2dSkin *const read = &skeleton->skins[skin];
        for (unsigned int link = 0u; link < read->links; link += 1u)
        {
            const unsigned int named = skeleton->links[read->first_link + link];
            if (REDDO2D_SKELETON_KIND(named) == REDDO2D_SKELETON_CONSTRAINT)
            {
                held[REDDO2D_SKELETON_INDEX(named)] = 1u;
            }
        }
    }
    for (unsigned int at = 0u; at < skeleton->count.constraints; at += 1u)
    {
        const Reddo2dConstraint *const read = &skeleton->constraints[at];
        const int rests = (read->kind == REDDO2D_CONSTRAINT_SLIDER) && (read->value[REDDO2D_SLIDER_MIX] == 0.0);
        mix->freed[at] = (rests && (keyed[at] != 0u) && (held[at] == 0u)) ? 1u : 0u;
    }
}

// 1 where the constraints of the new text fit the table of a skeleton
static int mix_fits(const Mix *mix)
{
    unsigned int count = mix->skeleton->count.constraints + (mix->args->parts - mix->made);
    for (unsigned int at = 0u; at < mix->skeleton->count.constraints; at += 1u)
    {
        count -= mix->freed[at];
    }
    return count <= REDDO2D_CONSTRAINTS;
}

// The slider of each part: one of the skeleton after the slider of the part before it, else a new name. The answer is
// REDDO2D_READ, or a refusal
static unsigned int mix_sliders_named(Mix *mix)
{
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const unsigned int constraints = skeleton->count.constraints;
    unsigned int from = 0u;
    unsigned int number = 1u;
    mix->made = mix->args->parts;
    for (unsigned int part = 0u; part < mix->args->parts; part += 1u)
    {
        char *const name = mix->slider[part];
        // a new slider goes after each slider of the skeleton, and thus each part after it takes a new one too
        const unsigned int found = (part < mix->made) ? mix_slider_found(mix, part, from) : constraints;
        if (found < constraints)
        {
            EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = name, .src = skeleton->constraints[found].name,
                       .cap = REDDO2D_CHAIN_BYTES);
            from = found + 1u;
            mix->freed[found] = 0u;
            continue;
        }
        mix->made = (part < mix->made) ? part : mix->made;
        if (!edit_name_free(skeleton, skeleton_statement_word(MIX_SLIDER), number, name))
        {
            return REDDO2D_TEXT_LONG;
        }
        // the next search starts past the number that this name took
        char tried[REDDO2D_CHAIN_BYTES];
        do
        {
            (void)edit_name_numbered(tried, skeleton_statement_word(MIX_SLIDER), number);
            number += 1u;
        } while (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = tried, .other = name, .cap = REDDO2D_CHAIN_BYTES));
    }
    return mix_fits(mix) ? REDDO2D_READ : REDDO2D_TABLE_FULL;
}

// the truth `place` of a slider onto `out`, where it is `is`
static void mix_truth_put(VerbaLinea *out, unsigned int place, int is)
{
    if (is)
    {
        skeleton_key_word_put(out, MIX_SLIDER, STATEMENT_NUMBER, place);
        mmgr_line_put(out, "true");
    }
}

// the statement of each new slider onto `out`
static void mix_sliders_put(const Mix *mix, VerbaLinea *out)
{
    const double order = edit_constraint_order(mix->skeleton);
    for (unsigned int part = mix->made; part < mix->args->parts; part += 1u)
    {
        skeleton_statement_put(out, MIX_SLIDER);
        statement_name_put(out, mix->slider[part]);
        skeleton_key_word_put(out, MIX_SLIDER, STATEMENT_NAME, 0u);
        statement_name_put(out, mix->skeleton->animations[mix->animation[part]].name);
        mix_truth_put(out, REDDO2D_SLIDER_LOOP, mix_repeats(mix, part));
        mix_truth_put(out, REDDO2D_SLIDER_ADDITIVE, mix_adds(mix, part));
        skeleton_key_word_put(out, MIX_SLIDER, STATEMENT_NUMBER, REDDO2D_SLIDER_MIX);
        dopesheet_number_put(out, 0.0);
        if (order > 0.0)
        {
            skeleton_key_word_put(out, MIX_SLIDER, STATEMENT_NUMBER, REDDO2D_CONSTRAINT_ORDER);
            dopesheet_number_put(out, order);
        }
        mmgr_line_ch(out, '\n');
    }
}

// a key of the timeline `timeline` of the slider of the part `part` onto `out`, with the value `value`
static void mix_key_put(const Mix *mix, VerbaLinea *out, unsigned int part, unsigned int timeline, double value)
{
    skeleton_statement_put(out, MIX_SLIDER);
    statement_name_put(out, mix->slider[part]);
    mmgr_line_ch(out, '.');
    skeleton_timeline_put(out, timeline);
    dopesheet_number_put(out, value);
    mmgr_line_put(out, ")\n");
}

// the statement of the time `time` onto `out`
static void mix_time_put(VerbaLinea *out, double time)
{
    skeleton_statement_put(out, SKELETON_RULES_TIME);
    dopesheet_number_put(out, time);
    mmgr_line_ch(out, '\n');
}

// the block of the new animation onto `out`
static void mix_block_put(const Mix *mix, VerbaLinea *out)
{
    const unsigned int parts = mix->args->parts;
    skeleton_statement_put(out, SKELETON_RULES_ANIMATION);
    statement_name_put(out, mix->args->name);
    mmgr_line_ch(out, '\n');
    mix_time_put(out, 0.0);
    for (unsigned int part = 0u; part < parts; part += 1u)
    {
        mix_key_put(mix, out, part, REDDO2D_TIMELINE_MIX, 1.0);
        mix_key_put(mix, out, part, REDDO2D_TIMELINE_TIME, 0.0);
    }
    // parts with one pose each give a mix with no end
    if (mix->seconds > 0.0)
    {
        mix_time_put(out, mix->seconds);
        for (unsigned int part = 0u; part < parts; part += 1u)
        {
            mix_key_put(mix, out, part, REDDO2D_TIMELINE_TIME, mix->seconds);
        }
    }
    skeleton_end_put(out);
}

// The text from the walk to the line `line` onto `out`, with a line end after it where it has none
static void mix_kept_put(MergeWalk *walk, VerbaLinea *out, unsigned int line)
{
    const unsigned int from = walk->at;
    merge_walked(walk, line);
    (void)mmgr_line_put_n(out, walk->text.text + from, walk->at - from);
    if ((walk->at > from) && (walk->text.text[walk->at - 1u] != '\n'))
    {
        mmgr_line_ch(out, '\n');
    }
}

// The new text written and read whole. The answer is REDDO2D_READ, or a refusal
static unsigned int mix_written(const Mix *mix)
{
    const Reddo2dMergeCfg *const args = mix->args;
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const unsigned int own = merge_found(skeleton, args->name);
    VerbaLinea *const out = &args->text_out->line;
    MergeWalk walk = {.text = args->into, .at = 0u, .line = 1u};
    for (unsigned int at = 0u; at < skeleton->count.constraints; at += 1u)
    {
        if (mix->freed[at] != 0u)
        {
            // the read gives the constraints in the order of their lines, and each has one line
            mix_kept_put(&walk, out, skeleton->constraints[at].line);
            merge_walked(&walk, skeleton->constraints[at].line + 1u);
        }
    }
    mix_kept_put(&walk, out, edit_constraint_line(skeleton));
    mix_sliders_put(mix, out);
    if (own < skeleton->count.animations)
    {
        mix_kept_put(&walk, out, skeleton->animations[own].line);
        mix_block_put(mix, out);
        merge_walked(&walk, skeleton->animations[own].end_line + 1u);
    }
    // a line past the last one is the end of the text
    mix_kept_put(&walk, out, 0xffffffffu);
    if (own >= skeleton->count.animations)
    {
        mix_block_put(mix, out);
    }
    const char *const bytes = platform_text_bytes(args->text_out);
    const unsigned long long size = platform_text_size(args->text_out);
    if ((bytes == EMBED_NULL) || (size >= REDDO2D_FILE_BYTES))
    {
        return (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TOO_LARGE;
    }
    // the size is under REDDO2D_FILE_BYTES, which an unsigned int holds
    const Reddo2dMergeText whole = {.text = bytes, .length = (unsigned int)size};
    MergeRead after;
    const unsigned int answer = merge_read(&whole, args->owner, &after, args->line_out);
    merge_read_ended(&after, args->owner);
    return answer;
}

unsigned int reddo2d_merge_mixed(const Reddo2dMergeCfg *args)
{
    *args->line_out = 0u;
    *args->refused_out = 0u;
    MergeRead read;
    unsigned int answer = merge_read(&args->into, args->owner, &read, args->line_out);
    if (answer == REDDO2D_READ)
    {
        Mix mix = {.args = args, .skeleton = &read.skeleton};
        answer = mix_parts_found(&mix);
        mix_sliders_freed(&mix, merge_found(&read.skeleton, args->name));
        answer = (answer == REDDO2D_READ) ? mix_sliders_named(&mix) : answer;
        answer = (answer == REDDO2D_READ) ? mix_written(&mix) : answer;
    }
    merge_read_ended(&read, args->owner);
    return answer;
}
