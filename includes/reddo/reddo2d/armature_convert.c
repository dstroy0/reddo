// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// armature_convert.c: the conversion of an armature of DragonBones, with its bones, its slots, its IK and its atlas.
// The read of the tree and the write of the JSON for the other parts are here too.
//
// Spine takes a bone after its parent, and DragonBones takes the two in any order. Thus the bones go out by their
// depth. A mesh has the place of a bone in the order of the file. The conversion gives it the place of the output
#include "armature_convert_internal.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the radians of one degree
#define ARMATURE_RADIANS (ARITH_PI / 180.0)
// the frames of a second where the file gives none
#define ARMATURE_RATE 24.0
// what the slots of one depth are apart in the draw order, as the runtime of DragonBones has it
#define ARMATURE_DEPTH 1000.0

// the word of the terminated text `text`
StatementWord armature_key_word(const char *key)
{
    // a key is below ARMATURE_KEY_BYTES
    return (StatementWord){
        key, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = key, .cap = ARMATURE_KEY_BYTES)};
}

int armature_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

StatementWord armature_text(const JsonTree *tree, unsigned int at, const char *key)
{
    const unsigned int member = json_child(tree, at, key);
    const StatementWord none = {"", 0u};
    return ((member != REDDO2D_NONE) && (tree->nodes[member].kind == JSON_STRING)) ? tree->nodes[member].text : none;
}

double armature_number(const JsonTree *tree, unsigned int at, const char *key, double other)
{
    const unsigned int member = json_child(tree, at, key);
    double number = other;
    const int read = (member != REDDO2D_NONE) && (tree->nodes[member].kind == JSON_VALUE) &&
                     (statement_number(tree->nodes[member].text, &number) == REDDO2D_READ);
    return read ? number : other;
}

int armature_truth(const JsonTree *tree, unsigned int at, const char *key, int other)
{
    const unsigned int member = json_child(tree, at, key);
    if (member == REDDO2D_NONE)
    {
        return other;
    }
    const StatementWord word = tree->nodes[member].text;
    return (word.length != 0u) && !json_word_is(word, "false") && !json_word_is(word, "0") &&
           !json_word_is(word, "null");
}

unsigned int armature_first(const JsonTree *tree, unsigned int at, const char *key, unsigned int *end)
{
    const unsigned int member = json_child(tree, at, key);
    const int holds = (member != REDDO2D_NONE) &&
                      ((tree->nodes[member].kind == JSON_LIST) || (tree->nodes[member].kind == JSON_OBJECT));
    *end = holds ? tree->nodes[member].next : 0u;
    return holds ? (member + 1u) : 0u;
}

unsigned int armature_named(const JsonTree *tree, unsigned int at, const char *key, StatementWord name)
{
    unsigned int end = 0u;
    unsigned int found = REDDO2D_NONE;
    for (unsigned int item = armature_first(tree, at, key, &end); (found == REDDO2D_NONE) && (item < end);
         item = tree->nodes[item].next)
    {
        found = armature_same(armature_text(tree, item, "name"), name) ? item : REDDO2D_NONE;
    }
    return found;
}

double armature_turn(double turn)
{
    const double whole = arith_floor((turn + 180.0) / 360.0);
    return turn - (whole * 360.0);
}

ArmatureTransform armature_transform(const JsonTree *tree, unsigned int at, const char *key)
{
    ArmatureTransform made = {.scale_x = 1.0, .scale_y = 1.0};
    const unsigned int from = json_child(tree, at, key);
    if (from == REDDO2D_NONE)
    {
        return made;
    }
    made.x = armature_number(tree, from, "x", 0.0);
    made.y = armature_number(tree, from, "y", 0.0);
    made.scale_x = armature_number(tree, from, "scX", 1.0);
    made.scale_y = armature_number(tree, from, "scY", 1.0);
    made.turn = armature_turn(armature_number(tree, from, "skY", 0.0));
    // the turn of the y axis goes from that of the x axis
    made.skew = armature_turn(armature_number(tree, from, "skX", 0.0)) - made.turn;
    return made;
}

ArmatureMatrix armature_matrix(ArmatureTransform transform)
{
    const double across = transform.turn * ARMATURE_RADIANS;
    const double down = (transform.turn + transform.skew) * ARMATURE_RADIANS;
    return (ArmatureMatrix){.a = arith_cos(across) * transform.scale_x,
                            .b = arith_sin(across) * transform.scale_x,
                            .c = -arith_sin(down) * transform.scale_y,
                            .d = arith_cos(down) * transform.scale_y,
                            .x = transform.x,
                            .y = transform.y};
}

// the comma before the next value where one is due
static void armature_comma(Armature *armature)
{
    mmgr_line_put(armature->out, (armature->comma != 0u) ? "," : "");
    armature->comma = 0u;
}

void armature_key(Armature *armature, const char *key)
{
    armature_comma(armature);
    mmgr_line_ch(armature->out, '"');
    mmgr_line_put(armature->out, key);
    mmgr_line_put(armature->out, "\":");
}

void armature_open(Armature *armature, const char *key, char bracket)
{
    if (key != EMBED_NULL)
    {
        armature_key(armature, key);
    }
    armature_comma(armature);
    mmgr_line_ch(armature->out, bracket);
}

void armature_close(Armature *armature, char bracket)
{
    mmgr_line_ch(armature->out, bracket);
    armature->comma = 1u;
}

void armature_word_put(Armature *armature, StatementWord word)
{
    armature_comma(armature);
    mmgr_line_ch(armature->out, '"');
    json_string_put(armature->out, word, armature->tree->entities);
    mmgr_line_ch(armature->out, '"');
    armature->comma = 1u;
}

void armature_word_key(Armature *armature, StatementWord key)
{
    armature_word_put(armature, key);
    mmgr_line_ch(armature->out, ':');
    armature->comma = 0u;
}

void armature_value_put(Armature *armature, double value)
{
    armature_comma(armature);
    // a zero with a sign is a zero
    mmgr_line_general(armature->out, (value == 0.0) ? 0.0 : value, 9u, 0u, EMBED_FALSE);
    armature->comma = 1u;
}

void armature_number_put(Armature *armature, const char *key, double value)
{
    armature_key(armature, key);
    armature_value_put(armature, value);
}

void armature_text_put(Armature *armature, const char *key, const char *text)
{
    armature_key(armature, key);
    mmgr_line_ch(armature->out, '"');
    mmgr_line_put(armature->out, text);
    mmgr_line_ch(armature->out, '"');
    armature->comma = 1u;
}

void armature_color_put(Armature *armature, const char *key, const double *parts, unsigned int count)
{
    armature_key(armature, key);
    mmgr_line_ch(armature->out, '"');
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const double held = (parts[at] < 0.0) ? 0.0 : ((parts[at] > 1.0) ? 1.0 : parts[at]);
        // the bounds above hold the byte
        mmgr_line_hex(armature->out, (unsigned long long)arith_round(held * 255.0), 2u);
    }
    mmgr_line_ch(armature->out, '"');
    armature->comma = 1u;
}

void armature_noted(const Armature *armature, StatementWord name, const char *text)
{
    if (armature->notes != EMBED_NULL)
    {
        (void)mmgr_line_put_n(&armature->notes->line, name.text, name.length);
        mmgr_line_put(&armature->notes->line, ": ");
        mmgr_line_put(&armature->notes->line, text);
        mmgr_line_ch(&armature->notes->line, '\n');
    }
}

int armature_color(const JsonTree *tree, unsigned int color, double *light, double *dark)
{
    static const char *const s_parts[] = {"rM", "gM", "bM", "aM"};
    static const char *const s_offsets[] = {"rO", "gO", "bO", "aO"};
    int tinted = 0;
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const int has = color != REDDO2D_NONE;
        const double part = has ? (armature_number(tree, color, s_parts[at], 100.0) / 100.0) : 1.0;
        const double offset = has ? (armature_number(tree, color, s_offsets[at], 0.0) / 255.0) : 0.0;
        // Spine puts the dark color where the image is black, and the light one where it is white
        light[at] = part + offset;
        tinted = tinted || ((at < 3u) && (offset != 0.0));
        if (at < 3u)
        {
            dark[at] = offset;
        }
    }
    return tinted;
}

// 1 where a frame of the list `key` of the timeline at `timeline` has a color with an offset
static int armature_frames_tinted(const JsonTree *tree, unsigned int timeline, const char *key)
{
    unsigned int end = 0u;
    int tinted = 0;
    for (unsigned int frame = armature_first(tree, timeline, key, &end); !tinted && (frame < end);
         frame = tree->nodes[frame].next)
    {
        double light[4];
        double dark[3];
        const unsigned int value = json_child(tree, frame, "value");
        const unsigned int color = (value != REDDO2D_NONE) ? value : json_child(tree, frame, "color");
        tinted = armature_color(tree, color, light, dark);
    }
    return tinted;
}

int armature_slot_tinted(const Armature *armature, unsigned int slot)
{
    const JsonTree *const tree = armature->tree;
    const StatementWord name = armature_text(tree, slot, "name");
    double light[4];
    double dark[3];
    int tinted = armature_color(tree, json_child(tree, slot, "color"), light, dark);
    unsigned int end = 0u;
    for (unsigned int animation = armature_first(tree, armature->armature, "animation", &end);
         !tinted && (animation < end); animation = tree->nodes[animation].next)
    {
        const unsigned int timeline = armature_named(tree, animation, "slot", name);
        tinted = (timeline != REDDO2D_NONE) && (armature_frames_tinted(tree, timeline, "colorFrame") ||
                                                armature_frames_tinted(tree, timeline, "frame"));
    }
    return tinted;
}

// The bones of the armature in the order of the output, a parent before its children. The answer is REDDO2D_READ, or
// REDDO2D_TOO_LARGE. A bone whose parent is not there is a root
static unsigned int armature_bones_laid(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    unsigned int end = 0u;
    for (unsigned int bone = armature_first(tree, armature->armature, "bone", &end); bone < end;
         bone = tree->nodes[bone].next)
    {
        // one more bone can come before them
        if (armature->bones_count == (REDDO2D_BONES - 1u))
        {
            return REDDO2D_TOO_LARGE;
        }
        armature->bones[armature->bones_count] = bone;
        armature->bones_count += 1u;
    }
    unsigned int roots = 0u;
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        const StatementWord parent = armature_text(tree, armature->bones[at], "parent");
        armature->parents[at] = REDDO2D_NONE;
        armature->places[at] = REDDO2D_NONE;
        for (unsigned int other = 0u; (parent.length != 0u) && (other < armature->bones_count); other += 1u)
        {
            const int is = (other != at) && armature_same(armature_text(tree, armature->bones[other], "name"), parent);
            armature->parents[at] = is ? other : armature->parents[at];
        }
        roots += (armature->parents[at] == REDDO2D_NONE) ? 1u : 0u;
    }
    armature->rooted = (roots > 1u) ? 1u : 0u;
    unsigned int count = 0u;
    unsigned int before = REDDO2D_NONE;
    int waits = 1;
    // The target of an IK goes before the bones of that IK, as the runtime has it. A pass that places no bone ends that
    // rule. The next such pass is the last one, as the other bones then hold each other
    while ((count < armature->bones_count) && ((count != before) || waits))
    {
        waits = waits && (count != before);
        before = count;
        for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
        {
            const unsigned int parent = armature->parents[at];
            const int ready = (armature->places[at] == REDDO2D_NONE) &&
                              ((parent == REDDO2D_NONE) || (armature->places[parent] != REDDO2D_NONE)) &&
                              (!waits || (armature_bone_waits(armature, at) == 0u));
            armature->places[at] = ready ? (count + armature->rooted) : armature->places[at];
            armature->placed[ready ? count : (REDDO2D_BONES - 1u)] = at;
            count += ready ? 1u : 0u;
        }
    }
    return (count == armature->bones_count) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
}

// The name of the bone that goes before more than one root
static const char *armature_root_name(const Armature *armature)
{
    static const char s_root[] = "root";
    const StatementWord name = {s_root, EMBED_SIZEOF(s_root) - 1u};
    return (armature_named(armature->tree, armature->armature, "bone", name) == REDDO2D_NONE) ? s_root
                                                                                              : "armature_root";
}

void armature_helper_put(Armature *armature, StatementWord name)
{
    armature_comma(armature);
    mmgr_line_ch(armature->out, '"');
    json_string_put(armature->out, name, armature->tree->entities);
    mmgr_line_put(armature->out, ARMATURE_HELPER_END "\"");
    armature->comma = 1u;
}

// the parent of the bone at the place `at` of the file, where it has one
static void armature_parent_put(Armature *armature, unsigned int at)
{
    const unsigned int parent = armature->parents[at];
    if (parent != REDDO2D_NONE)
    {
        armature_key(armature, "parent");
        armature_word_put(armature, armature_text(armature->tree, armature->bones[parent], "name"));
    }
    else if (armature->rooted != 0u)
    {
        armature_text_put(armature, "parent", armature_root_name(armature));
    }
}

// the bone at the place `at` of the file as a bone of Spine
static void armature_bone_put(Armature *armature, unsigned int at)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int bone = armature->bones[at];
    const unsigned int bent = armature->bent[at];
    const int held = bent == ARMATURE_BENT_FIRST;
    ArmatureTransform transform =
        ((bent == ARMATURE_BENT_LEAN) || (bent == ARMATURE_BENT_WHOLE)) ? armature->setups[at] : armature->bases[at];
    const int whole = held || (bent == ARMATURE_BENT_WHOLE) || (bent == ARMATURE_BENT_PLAIN);
    const int turns = whole || (armature->turns[at] != 0u);
    const int scales = whole || (armature->scales[at] != 0u);
    const StatementWord name = armature_text(tree, bone, "name");
    if (held)
    {
        armature_open(armature, EMBED_NULL, '{');
        armature_key(armature, "name");
        armature_helper_put(armature, name);
        armature_parent_put(armature, at);
        armature_number_put(armature, "x", transform.x);
        armature_number_put(armature, "y", -transform.y);
        armature_number_put(armature, "rotation", -armature->setups[at].turn);
        armature_text_put(armature, "inherit", "noScale");
        armature_close(armature, '}');
        transform.x = 0.0;
        transform.y = 0.0;
    }
    armature_open(armature, EMBED_NULL, '{');
    armature_key(armature, "name");
    armature_word_put(armature, name);
    if (held)
    {
        armature_key(armature, "parent");
        armature_helper_put(armature, name);
    }
    else
    {
        armature_parent_put(armature, at);
    }
    armature_number_put(armature, "length", armature_number(tree, bone, "length", 0.0));
    armature_number_put(armature, "x", transform.x);
    armature_number_put(armature, "y", -transform.y);
    armature_number_put(armature, "rotation", -transform.turn);
    armature_number_put(armature, "scaleX", transform.scale_x);
    armature_number_put(armature, "scaleY", transform.scale_y);
    armature_number_put(armature, "shearY", -transform.skew);
    armature_text_put(armature, "inherit",
                      turns ? (scales ? "normal" : "noScale")
                            : (scales ? "noRotationOrReflection" : "onlyTranslation"));
    armature_close(armature, '}');
    if (json_word_is(armature_text(tree, bone, "type"), "surface"))
    {
        armature_noted(armature, name, "a surface has no match, and it goes in as a bone");
    }
    if (!armature_truth(tree, bone, "inheritTranslation", 1))
    {
        armature_noted(armature, name, "a bone that does not move with its parent has no match, and it moves with it");
    }
}

// The place of each bone in the output again, as a helper bone goes before its bone. The answer is REDDO2D_READ, or
// REDDO2D_TOO_LARGE
static unsigned int armature_places_put(Armature *armature)
{
    unsigned int place = armature->rooted;
    for (unsigned int each = 0u; each < armature->bones_count; each += 1u)
    {
        const unsigned int at = armature->placed[each];
        place += (armature->bent[at] == ARMATURE_BENT_FIRST) ? 1u : 0u;
        armature->places[at] = place;
        place += 1u;
    }
    return (place <= REDDO2D_BONES) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}

static void armature_bones_put(Armature *armature)
{
    armature_open(armature, "bones", '[');
    if (armature->rooted != 0u)
    {
        armature_open(armature, EMBED_NULL, '{');
        armature_text_put(armature, "name", armature_root_name(armature));
        armature_close(armature, '}');
    }
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        armature_bone_put(armature, armature->placed[at]);
    }
    armature_close(armature, ']');
}

// the order of two slots
static int armature_slot_order(const void *left, const void *right)
{
    const double one = ((const ArmatureSlot *)left)->order;
    const double other = ((const ArmatureSlot *)right)->order;
    return (one > other) - (one < other);
}

// The slots of the armature in their draw order. The answer is REDDO2D_READ, REDDO2D_TOO_LARGE or REDDO2D_NO_CELL
static unsigned int armature_slots_laid(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    unsigned int end = 0u;
    for (unsigned int slot = armature_first(tree, armature->armature, "slot", &end); slot < end;
         slot = tree->nodes[slot].next)
    {
        if (armature->slots_count == REDDO2D_SLOTS)
        {
            return REDDO2D_TOO_LARGE;
        }
        const double depth = armature_number(tree, slot, "zIndex", 0.0) * ARMATURE_DEPTH;
        armature->slots[armature->slots_count] = (ArmatureSlot){depth + (double)armature->slots_count, slot};
        armature->slots_count += 1u;
    }
    if (armature->slots_count == 0u)
    {
        return REDDO2D_READ;
    }
    void *const scratch = g_platform_guard->temporary_buf_alloc(
        (embed_word)armature->slots_count * EMBED_SIZEOF(ArmatureSlot), armature->args->owner);
    if (scratch == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = armature->slots, .bytes = EMBED_SIZEOF(ArmatureSlot),
                     .scratch = scratch, .count = armature->slots_count, .order = armature_slot_order);
    g_platform_guard->buf_release(scratch, armature->args->owner);
    return REDDO2D_READ;
}

// the blend mode of the slot at `slot` in the words of Spine, EMBED_NULL for one that Spine does not have
static const char *armature_blend(const JsonTree *tree, unsigned int slot)
{
    static const char *const s_words[][3] = {{"normal", "0", "normal"},
                                             {"add", "1", "additive"},
                                             {"multiply", "10", "multiply"},
                                             {"screen", "12", "screen"}};
    const unsigned int member = json_child(tree, slot, "blendMode");
    if ((member == REDDO2D_NONE) || (tree->nodes[member].text.length == 0u) ||
        json_word_is(tree->nodes[member].text, "null"))
    {
        return s_words[0][2];
    }
    const char *found = EMBED_NULL;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_words) / EMBED_SIZEOF(s_words[0])); at += 1u)
    {
        const int is = json_word_is(tree->nodes[member].text, s_words[at][0]) ||
                       json_word_is(tree->nodes[member].text, s_words[at][1]);
        found = is ? s_words[at][2] : found;
    }
    return found;
}

static void armature_slots_put(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    armature_open(armature, "slots", '[');
    for (unsigned int at = 0u; at < armature->slots_count; at += 1u)
    {
        const unsigned int slot = armature->slots[at].node;
        const StatementWord name = armature_text(tree, slot, "name");
        const char *const blend = armature_blend(tree, slot);
        const double place = armature_number(tree, slot, "displayIndex", 0.0);
        char key[ARMATURE_KEY_BYTES];
        double light[4];
        double dark[3];
        (void)armature_color(tree, json_child(tree, slot, "color"), light, dark);
        light[3] *= armature_number(tree, slot, "alpha", 1.0);
        armature_open(armature, EMBED_NULL, '{');
        armature_key(armature, "name");
        armature_word_put(armature, name);
        armature_key(armature, "bone");
        armature_word_put(armature, armature_text(tree, slot, "parent"));
        armature_color_put(armature, "color", light, 4u);
        if (armature_slot_tinted(armature, slot))
        {
            armature_color_put(armature, "dark", dark, 3u);
        }
        // the comparison comes first, and thus the cast holds the place
        if ((place >= 0.0) && (place < (double)REDDO2D_ATTACHMENTS) &&
            (armature_display_key(armature, name, (unsigned int)place, key) != 0u))
        {
            armature_key(armature, "attachment");
            armature_word_put(armature, armature_key_word(key));
        }
        armature_text_put(armature, "blend", (blend != EMBED_NULL) ? blend : "normal");
        armature_close(armature, '}');
        if (blend == EMBED_NULL)
        {
            armature_noted(armature, name, "this blend mode has no match, and the slot has the normal one");
        }
    }
    armature_close(armature, ']');
}

static void armature_ik_put(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    unsigned int end = 0u;
    unsigned int order = 0u;
    armature_open(armature, "ik", '[');
    for (unsigned int ik = armature_first(tree, armature->armature, "ik", &end); ik < end; ik = tree->nodes[ik].next)
    {
        const StatementWord name = armature_text(tree, ik, "name");
        const StatementWord bone = armature_text(tree, ik, "bone");
        const StatementWord target = armature_text(tree, ik, "target");
        const unsigned int own = armature_named(tree, armature->armature, "bone", bone);
        if ((own == REDDO2D_NONE) || (armature_named(tree, armature->armature, "bone", target) == REDDO2D_NONE))
        {
            armature_noted(armature, name, "an IK with no bone or no target stays out");
            continue;
        }
        const StatementWord parent = armature_text(tree, own, "parent");
        armature_open(armature, EMBED_NULL, '{');
        armature_key(armature, "name");
        armature_word_put(armature, name);
        armature_number_put(armature, "order", (double)order);
        armature_open(armature, "bones", '[');
        if ((armature_number(tree, ik, "chain", 0.0) > 0.0) && (parent.length != 0u))
        {
            armature_word_put(armature, parent);
        }
        armature_word_put(armature, bone);
        armature_close(armature, ']');
        armature_key(armature, "target");
        armature_word_put(armature, target);
        armature_number_put(armature, "mix", armature_number(tree, ik, "weight", 1.0));
        armature_key(armature, "bendPositive");
        // a bend turns the other way where y goes the other way
        mmgr_line_put(armature->out, armature_truth(tree, ik, "bendPositive", 1) ? "false" : "true");
        armature->comma = 1u;
        armature_close(armature, '}');
        order += 1u;
    }
    armature_close(armature, ']');
}

static void armature_head_put(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int box = json_child(tree, armature->armature, "aabb");
    armature_open(armature, "skeleton", '{');
    armature_text_put(armature, "spine", "4.2.43");
    if (box != REDDO2D_NONE)
    {
        const double height = armature_number(tree, box, "height", 0.0);
        armature_number_put(armature, "x", armature_number(tree, box, "x", 0.0));
        armature_number_put(armature, "y", -(armature_number(tree, box, "y", 0.0) + height));
        armature_number_put(armature, "width", armature_number(tree, box, "width", 0.0));
        armature_number_put(armature, "height", height);
    }
    armature_number_put(armature, "fps", armature->rate);
    armature_text_put(armature, "images", "./images/");
    armature_close(armature, '}');
}

// The default skin of the armature, the one of the name `default` or of no name, and else the first one
static unsigned int armature_default_skin(const JsonTree *tree, unsigned int armature)
{
    unsigned int end = 0u;
    unsigned int found = REDDO2D_NONE;
    int own = 0;
    for (unsigned int skin = armature_first(tree, armature, "skin", &end); skin < end; skin = tree->nodes[skin].next)
    {
        const StatementWord name = armature_text(tree, skin, "name");
        const int is = !own && ((name.length == 0u) || json_word_is(name, "default"));
        found = (is || (found == REDDO2D_NONE)) ? skin : found;
        own = own || is;
    }
    return found;
}

// the parts of the armature onto the output, one after the other: the answer of the first refusal
static unsigned int armature_put(Armature *armature)
{
    unsigned int answer = armature_bones_laid(armature);
    answer = (answer == REDDO2D_READ) ? armature_slots_laid(armature) : answer;
    answer = (answer == REDDO2D_READ) ? armature_bent_found(armature) : answer;
    answer = (answer == REDDO2D_READ) ? armature_places_put(armature) : answer;
    answer = (answer == REDDO2D_READ) ? armature_events_read(armature) : answer;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    armature_open(armature, EMBED_NULL, '{');
    armature_head_put(armature);
    armature_bones_put(armature);
    armature_slots_put(armature);
    armature_ik_put(armature);
    answer = armature_skins_put(armature);
    armature_events_put(armature);
    answer = (answer == REDDO2D_READ) ? armature_animations_put(armature) : answer;
    armature_close(armature, '}');
    mmgr_line_ch(armature->out, '\n');
    if (armature->events != EMBED_NULL)
    {
        g_platform_guard->buf_release(armature->events, armature->args->owner);
    }
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(armature->out)) ? REDDO2D_TOO_LARGE : answer;
}

// the text `text` of `length` bytes of DragonBones as its tree into `built`: the answer of the read
static unsigned int armature_built(const Reddo2dArmatureConvertCfg *args, const char *text, unsigned int length,
                                   JsonBuilt *built)
{
    unsigned int root = 0u;
    return json_text_built(&(Reddo2dJsonTextCfg){.text = text,
                                                 .length = length,
                                                 .program = REDDO2D_JSON_DRAGONBONES,
                                                 .owner = args->owner,
                                                 .root_out = &root,
                                                 .line_out = args->line_out},
                           built);
}

// The armature of `args` with its tree `tree` and the tree of its atlas. The answer is that of the conversion
static unsigned int armature_converted(const Reddo2dArmatureConvertCfg *args, const JsonTree *tree,
                                       const JsonTree *atlas)
{
    unsigned int end = 0u;
    unsigned int count = 0u;
    unsigned int found = REDDO2D_NONE;
    for (unsigned int item = armature_first(tree, 0u, "armature", &end); item < end; item = tree->nodes[item].next)
    {
        found = (count == args->armature) ? item : found;
        count += 1u;
    }
    *args->count_out = count;
    if (found == REDDO2D_NONE)
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    const StatementWord name = armature_text(tree, found, "name");
    VerbaLinea line = mmgr_line_over(args->name_out, REDDO2D_CHAIN_BYTES);
    (void)mmgr_line_put_n(&line, name.text, name.length);
    (void)mmgr_line_finish(&line);
    if (!mmgr_line_ok(&line))
    {
        return REDDO2D_TEXT_LONG;
    }
    Armature *const armature = (Armature *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(Armature), args->owner);
    if (armature == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = armature, .val = 0, .bytes = EMBED_SIZEOF(*armature));
    armature->args = args;
    armature->tree = tree;
    armature->atlas = atlas;
    armature->out = &args->text_out->line;
    armature->notes = args->notes_out;
    armature->armature = found;
    armature->skin = armature_default_skin(tree, found);
    const double rate = armature_number(tree, found, "frameRate", armature_number(tree, 0u, "frameRate", 0.0));
    armature->rate = (rate > 0.0) ? rate : ARMATURE_RATE;
    const unsigned int answer = armature_put(armature);
    g_platform_guard->buf_release(armature, args->owner);
    return answer;
}

unsigned int reddo2d_armature_convert_skeleton(const Reddo2dArmatureConvertCfg *args)
{
    JsonBuilt built;
    JsonBuilt atlas;
    unsigned int answer = armature_built(args, args->text, args->length, &built);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const int sized = args->atlas != EMBED_NULL;
    answer = sized ? armature_built(args, args->atlas, args->atlas_length, &atlas) : REDDO2D_READ;
    if (answer == REDDO2D_READ)
    {
        answer = armature_converted(args, &built.tree, sized ? &atlas.tree : EMBED_NULL);
        if (sized)
        {
            json_text_built_ended(&atlas, args->owner);
        }
    }
    json_text_built_ended(&built, args->owner);
    return answer;
}

// the line `<key>: <one>, <other>` of an atlas
static void armature_pair_put(VerbaLinea *out, const char *key, double one, double other)
{
    mmgr_line_put(out, key);
    mmgr_line_general(out, one, 9u, 0u, EMBED_FALSE);
    mmgr_line_put(out, ", ");
    mmgr_line_general(out, other, 9u, 0u, EMBED_FALSE);
    mmgr_line_ch(out, '\n');
}

unsigned int reddo2d_armature_convert_atlas(const Reddo2dArmatureConvertCfg *args)
{
    JsonBuilt built;
    const unsigned int answer = armature_built(args, args->atlas, args->atlas_length, &built);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const JsonTree *const tree = &built.tree;
    VerbaLinea *const out = &args->text_out->line;
    json_string_put(out, armature_text(tree, 0u, "imagePath"), tree->entities);
    mmgr_line_ch(out, '\n');
    armature_pair_put(out, "size: ", armature_number(tree, 0u, "width", 0.0), armature_number(tree, 0u, "height", 0.0));
    mmgr_line_put(out, "format: RGBA8888\nfilter: Linear, Linear\nrepeat: none\n");
    unsigned int end = 0u;
    for (unsigned int region = armature_first(tree, 0u, "SubTexture", &end); region < end;
         region = tree->nodes[region].next)
    {
        const double width = armature_number(tree, region, "width", 0.0);
        const double height = armature_number(tree, region, "height", 0.0);
        const int turned = armature_truth(tree, region, "rotated", 0);
        // a turned region lies on the page with its two sides in the place of each other
        const double wide = turned ? height : width;
        const double high = turned ? width : height;
        const double across = armature_number(tree, region, "frameWidth", -1.0);
        const double down = armature_number(tree, region, "frameHeight", -1.0);
        const int framed = (across > 0.0) && (down > 0.0);
        const double left = framed ? -armature_number(tree, region, "frameX", 0.0) : 0.0;
        const double top = framed ? -armature_number(tree, region, "frameY", 0.0) : 0.0;
        json_string_put(out, armature_text(tree, region, "name"), tree->entities);
        // DragonBones turns a region with the clock, and the turns of Spine go against it
        mmgr_line_put(out, turned ? "\n  rotate: 270\n" : "\n  rotate: false\n");
        armature_pair_put(out, "  xy: ", armature_number(tree, region, "x", 0.0),
                          armature_number(tree, region, "y", 0.0));
        armature_pair_put(out, "  size: ", wide, high);
        armature_pair_put(out, "  orig: ", framed ? across : wide, framed ? down : high);
        // the offset of Spine goes from the bottom of the frame
        armature_pair_put(out, "  offset: ", left, framed ? (down - high - top) : 0.0);
        mmgr_line_put(out, "  index: -1\n");
    }
    json_text_built_ended(&built, args->owner);
    return mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}
