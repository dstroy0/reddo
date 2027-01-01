// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_constraint_rule_test.c: the check of the rows of the properties of a constraint, and of the values of a
// constraint for them, with no editor. The skeleton has a constraint of each kind and one animation
#include "../../../../../includes/reddo/reddo2d/dopesheet.h"
#include "../../../../../includes/reddo/reddo2d/skeleton_word.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_constraint_rule.h"
#include "../../check/check.h"
#include "base/arith/arith.h"
#include "platform/platform.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the cell of the tables of the skeleton, at the alignment of a double
#define CHECK_CELL_DOUBLES (1u << 14u)
// the places of the constraints in the text
#define CHECK_IK 0u
#define CHECK_TRANSFORM 1u
#define CHECK_PATH 2u
#define CHECK_PHYSICS 3u
#define CHECK_SLIDER 4u
#define CHECK_REACHED 5u
static double s_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dPose s_pose;
static const ReddoSkeletonConstraintRule *s_rules[REDDO_SKELETON_CONSTRAINT_ROWS];
static const char s_text[] = "skeleton limb\n"
                             "fps 10\n"
                             "bone root\n"
                             "bone root.leg x 6 y 2 length 4\n"
                             "bone hand x 1 y 5\n"
                             "slot root.rail\n"
                             "ik reach bones root.leg target hand mix 0\n"
                             "transform follow bones root.leg target hand mixRotate 0 mixX 0 mixScaleX 0 mixShearY 0\n"
                             "path ride bones root.leg target root.rail mixRotate 0 mixX 0\n"
                             "physics swing bone root.leg gravityGlobal true\n"
                             "slider glide animation sway time 0.3\n"
                             "slider lean animation sway bone hand property scaleX from 2 to 0.5 scale 0.25 max 1\n"
                             "animation sway\n"
                             "time 0\n"
                             "reach.mix(0 0)\n"
                             "swing.reset()\n"
                             "physics gravity(2)\n"
                             "time 1\n"
                             "reach.mix(0 0)\n"
                             "end\n";

// 1 where the text of the check reads into the skeleton, with its setup pose
static int skeleton_read(void)
{
    const unsigned int length = (unsigned int)(EMBED_SIZEOF(s_text) - 1u);
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    if ((EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = s_text, .length = length,
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return 0;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &s_skeleton);
    if (EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = s_text, .length = length, .skeleton = &s_skeleton,
                   .owner = g_view_owner, .line_out = &line) != REDDO2D_READ)
    {
        return 0;
    }
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &s_skeleton, .pose = &s_pose);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
    return 1;
}

// the constraint `constraint` at the frame `frame` of the animation, or of the setup pose where `animates` is 0
static ReddoSkeletonConstraintRead constraint_at(unsigned int constraint, int animates, unsigned int frame)
{
    return EMBED_CALL(reddo_skeleton_constraint_rule.read, ReddoSkeletonConstraintRuleCfg, .skeleton_read = &s_skeleton,
                      .pose_read = &s_pose, .constraint = constraint, .animates = animates,
                      .animation = animates ? 0u : REDDO2D_NONE, .place = frame * REDDO2D_DOPESHEET_PARTS);
}

// The rule of the constraint `read` whose key in the statement is `word`, with the rules of its kind in the table.
// EMBED_NULL for none
static const ReddoSkeletonConstraintRule *rule_found(const ReddoSkeletonConstraintRead *read, const char *word)
{
    const ReddoSkeletonConstraintRule *found = EMBED_NULL;
    const unsigned int count = EMBED_CALL(reddo_skeleton_constraint_rule.ruled, ReddoSkeletonConstraintRuleCfg,
                                          .read_from = read, .rules_out = s_rules);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const int valued =
            EMBED_CALL(reddo_skeleton_constraint_rule.valued, ReddoSkeletonConstraintRuleCfg, .rule = s_rules[at]);
        const int own = valued && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .other = word, .cap = REDDO2D_CHAIN_BYTES,
                                             .src = skeleton_key_word(SKELETON_RULES_IK + read->kind, STATEMENT_NUMBER,
                                                                      s_rules[at]->value));
        found = own ? s_rules[at] : found;
    }
    return found;
}

static int word_is(const char *text, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = other, .cap = REDDO2D_CHAIN_BYTES);
}

static void read_checked(void)
{
    const ReddoSkeletonConstraintRead ik = constraint_at(CHECK_IK, 1, 0u);
    check_that(ik.found && (ik.kind == REDDO2D_CONSTRAINT_IK) && (ik.links == 1u) &&
                   word_is(ik.names[REDDO_CONSTRAINT_BONES], "leg") &&
                   word_is(ik.names[REDDO_CONSTRAINT_TARGET], "hand"),
               "the read has the kind of the constraint, its bone and its target");
    check_that((ik.bone_lines[0] == s_skeleton.bones[1].line) && (ik.target_line == s_skeleton.bones[2].line),
               "the read has the lines of the bone and of the target");
    check_that((rule_found(&ik, "compress") != EMBED_NULL) && (rule_found(&ik, "softness") == EMBED_NULL),
               "an ik of one bone has Compress and no Softness");
    const unsigned int mix = REDDO_CONSTRAINT_BIT(REDDO2D_TIMELINE_MIX);
    check_that(((ik.keyed & mix) != 0u) && ((constraint_at(CHECK_IK, 1, 5u).keyed & mix) == 0u) &&
                   (constraint_at(CHECK_IK, 0, 0u).keyed == 0u),
               "a timeline has its bit at the frame of a key alone, and none in setup mode");
    check_that((ik.physics == (1ULL << CHECK_PHYSICS)) && (ik.reset == (1ULL << CHECK_PHYSICS)),
               "the read has the physics constraints and their reset keys");
    check_that((constraint_at(CHECK_PHYSICS, 1, 0u).keyed & REDDO_CONSTRAINT_BIT(REDDO2D_TIMELINE_GRAVITY)) != 0u,
               "a global value of a constraint has the key that all of them share");
}

static void states_checked(void)
{
    const ReddoSkeletonConstraintRead keyed = constraint_at(CHECK_IK, 1, 0u);
    const ReddoSkeletonConstraintRead plain = constraint_at(CHECK_IK, 1, 5u);
    const ReddoSkeletonConstraintRule *const rule = rule_found(&keyed, "mix");
    check_that(rule != EMBED_NULL, "an ik has a mix");
    if (rule == EMBED_NULL)
    {
        return;
    }
    const unsigned int held = EMBED_CALL(reddo_skeleton_constraint_rule.state, ReddoSkeletonConstraintRuleCfg,
                                         .rule = rule, .read_from = &keyed, .animates = 1);
    const unsigned int none = EMBED_CALL(reddo_skeleton_constraint_rule.state, ReddoSkeletonConstraintRuleCfg,
                                         .rule = rule, .read_from = &plain, .animates = 1);
    const unsigned int changed =
        EMBED_CALL(reddo_skeleton_constraint_rule.state, ReddoSkeletonConstraintRuleCfg, .rule = rule,
                   .read_from = &plain, .animates = 1, .changed = REDDO_CONSTRAINT_BIT(REDDO2D_TIMELINE_MIX));
    const unsigned int off = EMBED_CALL(reddo_skeleton_constraint_rule.state, ReddoSkeletonConstraintRuleCfg,
                                        .rule = rule, .read_from = &plain);
    check_that((held == REDDO_SKELETON_EDITOR_KEY_KEYED) && (none == REDDO_SKELETON_EDITOR_KEY_NONE) &&
                   (changed == REDDO_SKELETON_EDITOR_KEY_CHANGED) && (off == REDDO_SKELETON_EDITOR_KEY_OFF),
               "the key button shows a key, no key, a change, and nothing in setup mode");
    const ReddoSkeletonConstraintRule *const scale = rule_found(&keyed, "scaleY");
    check_that(!EMBED_CALL(reddo_skeleton_constraint_rule.locked, ReddoSkeletonConstraintRuleCfg, .rule = rule,
                           .animates = 1) &&
                   EMBED_CALL(reddo_skeleton_constraint_rule.locked, ReddoSkeletonConstraintRuleCfg, .rule = scale,
                              .animates = 1) &&
                   !EMBED_CALL(reddo_skeleton_constraint_rule.locked, ReddoSkeletonConstraintRuleCfg, .rule = scale,
                               .setup = 1),
               "a value with no timeline takes its change in setup mode alone");
}

// The values of an ik copied, with another mix and another value that has no timeline, and pasted in animate mode
static void pasted_checked(void)
{
    ReddoSkeletonConstraintRead ik = constraint_at(CHECK_IK, 1, 5u);
    const ReddoSkeletonConstraintRule *const mix = rule_found(&ik, "mix");
    const ReddoSkeletonConstraintRule *const compress = rule_found(&ik, "compress");
    check_that((mix != EMBED_NULL) && (compress != EMBED_NULL), "an ik has a mix and Compress");
    if ((mix == EMBED_NULL) || (compress == EMBED_NULL))
    {
        return;
    }
    const unsigned int rules = EMBED_CALL(reddo_skeleton_constraint_rule.ruled, ReddoSkeletonConstraintRuleCfg,
                                          .read_from = &ik, .rules_out = s_rules);
    double copied[REDDO2D_CONSTRAINT_VALUES];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = copied, .src = ik.values, .bytes = EMBED_SIZEOF(copied));
    // each check of a setup value turned, as none of them has a timeline
    for (unsigned int row = 0u; row < rules; row += 1u)
    {
        const int plain =
            (s_rules[row]->timeline == REDDO2D_NONE) && (s_rules[row]->type == REDDO_SKELETON_CONSTRAINT_CHECK);
        copied[s_rules[row]->value] = plain ? (1.0 - ik.values[s_rules[row]->value]) : copied[s_rules[row]->value];
    }
    ReddoSkeletonConstraintRead kept = ik;
    const unsigned int none =
        EMBED_CALL(reddo_skeleton_constraint_rule.pasted, ReddoSkeletonConstraintRuleCfg, .rules_read = s_rules,
                   .rules = rules, .copied = copied, .read_out = &kept, .animates = 1);
    check_that((none == 0u) && (kept.values[compress->value] == ik.values[compress->value]),
               "a value with no timeline takes no paste in animate mode, and no timeline has a change");
    copied[mix->value] = ik.values[mix->value] + 0.5;
    const unsigned int mixed =
        EMBED_CALL(reddo_skeleton_constraint_rule.pasted, ReddoSkeletonConstraintRuleCfg, .rules_read = s_rules,
                   .rules = rules, .copied = copied, .read_out = &kept, .animates = 1);
    check_that((mixed == REDDO_CONSTRAINT_BIT(REDDO2D_TIMELINE_MIX)) && (kept.values[mix->value] == copied[mix->value]),
               "a paste of the mix has the bit of its timeline alone");
}

static void values_checked(void)
{
    const ReddoSkeletonConstraintRead ik = constraint_at(CHECK_IK, 0, 0u);
    const ReddoSkeletonConstraintRule *const mix = rule_found(&ik, "mix");
    char word[REDDO_CONSTRAINT_WORD_BYTES];
    const double most = EMBED_CALL(reddo_skeleton_constraint_rule.bounded, ReddoSkeletonConstraintRuleCfg, .rule = mix,
                                   .read_from = &ik, .value = 250.0);
    const double half = EMBED_CALL(reddo_skeleton_constraint_rule.bounded, ReddoSkeletonConstraintRuleCfg, .rule = mix,
                                   .read_from = &ik, .value = 50.0);
    check_that((most == 1.0) && (half == 0.5), "a weight shows to 100, and the text has it to 1");
    const int puts = EMBED_CALL(reddo_skeleton_constraint_rule.worded, ReddoSkeletonConstraintRuleCfg, .rule = mix,
                                .kind = ik.kind, .value = 0.5, .text_out = word);
    check_that(puts && word_is(word, "0.5"), "a value has its word in the statement");
    check_that(!EMBED_CALL(reddo_skeleton_constraint_rule.worded, ReddoSkeletonConstraintRuleCfg, .rule = mix,
                           .kind = ik.kind, .value = 1.0, .text_out = word),
               "a value at its default has no word there");
    ReddoSkeletonConstraintRead path = constraint_at(CHECK_PATH, 0, 0u);
    const ReddoSkeletonConstraintRule *const mode = rule_found(&path, "spacingMode");
    (void)EMBED_CALL(reddo_skeleton_constraint_rule.worded, ReddoSkeletonConstraintRuleCfg, .rule = mode,
                     .kind = path.kind, .value = 2.0, .text_out = word);
    const char *const *const shown =
        EMBED_CALL(reddo_skeleton_constraint_rule.words, ReddoSkeletonConstraintRuleCfg, .rule = mode);
    check_that(word_is(word, "percent") && word_is(command_line_message(shown[2]), "Percent"),
               "a mode has a word on show and one in the text");
    const ReddoSkeletonConstraintRule *const spacing = rule_found(&path, "spacing");
    path.values[REDDO2D_PATH_SPACING_MODE] = 0.0;
    const double units = EMBED_CALL(reddo_skeleton_constraint_rule.scale, ReddoSkeletonConstraintRuleCfg,
                                    .rule = spacing, .read_from = &path);
    path.values[REDDO2D_PATH_SPACING_MODE] = 2.0;
    const double shares = EMBED_CALL(reddo_skeleton_constraint_rule.scale, ReddoSkeletonConstraintRuleCfg,
                                     .rule = spacing, .read_from = &path);
    check_that((units == 1.0) && (shares == 100.0), "the spacing shows as a percent in the mode Percent");
}

static void links_checked(void)
{
    const ReddoSkeletonConstraintRead follow = constraint_at(CHECK_TRANSFORM, 0, 0u);
    const ReddoSkeletonConstraintRule *const mix = rule_found(&follow, "mixX");
    const unsigned int count = EMBED_CALL(reddo_skeleton_constraint_rule.ruled, ReddoSkeletonConstraintRuleCfg,
                                          .read_from = &follow, .rules_out = s_rules);
    unsigned int at = 0u;
    while ((at < count) && (s_rules[at] != mix))
    {
        at += 1u;
    }
    double values[REDDO_SKELETON_CONSTRAINT_ROWS] = {0.0};
    const unsigned int alone =
        EMBED_CALL(reddo_skeleton_constraint_rule.linked, ReddoSkeletonConstraintRuleCfg, .rules_read = s_rules,
                   .rules = count, .read_from = &follow, .at = at, .value = 0.25, .values_out = values);
    check_that((alone == (3u << at)) && (values[at] == 0.25) && (values[at + 1u] == 0.0),
               "a new mix of x takes the mix of y with it, at the value that y has");
    const unsigned int all =
        EMBED_CALL(reddo_skeleton_constraint_rule.linked, ReddoSkeletonConstraintRuleCfg, .rules_read = s_rules,
                   .rules = count, .read_from = &follow, .at = at, .links = 1, .value = 0.25, .values_out = values);
    unsigned int weights = 0u;
    for (unsigned int row = 0u; row < count; row += 1u)
    {
        weights += (((all >> row) & 1u) != 0u) && (values[row] == 0.25);
    }
    check_that(weights == 6u, "Link sliders gives the value to each of the six mixes");
    // the bone stands at 6, 2 and the target at 1, 5
    double offset = 0.0;
    const int moved = EMBED_CALL(reddo_skeleton_constraint_rule.offset, ReddoSkeletonConstraintRuleCfg,
                                 .rule = rule_found(&follow, "x"), .read_from = &follow, .values_out = &offset);
    check_that(moved && (arith_abs(offset - 5.0) < 0.001) &&
                   !EMBED_CALL(reddo_skeleton_constraint_rule.offset, ReddoSkeletonConstraintRuleCfg, .rule = mix,
                               .read_from = &follow, .values_out = &offset),
               "Match gives the way from the target to the bone, and a mix has no offset");
}

// the number on show of `rule`, and the value of the text that the number `value` gives it
static double number_shown(const ReddoSkeletonConstraintRule *rule, const ReddoSkeletonConstraintRead *read)
{
    return EMBED_CALL(reddo_skeleton_constraint_rule.number, ReddoSkeletonConstraintRuleCfg, .rule = rule,
                      .read_from = read);
}
static double value_typed(const ReddoSkeletonConstraintRule *rule, const ReddoSkeletonConstraintRead *read,
                          double value)
{
    return EMBED_CALL(reddo_skeleton_constraint_rule.bounded, ReddoSkeletonConstraintRuleCfg, .rule = rule,
                      .read_from = read, .value = value);
}

// The rows of a slider. The one with a bone goes from 0.5 to 1 second, which is 2 units of its property after 2
static void slider_checked(void)
{
    const ReddoSkeletonConstraintRead free = constraint_at(CHECK_SLIDER, 0, 0u);
    const ReddoSkeletonConstraintRule *const time = rule_found(&free, "time");
    check_that(word_is(free.names[REDDO_CONSTRAINT_TARGET], "sway") && (rule_found(&free, "from") == EMBED_NULL) &&
                   (free.target_line == s_skeleton.animations[0].line) && (time != EMBED_NULL),
               "a slider with no bone has its animation and its frame, and no range");
    check_that((time != EMBED_NULL) && (arith_abs(number_shown(time, &free) - 3.0) < 0.001) &&
                   (arith_abs(value_typed(time, &free, 5.0) - 0.5) < 0.001),
               "the time of the text shows as a count of frames");
    if (time == EMBED_NULL)
    {
        return;
    }
    const ReddoSkeletonConstraintRead lean = constraint_at(CHECK_REACHED, 0, 0u);
    const ReddoSkeletonConstraintRule *const reach = rule_found(&lean, "scale");
    const ReddoSkeletonConstraintRule *const from = rule_found(&lean, "from");
    const int ranged = (reach != EMBED_NULL) && (from != EMBED_NULL) && (rule_found(&lean, "time") == EMBED_NULL) &&
                       word_is(lean.names[REDDO_CONSTRAINT_BONES], "hand");
    check_that(ranged, "a slider with a bone has its bone and its range, and no frame");
    if (!ranged)
    {
        return;
    }
    check_that((arith_abs(number_shown(reach, &lean) - 4.0) < 0.001) &&
                   (arith_abs(value_typed(reach, &lean, 3.0) - 0.5) < 0.001) &&
                   (value_typed(reach, &lean, 2.0) == 0.25),
               "the end of the range gives the seconds of a unit, and a range with no width keeps them");
    char word[REDDO_CONSTRAINT_WORD_BYTES];
    (void)EMBED_CALL(reddo_skeleton_constraint_rule.worded, ReddoSkeletonConstraintRuleCfg,
                     .rule = rule_found(&lean, "property"), .kind = lean.kind,
                     .value = (double)REDDO2D_PROPERTY_SCALE_Y, .text_out = word);
    check_that(word_is(word, "scaleY"), "each row of the properties writes the word of any property");
    (void)EMBED_CALL(reddo_skeleton_constraint_rule.worded, ReddoSkeletonConstraintRuleCfg, .rule = time,
                     .kind = lean.kind, .value = 4.0 / 30.0, .text_out = word);
    check_that(word_is(word, "0.133333333"), "the seconds of a frame keep nine digits");
    (void)EMBED_CALL(reddo_skeleton_constraint_rule.worded, ReddoSkeletonConstraintRuleCfg, .rule = reach,
                     .kind = lean.kind, .value = 1.0 / 360.0, .text_out = word);
    check_that(word_is(word, "0.00277777778"), "the seconds of a unit keep nine digits");
    const unsigned int count = EMBED_CALL(reddo_skeleton_constraint_rule.ruled, ReddoSkeletonConstraintRuleCfg,
                                          .read_from = &lean, .rules_out = s_rules);
    unsigned int at = 0u;
    unsigned int end = 0u;
    for (unsigned int row = 0u; row < count; row += 1u)
    {
        at = (s_rules[row] == from) ? row : at;
        end = (s_rules[row] == reach) ? row : end;
    }
    double values[REDDO_SKELETON_CONSTRAINT_ROWS] = {0.0};
    const unsigned int puts =
        EMBED_CALL(reddo_skeleton_constraint_rule.linked, ReddoSkeletonConstraintRuleCfg, .rules_read = s_rules,
                   .rules = count, .read_from = &lean, .at = at, .value = 3.0, .values_out = values);
    check_that((((puts >> at) & 1u) != 0u) && (((puts >> end) & 1u) != 0u) && (values[at] == 3.0) &&
                   (arith_abs(values[end] - 0.5) < 0.001),
               "a new start of the range keeps its end");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    const int reads = skeleton_read();
    check_that(reads, "the skeleton of the check reads");
    if (reads)
    {
        read_checked();
        states_checked();
        pasted_checked();
        values_checked();
        links_checked();
        slider_checked();
        unsigned int count = 0u;
        const unsigned int mass =
            EMBED_CALL(reddo_skeleton_constraint_rule.first, ReddoSkeletonConstraintRuleCfg,
                       .kind = REDDO2D_CONSTRAINT_PHYSICS, .timeline = REDDO2D_TIMELINE_MASS, .count_out = &count);
        check_that((mass == REDDO2D_PHYSICS_MASS) && (count == 1u) &&
                       word_is(EMBED_CALL(reddo_skeleton_constraint_rule.global_word, ReddoSkeletonConstraintRuleCfg,
                                          .at = REDDO2D_PHYSICS_MASS - REDDO2D_PHYSICS_INERTIA),
                               "massGlobal"),
                   "the timeline of the mass has one value, and its check Global has its key");
    }
    return check_ended();
}
