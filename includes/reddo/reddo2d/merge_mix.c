// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// merge_mix.c: an animation that plays other animations of its skeleton (merge.h). Each play of an animation is a call,
// with its start and its length. A slider constraint does the work of a call, in the order of the constraints. Its mix
// is 0 in the setup pose, and thus it changes no other animation. The new animation has the keys of the mix and of the
// time of each slider.
//
// A call of a way, which ends in another place of the room, adds its move and stays to the end of the mix. Thus the
// next call goes on from there. A call of another mix gives each call of that mix, at the time of its own.
//
// A slider that goes round starts again at the end of its animation. Thus a call as long as its animation does not go
// round, and its last frame is the last frame of the animation
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "dopesheet_internal.h"
#include "edit_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "merge_internal.h"

// the record of a slider in the ruleset
#define MIX_SLIDER (SKELETON_RULES_IK + REDDO2D_CONSTRAINT_SLIDER)
// the most keys of a call that is not one of another mix
#define MIX_KEYS 6u
// two times nearer than this are one time, in seconds
#define MIX_NEAR 0.000001

// A call: its animation and the name of its slider, then its start and its length in seconds. `loops` is 1 where its
// animation goes round, and `additive` where it adds. `stays` is 1 for a way, which goes on to the end of the mix.
// `late` is 1 for a call after the first step, and `last` for one of the last step.
//
// A call of another mix has that mix in `outer` and its slider there in `inner`, and REDDO2D_NONE else
typedef struct
{
    unsigned int animation;
    char slider[REDDO2D_CHAIN_BYTES];
    double start;
    double length;
    unsigned int loops;
    unsigned int additive;
    unsigned int stays;
    unsigned int late;
    unsigned int last;
    unsigned int outer;
    unsigned int inner;
} MixCall;

// a key of the new animation: its time, its call, its timeline, its value and its curve
typedef struct
{
    double time;
    double value;
    unsigned int call;
    unsigned int timeline;
    unsigned int curve;
} MixKey;

// The mix: its values, its skeleton, its seconds and its calls with their count. `made` is the first call with a new
// slider, and each call after it has a new one too. `freed` is 1 for each constraint that goes out with the animation
// that the mix takes the place of. Last are its keys with their count
typedef struct
{
    const Reddo2dMergeCfg *args;
    const Reddo2dSkeleton *skeleton;
    double seconds;
    MixCall *call;
    unsigned int calls;
    unsigned int made;
    unsigned char freed[REDDO2D_CONSTRAINTS];
    MixKey *key;
    unsigned int keys;
} Mix;

// the curve of the key `key`: its own, or that of its `time`
static unsigned int mix_curve(const Reddo2dKey *key)
{
    return (key->owned != 0u) ? key->own : key->curve;
}

// the slider that the key `key` moves, and REDDO2D_NONE for a key of another thing
static unsigned int mix_slider_of(const Reddo2dSkeleton *skeleton, const Reddo2dKey *key)
{
    const unsigned int at = REDDO2D_SKELETON_INDEX(key->target);
    const int slides = (REDDO2D_SKELETON_KIND(key->target) == REDDO2D_SKELETON_CONSTRAINT) &&
                       (skeleton->constraints[at].kind == REDDO2D_CONSTRAINT_SLIDER);
    return slides ? at : REDDO2D_NONE;
}

// the count of the keys of `animation` that move a slider
static unsigned int mix_slides(const Reddo2dSkeleton *skeleton, const Reddo2dAnimation *animation)
{
    unsigned int slides = 0u;
    for (unsigned int at = 0u; at < animation->keys; at += 1u)
    {
        slides += (mix_slider_of(skeleton, &skeleton->keys[animation->first_key + at]) != REDDO2D_NONE) ? 1u : 0u;
    }
    return slides;
}

// 1 where the animation `animation` ends in another place of the room. A bone with no parent then has another place in
// its last key than in its first one
static int mix_goes(const Reddo2dSkeleton *skeleton, const Reddo2dAnimation *animation)
{
    double first[2] = {0.0, 0.0};
    double last[2] = {0.0, 0.0};
    int begun[2] = {0, 0};
    for (unsigned int at = 0u; at < animation->keys; at += 1u)
    {
        const Reddo2dKey *const key = &skeleton->keys[animation->first_key + at];
        const int root = (REDDO2D_SKELETON_KIND(key->target) == REDDO2D_SKELETON_BONE) &&
                         (skeleton->bones[REDDO2D_SKELETON_INDEX(key->target)].parent == REDDO2D_NONE);
        const int both = key->timeline == REDDO2D_TIMELINE_TRANSLATE;
        const int has[2] = {root && (both || (key->timeline == REDDO2D_TIMELINE_TRANSLATE_X)),
                            root && (both || (key->timeline == REDDO2D_TIMELINE_TRANSLATE_Y))};
        const double value[2] = {key->value[0], both ? key->value[1] : key->value[0]};
        for (unsigned int axis = 0u; axis < 2u; axis += 1u)
        {
            first[axis] = (has[axis] && !begun[axis]) ? value[axis] : first[axis];
            last[axis] = has[axis] ? value[axis] : last[axis];
            begun[axis] = begun[axis] || has[axis];
        }
    }
    return (arith_abs(last[0] - first[0]) > MIX_NEAR) || (arith_abs(last[1] - first[1]) > MIX_NEAR);
}

// The value of the slider `slider` in the animation `outer` at the time `time`, for the timeline `timeline`. `setup` is
// the value before its first key
static double mix_value(const Reddo2dSkeleton *skeleton, unsigned int outer, unsigned int slider, unsigned int timeline,
                        double time, double setup)
{
    const Reddo2dAnimation *const animation = &skeleton->animations[outer];
    const Reddo2dKey *before = EMBED_NULL;
    for (unsigned int at = 0u; at < animation->keys; at += 1u)
    {
        const Reddo2dKey *const key = &skeleton->keys[animation->first_key + at];
        if ((mix_slider_of(skeleton, key) != slider) || (key->timeline != timeline))
        {
            continue;
        }
        if (key->time > time)
        {
            const int moves = (before != EMBED_NULL) && (mix_curve(before) != REDDO2D_CURVE_STEPPED);
            const double share = moves ? ((time - before->time) / (key->time - before->time)) : 0.0;
            return (before != EMBED_NULL) ? (before->value[0] + ((key->value[0] - before->value[0]) * share)) : setup;
        }
        before = key;
    }
    return (before != EMBED_NULL) ? before->value[0] : setup;
}

// The call `call` put after the others. 1, or 0 where a skeleton has no room for its slider
static int mix_called(Mix *mix, const MixCall *call)
{
    if (mix->calls == REDDO2D_CONSTRAINTS)
    {
        return 0;
    }
    mix->call[mix->calls] = *call;
    mix->calls += 1u;
    return 1;
}

// The calls of the animation `call->animation` from the start of `call` for its length. One that ends in another place
// has a call for each turn, and a mix gives its own calls for each turn. 1, or 0 where they do not fit
static int mix_part_called(Mix *mix, const MixCall *call)
{
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const Reddo2dAnimation *const animation = &skeleton->animations[call->animation];
    const int mixed = mix_slides(skeleton, animation) != 0u;
    const int goes = mix_goes(skeleton, animation);
    const double turn = animation->duration;
    MixCall own = *call;
    if (!(turn > 0.0) || (!mixed && !goes))
    {
        own.loops = ((turn > 0.0) && (turn < (call->length - MIX_NEAR))) ? 1u : 0u;
        if (!mixed)
        {
            return mix_called(mix, &own);
        }
    }
    const double end = call->start + call->length;
    int fits = 1;
    for (double start = call->start; fits && ((start < (end - MIX_NEAR)) || (start == call->start)); start += turn)
    {
        own.start = start;
        own.length = (turn > 0.0) ? arith_min(turn, end - start) : call->length;
        own.stays = goes ? 1u : 0u;
        own.additive = goes ? 1u : call->additive;
        if (!mixed)
        {
            fits = mix_called(mix, &own);
            continue;
        }
        for (unsigned int slider = 0u; fits && (slider < skeleton->count.constraints); slider += 1u)
        {
            int keyed = 0;
            for (unsigned int at = 0u; !keyed && (at < animation->keys); at += 1u)
            {
                keyed = mix_slider_of(skeleton, &skeleton->keys[animation->first_key + at]) == slider;
            }
            if (!keyed)
            {
                continue;
            }
            const Reddo2dConstraint *const read = &skeleton->constraints[slider];
            own.animation = REDDO2D_SKELETON_INDEX(read->target);
            own.loops = (read->value[REDDO2D_SLIDER_LOOP] != 0.0) ? 1u : 0u;
            own.additive = (read->value[REDDO2D_SLIDER_ADDITIVE] != 0.0) ? 1u : 0u;
            own.stays = ((own.additive != 0u) && mix_goes(skeleton, &skeleton->animations[own.animation])) ? 1u : 0u;
            own.outer = call->animation;
            own.inner = slider;
            fits = mix_called(mix, &own);
        }
        if (!(turn > 0.0))
        {
            break;
        }
    }
    return fits;
}

// The place of the animation of the part `part` into `found`. The answer is REDDO2D_READ, or a refusal
static unsigned int mix_part_found(const Mix *mix, unsigned int part, unsigned int *found)
{
    const Reddo2dMergeCfg *const args = mix->args;
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    *args->refused_out = part;
    *found = merge_found(skeleton, args->parts_read[part].name);
    if (*found >= skeleton->count.animations)
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    const Reddo2dAnimation *const animation = &skeleton->animations[*found];
    const unsigned int slides = mix_slides(skeleton, animation);
    // an animation that moves sliders and other things too is no mix of calls alone
    if ((*found == merge_found(skeleton, args->name)) || ((slides != 0u) && (slides != animation->keys)))
    {
        *args->line_out = animation->line;
        return REDDO2D_RANGE;
    }
    return REDDO2D_READ;
}

// The seconds of the step `step` into `seconds`: those that the caller gives, or those of its longest part with its
// turns. The answer is REDDO2D_READ, or a refusal
static unsigned int mix_step_long(const Mix *mix, unsigned int step, double *seconds)
{
    const Reddo2dMergeCfg *const args = mix->args;
    const double given = (args->seconds_read != EMBED_NULL) ? args->seconds_read[step] : 0.0;
    double longest = 0.0;
    unsigned int parts = 0u;
    for (unsigned int part = 0u; part < args->parts; part += 1u)
    {
        if (args->parts_read[part].step != step)
        {
            continue;
        }
        unsigned int found = 0u;
        const unsigned int answer = mix_part_found(mix, part, &found);
        if (answer != REDDO2D_READ)
        {
            return answer;
        }
        const double turns = (args->parts_read[part].repeats > 1u) ? (double)args->parts_read[part].repeats : 1.0;
        longest = arith_max(longest, mix->skeleton->animations[found].duration * turns);
        parts += 1u;
    }
    *seconds = (given > 0.0) ? given : longest;
    // a step among others needs a time of its own
    return ((parts == 0u) || (given < 0.0) || ((args->steps > 1u) && !(*seconds > 0.0))) ? REDDO2D_RANGE : REDDO2D_READ;
}

// The calls of each step, one step after the other, and the seconds of the mix. The answer is REDDO2D_READ, or a
// refusal
static unsigned int mix_calls_made(Mix *mix)
{
    const Reddo2dMergeCfg *const args = mix->args;
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const unsigned int own = merge_found(skeleton, args->name);
    if ((args->parts == 0u) || (args->steps == 0u) || (args->blend < 0.0))
    {
        return REDDO2D_RANGE;
    }
    if ((own < skeleton->count.animations) && !args->replaces)
    {
        *args->line_out = skeleton->animations[own].line;
        return REDDO2D_TWICE;
    }
    for (unsigned int step = 0u; step < args->steps; step += 1u)
    {
        double seconds = 0.0;
        unsigned int answer = mix_step_long(mix, step, &seconds);
        for (unsigned int part = 0u; (answer == REDDO2D_READ) && (part < args->parts); part += 1u)
        {
            if (args->parts_read[part].step != step)
            {
                continue;
            }
            unsigned int found = 0u;
            (void)mix_part_found(mix, part, &found);
            const int adds = (args->parts_read[part].additive != 0u) || (skeleton->animations[found].additive != 0u);
            const MixCall call = {.animation = found,
                                  .start = mix->seconds,
                                  .length = seconds,
                                  .additive = adds ? 1u : 0u,
                                  .late = (step != 0u) ? 1u : 0u,
                                  .last = ((step + 1u) == args->steps) ? 1u : 0u,
                                  .outer = REDDO2D_NONE,
                                  .inner = REDDO2D_NONE};
            answer = mix_part_called(mix, &call) ? REDDO2D_READ : REDDO2D_TABLE_FULL;
        }
        if (answer != REDDO2D_READ)
        {
            return answer;
        }
        mix->seconds += seconds;
    }
    return REDDO2D_READ;
}

// the first constraint from `from` on that does the work of `call`, and the count of the constraints for none
static unsigned int mix_slider_found(const Mix *mix, const MixCall *call, unsigned int from)
{
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const double order = edit_constraint_order(skeleton);
    unsigned int at = from;
    for (int found = 0; at < skeleton->count.constraints; at += 1u)
    {
        const Reddo2dConstraint *const own = &skeleton->constraints[at];
        found = (own->kind == REDDO2D_CONSTRAINT_SLIDER) && (own->links == 0u) &&
                (REDDO2D_SKELETON_INDEX(own->target) == call->animation) && (own->value[REDDO2D_SLIDER_MIX] == 0.0) &&
                ((own->value[REDDO2D_SLIDER_LOOP] != 0.0) == (call->loops != 0u)) &&
                ((own->value[REDDO2D_SLIDER_ADDITIVE] != 0.0) == (call->additive != 0u)) &&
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
    unsigned int count = mix->skeleton->count.constraints + (mix->calls - mix->made);
    for (unsigned int at = 0u; at < mix->skeleton->count.constraints; at += 1u)
    {
        count -= mix->freed[at];
    }
    return count <= REDDO2D_CONSTRAINTS;
}

// The slider of each call: one of the skeleton after the slider of the call before it, else a new name. The answer is
// REDDO2D_READ, or a refusal
static unsigned int mix_sliders_named(Mix *mix)
{
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const unsigned int constraints = skeleton->count.constraints;
    unsigned int from = 0u;
    unsigned int number = 1u;
    mix->made = mix->calls;
    for (unsigned int at = 0u; at < mix->calls; at += 1u)
    {
        char *const name = mix->call[at].slider;
        // a new slider goes after each slider of the skeleton, and thus each call after it takes a new one too
        const unsigned int found = (at < mix->made) ? mix_slider_found(mix, &mix->call[at], from) : constraints;
        if (found < constraints)
        {
            EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = name, .src = skeleton->constraints[found].name,
                       .cap = REDDO2D_CHAIN_BYTES);
            from = found + 1u;
            mix->freed[found] = 0u;
            continue;
        }
        mix->made = (at < mix->made) ? at : mix->made;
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

// a key of the call `call` put after the others
static void mix_keyed(Mix *mix, unsigned int call, unsigned int timeline, double time, double value, unsigned int curve)
{
    mix->key[mix->keys] = (MixKey){.time = time, .value = value, .call = call, .timeline = timeline, .curve = curve};
    mix->keys += 1u;
}

// The keys that start the call `at`. Over the blend of the mix, a pose of a later step takes the place of the one
// before it. A call that adds has nothing to blend with, and it starts whole
static void mix_started(Mix *mix, unsigned int at, unsigned int curve)
{
    const MixCall *const call = &mix->call[at];
    const int blends = (call->late != 0u) && (call->additive == 0u) && (mix->args->blend > 0.0);
    if (blends)
    {
        mix_keyed(mix, at, REDDO2D_TIMELINE_MIX, call->start, 0.0, REDDO2D_CURVE_LINEAR);
    }
    mix_keyed(mix, at, REDDO2D_TIMELINE_MIX, call->start + (blends ? mix->args->blend : 0.0), 1.0, curve);
}

// The keys that end the call `at`, where another step follows and the call does not stay. It goes on under the blend of
// the next step, and a call that adds goes down over it
static void mix_ended(Mix *mix, unsigned int at)
{
    const MixCall *const call = &mix->call[at];
    const double end = call->start + call->length;
    const double blend = mix->args->blend;
    if ((call->additive != 0u) && (blend > 0.0))
    {
        mix_keyed(mix, at, REDDO2D_TIMELINE_MIX, end, 1.0, REDDO2D_CURVE_LINEAR);
    }
    mix_keyed(mix, at, REDDO2D_TIMELINE_MIX, end + blend, 0.0, REDDO2D_CURVE_LINEAR);
}

// The last key of the mix of the call `call`, one of another mix, in the keys of the skeleton. The count of its keys is
// the answer for none
static unsigned int mix_inner_last(const Mix *mix, const MixCall *call)
{
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const Reddo2dAnimation *const outer = &skeleton->animations[call->outer];
    unsigned int last = skeleton->count.keys;
    for (unsigned int at = outer->first_key; at < (outer->first_key + outer->keys); at += 1u)
    {
        const Reddo2dKey *const key = &skeleton->keys[at];
        const int own = (mix_slider_of(skeleton, key) == call->inner) && (key->timeline == REDDO2D_TIMELINE_MIX) &&
                        (key->time <= (call->length + MIX_NEAR));
        last = own ? at : last;
    }
    return last;
}

// The keys of the call `at`, one of another mix. They are those of its slider there, from the start of the call
static void mix_inner_keyed(Mix *mix, unsigned int at, int ends)
{
    const Reddo2dSkeleton *const skeleton = mix->skeleton;
    const MixCall *const call = &mix->call[at];
    const Reddo2dAnimation *const outer = &skeleton->animations[call->outer];
    const unsigned int last = mix_inner_last(mix, call);
    for (unsigned int key = outer->first_key; key < (outer->first_key + outer->keys); key += 1u)
    {
        const Reddo2dKey *const read = &skeleton->keys[key];
        if ((mix_slider_of(skeleton, read) != call->inner) || (read->time > (call->length + MIX_NEAR)))
        {
            continue;
        }
        // the last key of a mix holds to its end, and it holds here up to the key that ends the call
        const unsigned int curve = (ends && (key == last)) ? REDDO2D_CURVE_STEPPED : mix_curve(read);
        if ((read->timeline == REDDO2D_TIMELINE_MIX) && (read->time < MIX_NEAR) && (read->value[0] == 1.0))
        {
            mix_started(mix, at, curve);
            continue;
        }
        mix_keyed(mix, at, read->timeline, call->start + read->time, read->value[0], curve);
    }
    const double length = call->length;
    if (length < (outer->duration - MIX_NEAR))
    {
        // the call stops inside the other mix, and the slider holds its time there
        const double time = mix_value(skeleton, call->outer, call->inner, REDDO2D_TIMELINE_TIME, length, 0.0);
        mix_keyed(mix, at, REDDO2D_TIMELINE_TIME, call->start + length, time, REDDO2D_CURVE_LINEAR);
    }
    if (ends && (mix_value(skeleton, call->outer, call->inner, REDDO2D_TIMELINE_MIX, length, 0.0) != 0.0))
    {
        mix_ended(mix, at);
    }
}

// the keys of each call
static void mix_keys_made(Mix *mix)
{
    for (unsigned int at = 0u; at < mix->calls; at += 1u)
    {
        const MixCall *const call = &mix->call[at];
        const double end = call->start + call->length;
        const int ends = (call->stays == 0u) && ((call->last == 0u) || (end < (mix->seconds - MIX_NEAR)));
        if (call->inner != REDDO2D_NONE)
        {
            mix_inner_keyed(mix, at, ends);
            continue;
        }
        mix_started(mix, at, ends ? REDDO2D_CURVE_STEPPED : REDDO2D_CURVE_LINEAR);
        mix_keyed(mix, at, REDDO2D_TIMELINE_TIME, call->start, 0.0, REDDO2D_CURVE_LINEAR);
        // a call of one pose in a mix of one pose has no end
        if (call->length > 0.0)
        {
            const double over = ends ? mix->args->blend : 0.0;
            mix_keyed(mix, at, REDDO2D_TIMELINE_TIME, end + over, call->length + over, REDDO2D_CURVE_LINEAR);
        }
        if (ends)
        {
            mix_ended(mix, at);
        }
    }
}

// the order of two keys by their time. Two keys of one time stay in the order of their calls
static int mix_key_order(const void *one, const void *other)
{
    const MixKey *const first = (const MixKey *)one;
    const MixKey *const second = (const MixKey *)other;
    const int later = first->time > (second->time + MIX_NEAR);
    return later - (second->time > (first->time + MIX_NEAR));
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
    for (unsigned int at = mix->made; at < mix->calls; at += 1u)
    {
        const MixCall *const call = &mix->call[at];
        skeleton_statement_put(out, MIX_SLIDER);
        statement_name_put(out, call->slider);
        skeleton_key_word_put(out, MIX_SLIDER, STATEMENT_NAME, 0u);
        statement_name_put(out, mix->skeleton->animations[call->animation].name);
        mix_truth_put(out, REDDO2D_SLIDER_LOOP, call->loops != 0u);
        mix_truth_put(out, REDDO2D_SLIDER_ADDITIVE, call->additive != 0u);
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

// the block of the new animation onto `out`
static void mix_block_put(const Mix *mix, VerbaLinea *out)
{
    skeleton_statement_put(out, SKELETON_RULES_ANIMATION);
    statement_name_put(out, mix->args->name);
    mmgr_line_ch(out, '\n');
    for (unsigned int at = 0u; at < mix->keys; at += 1u)
    {
        const MixKey *const key = &mix->key[at];
        if ((at == 0u) || (key->time > (mix->key[at - 1u].time + MIX_NEAR)))
        {
            skeleton_statement_put(out, SKELETON_RULES_TIME);
            dopesheet_number_put(out, key->time);
            mmgr_line_ch(out, '\n');
        }
        skeleton_statement_put(out, MIX_SLIDER);
        statement_name_put(out, mix->call[key->call].slider);
        mmgr_line_ch(out, '.');
        skeleton_timeline_put(out, key->timeline);
        dopesheet_number_put(out, key->value);
        mmgr_line_ch(out, ')');
        if (key->curve == REDDO2D_CURVE_STEPPED)
        {
            skeleton_curve_put(out, key->curve);
        }
        mmgr_line_ch(out, '\n');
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

// The line that the sliders of the mix go before. They come after the last slider, or before the first constraint. Thus
// an `ik` and a spring act on the pose that the animations of the mix make, and not on the one before it
static unsigned int mix_slider_line(const Reddo2dSkeleton *skeleton)
{
    unsigned int line = 0u;
    for (unsigned int at = 0u; at < skeleton->count.constraints; at += 1u)
    {
        const int slides = skeleton->constraints[at].kind == REDDO2D_CONSTRAINT_SLIDER;
        line = slides ? (skeleton->constraints[at].line + 1u) : line;
    }
    const int first = (line == 0u) && (skeleton->count.constraints != 0u);
    return first ? skeleton->constraints[0].line : ((line != 0u) ? line : edit_constraint_line(skeleton));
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
    mix_kept_put(&walk, out, mix_slider_line(skeleton));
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

// The keys of the calls of `mix` made, sorted and written with its sliders. The answer is REDDO2D_READ, or a refusal
static unsigned int mix_keys_written(Mix *mix)
{
    const Reddo2dMergeCfg *const args = mix->args;
    embed_word most = 0u;
    for (unsigned int at = 0u; at < mix->calls; at += 1u)
    {
        const unsigned int outer = mix->call[at].outer;
        most += MIX_KEYS + ((outer != REDDO2D_NONE) ? mix->skeleton->animations[outer].keys : 0u);
    }
    // the first half has the keys, and the sort works in the other half
    mix->key = g_platform_guard->temporary_buf_alloc(most * 2u * EMBED_SIZEOF(MixKey), args->owner);
    if (mix->key == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    mix_keys_made(mix);
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = mix->key, .bytes = EMBED_SIZEOF(MixKey), .scratch = mix->key + most,
                     .count = mix->keys, .order = mix_key_order);
    const unsigned int answer = mix_written(mix);
    g_platform_guard->buf_release(mix->key, args->owner);
    return answer;
}

unsigned int reddo2d_merge_mixed(const Reddo2dMergeCfg *args)
{
    *args->line_out = 0u;
    *args->refused_out = 0u;
    MergeRead read;
    unsigned int answer = merge_read(&args->into, args->owner, &read, args->line_out);
    MixCall *const calls =
        (answer == REDDO2D_READ)
            ? g_platform_guard->temporary_buf_alloc(REDDO2D_CONSTRAINTS * EMBED_SIZEOF(MixCall), args->owner)
            : EMBED_NULL;
    answer = ((answer == REDDO2D_READ) && (calls == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    if (answer == REDDO2D_READ)
    {
        Mix mix = {.args = args, .skeleton = &read.skeleton, .call = calls};
        answer = mix_calls_made(&mix);
        mix_sliders_freed(&mix, merge_found(&read.skeleton, args->name));
        answer = (answer == REDDO2D_READ) ? mix_sliders_named(&mix) : answer;
        answer = (answer == REDDO2D_READ) ? mix_keys_written(&mix) : answer;
    }
    if (calls != EMBED_NULL)
    {
        g_platform_guard->buf_release(calls, args->owner);
    }
    merge_read_ended(&read, args->owner);
    return answer;
}
