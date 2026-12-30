// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// armature_convert_event.c: the events of the animations of an armature of DragonBones as those of Spine. An event of
// DragonBones can be in a frame of the animation, of a bone or of a slot. Spine has one list for an animation.
//
// The names are those of the converter of DragonBones. A sound is the event `soundEvent`, and the start of an animation
// is the event `playEvent`. The string of the two is the name of the sound or of the animation. The string of another
// event is the name of its bone
#include "armature_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the kinds of an action, as the file has them
#define ARMATURE_ACTION_PLAY 0.0
#define ARMATURE_ACTION_SOUND 11.0
#define ARMATURE_ACTION_FRAME 10.0

// Where the events of a frame come from: the place of its animation, its frame, and the name of its bone, empty for
// none
typedef struct
{
    unsigned int animation;
    double frame;
    StatementWord bone;
} ArmatureMoment;

// The event of the kind `kind` with the name `name` at the end of the table. With no table the call counts it alone
static void armature_event_kept(Armature *armature, const ArmatureMoment *moment, double kind, StatementWord name,
                                StatementWord bone)
{
    const int frame = kind == ARMATURE_ACTION_FRAME;
    if (name.length == 0u)
    {
        return;
    }
    if (armature->events != EMBED_NULL)
    {
        const StatementWord own = armature_key_word((kind == ARMATURE_ACTION_SOUND) ? "soundEvent" : "playEvent");
        armature->events[armature->events_count] = (ArmatureEvent){.animation = moment->animation,
                                                                   .number = armature->events_count,
                                                                   .frame = moment->frame,
                                                                   .name = frame ? name : own,
                                                                   .text = frame ? bone : name};
    }
    armature->events_count += 1u;
}

// The events of the member `key` of the frame at `frame`, a name or a list of actions, whose kind is `kind` where an
// action gives none
static void armature_actions_read(Armature *armature, const ArmatureMoment *moment, unsigned int frame, const char *key,
                                  double kind)
{
    const JsonTree *const tree = armature->tree;
    unsigned int end = 0u;
    armature_event_kept(armature, moment, kind, armature_text(tree, frame, key), moment->bone);
    for (unsigned int action = armature_first(tree, frame, key, &end); action < end; action = tree->nodes[action].next)
    {
        const StatementWord play = armature_text(tree, action, "gotoAndPlay");
        const StatementWord bone = armature_text(tree, action, "bone");
        const double own = (play.length != 0u) ? ARMATURE_ACTION_PLAY : armature_number(tree, action, "type", kind);
        armature_event_kept(armature, moment, own, (play.length != 0u) ? play : armature_text(tree, action, "name"),
                            (bone.length != 0u) ? bone : moment->bone);
    }
}

// the events of the frames of the list `key` of the object at `at`
static void armature_frames_read(Armature *armature, unsigned int animation, unsigned int at, const char *key,
                                 StatementWord bone)
{
    const JsonTree *const tree = armature->tree;
    ArmatureMoment moment = {animation, 0.0, bone};
    unsigned int end = 0u;
    for (unsigned int frame = armature_first(tree, at, key, &end); frame < end; frame = tree->nodes[frame].next)
    {
        armature_actions_read(armature, &moment, frame, "event", ARMATURE_ACTION_FRAME);
        armature_actions_read(armature, &moment, frame, "sound", ARMATURE_ACTION_SOUND);
        armature_actions_read(armature, &moment, frame, "action", ARMATURE_ACTION_PLAY);
        armature_actions_read(armature, &moment, frame, "events", ARMATURE_ACTION_FRAME);
        armature_actions_read(armature, &moment, frame, "actions", ARMATURE_ACTION_PLAY);
        moment.frame += armature_number(tree, frame, "duration", 1.0);
    }
}

// the events of each animation, onto the table where it is there
static void armature_events_walked(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    const StatementWord none = {"", 0u};
    unsigned int end = 0u;
    unsigned int place = 0u;
    armature->events_count = 0u;
    for (unsigned int animation = armature_first(tree, armature->armature, "animation", &end); animation < end;
         animation = tree->nodes[animation].next)
    {
        unsigned int last = 0u;
        armature_frames_read(armature, place, animation, "frame", none);
        for (unsigned int bone = armature_first(tree, animation, "bone", &last); bone < last;
             bone = tree->nodes[bone].next)
        {
            armature_frames_read(armature, place, bone, "frame", armature_text(tree, bone, "name"));
        }
        for (unsigned int slot = armature_first(tree, animation, "slot", &last); slot < last;
             slot = tree->nodes[slot].next)
        {
            const unsigned int own =
                armature_named(tree, armature->armature, "slot", armature_text(tree, slot, "name"));
            const StatementWord bone = (own != REDDO2D_NONE) ? armature_text(tree, own, "parent") : none;
            armature_frames_read(armature, place, slot, "frame", bone);
            armature_frames_read(armature, place, slot, "displayFrame", bone);
        }
        place += 1u;
    }
}

// the order of two events: their animations, then their frames, then the order of the file
static int armature_event_order(const void *left, const void *right)
{
    const ArmatureEvent *const one = (const ArmatureEvent *)left;
    const ArmatureEvent *const other = (const ArmatureEvent *)right;
    if (one->animation != other->animation)
    {
        return (one->animation > other->animation) ? 1 : -1;
    }
    if (one->frame != other->frame)
    {
        return (one->frame > other->frame) ? 1 : -1;
    }
    return (one->number > other->number) - (one->number < other->number);
}

unsigned int armature_events_read(Armature *armature)
{
    armature_events_walked(armature);
    if (armature->events_count == 0u)
    {
        return REDDO2D_READ;
    }
    const embed_word bytes = (embed_word)armature->events_count * EMBED_SIZEOF(ArmatureEvent);
    ArmatureEvent *const events = (ArmatureEvent *)g_platform_guard->temporary_buf_alloc(bytes, armature->args->owner);
    void *const scratch =
        (events != EMBED_NULL) ? g_platform_guard->temporary_buf_alloc(bytes, armature->args->owner) : EMBED_NULL;
    if (scratch == EMBED_NULL)
    {
        if (events != EMBED_NULL)
        {
            g_platform_guard->buf_release(events, armature->args->owner);
        }
        return REDDO2D_NO_CELL;
    }
    armature->events = events;
    armature_events_walked(armature);
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = events, .bytes = EMBED_SIZEOF(ArmatureEvent), .scratch = scratch,
                     .count = armature->events_count, .order = armature_event_order);
    g_platform_guard->buf_release(scratch, armature->args->owner);
    return REDDO2D_READ;
}

void armature_events_put(Armature *armature)
{
    armature_open(armature, "events", '{');
    for (unsigned int at = 0u; at < armature->events_count; at += 1u)
    {
        int first = 1;
        for (unsigned int before = 0u; first && (before < at); before += 1u)
        {
            first = !armature_same(armature->events[before].name, armature->events[at].name);
        }
        if (first)
        {
            armature_word_key(armature, armature->events[at].name);
            armature_open(armature, EMBED_NULL, '{');
            armature_close(armature, '}');
        }
    }
    armature_close(armature, '}');
}

void armature_animation_events_put(Armature *armature, unsigned int animation)
{
    int open = 0;
    for (unsigned int at = 0u; at < armature->events_count; at += 1u)
    {
        const ArmatureEvent *const event = &armature->events[at];
        if (event->animation != animation)
        {
            continue;
        }
        if (!open)
        {
            armature_open(armature, "events", '[');
            open = 1;
        }
        armature_open(armature, EMBED_NULL, '{');
        armature_number_put(armature, "time", event->frame / armature->rate);
        armature_key(armature, "name");
        armature_word_put(armature, event->name);
        if (event->text.length != 0u)
        {
            armature_key(armature, "string");
            armature_word_put(armature, event->text);
        }
        armature_close(armature, '}');
    }
    if (open)
    {
        armature_close(armature, ']');
    }
}
