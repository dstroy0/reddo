// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// merge_test.c: the check of the animations of one skeleton in the text of another one. A new animation goes to the end
// of the text. One whose name is there stays out, or takes the place of the old one. A refusal has its line in the text
// that gave the animation
#include "../../../../../../includes/reddo/reddo2d/merge.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

#define CHECK_BYTES 8192u

#define CHECK_BONES                                                                                                    \
    "skeleton hero\n"                                                                                                  \
    "bone root\n"                                                                                                      \
    "bone root.arm\n"
#define CHECK_WALK(degrees_)                                                                                           \
    "animation walk\n"                                                                                                 \
    "time 0\n"                                                                                                         \
    "root.arm.rotate(deg " degrees_ ")\n"                                                                              \
    "end\n"
#define CHECK_RUN                                                                                                      \
    "animation run\n"                                                                                                  \
    "time 0\n"                                                                                                         \
    "root.arm.rotate(deg 9)\n"                                                                                         \
    "end\n"
#define CHECK_JUMP(bone_)                                                                                              \
    "animation jump\n"                                                                                                 \
    "time 0\n" bone_ ".rotate(deg 3)\n"                                                                                \
    "end"

static char s_out[CHECK_BYTES];
// the bone that takes the next thing, EMBED_NULL for none
static const char *s_onto;
static Reddo2dMergeCounts s_counts;
static unsigned int s_refused;
static unsigned int s_line;
static unsigned int s_keys;

static unsigned int length_of(const char *text)
{
    // a text of the check is a few hundred bytes
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_BYTES);
}

// the merge of the animation `name` of `from`, EMBED_NULL for each of them, into `into`. The text goes into s_out
static unsigned int merged(const char *into, const char *from, const char *name, int replaces)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_merge.animations, Reddo2dMergeCfg, .into = {into, length_of(into)},
                   .from = {from, length_of(from)}, .names_read = &name, .names = (name != EMBED_NULL) ? 1u : 0u,
                   .replaces = replaces, .onto = s_onto, .text_out = &text, .counts_out = &s_counts,
                   .refused_out = &s_refused, .line_out = &s_line, .owner = g_view_owner);
    const char *const bytes = platform_text_bytes(&text);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&text);
    return answer;
}

static int out_is(const char *text)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_out, .other = text, .cap = CHECK_BYTES) != 0;
}

static int counts_are(unsigned int added, unsigned int replaced, unsigned int kept)
{
    return (s_counts.added == added) && (s_counts.replaced == replaced) && (s_counts.kept == kept);
}

// Clean Up of the text `into`, with its new text in s_out
static unsigned int cleaned(const char *into)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_merge.cleaned, Reddo2dMergeCfg, .into = {into, length_of(into)}, .text_out = &text,
                   .cleaned_out = &s_keys, .line_out = &s_line, .owner = g_view_owner);
    const char *const bytes = platform_text_bytes(&text);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&text);
    return answer;
}

// the animation `name_` with a key at each of its times, and the text `middle_` between the first and the last
#define CHECK_KEYS(name_, middle_, end_)                                                                               \
    "animation " name_ "\n"                                                                                            \
    "time 0\n"                                                                                                         \
    "root.arm.rotate(deg 5)\n" middle_ "time 1\n"                                                                      \
    "root.arm.rotate(deg 5)\n"                                                                                         \
    "time 2\n"                                                                                                         \
    "root.arm.rotate(deg 7)\n"                                                                                         \
    "end" end_
#define CHECK_MIDDLE "time 0.5\nroot.arm.rotate(deg 5)\n"

static void cleaned_checked(void)
{
    check_that((cleaned(CHECK_BONES CHECK_KEYS("a", CHECK_MIDDLE, "\n") "; a note\n" CHECK_KEYS("b", CHECK_MIDDLE,
                                                                                                "")) == REDDO2D_READ) &&
                   (s_keys == 2u) && out_is(CHECK_BONES CHECK_KEYS("a", "", "\n") "; a note\n" CHECK_KEYS("b", "", "")),
               "Clean Up deletes the keys that change no pose in each animation, and each other line stays");
    check_that((cleaned(CHECK_BONES CHECK_KEYS("a", "", "\n")) == REDDO2D_READ) && (s_keys == 0u) && out_is(""),
               "with no such key, no text goes out");
    check_that((cleaned("bone\n") != REDDO2D_READ) && (s_keys == 0u), "a text that does not read is a refusal");
}

// A sword with one bone goes on the arm with its `slot`, its skin and its animation. A second time, its animation stays
// out and no `slot` comes twice
static void onto_checked(void)
{
    static const char s_sword[] = "skeleton sword\nbone hand rotation 90\nslot hand.blade attachment face\n"
                                  "skin default\nattachment hand.blade.face region path sword/face\nend\n"
                                  "animation turn\ntime 0\nhand.rotate(deg 5)\nhand.blade.attachment(face)\nend\n";
    static const char s_body[] = CHECK_BONES "slot root.arm.sleeve\n" CHECK_WALK("4");
    static char s_first[CHECK_BYTES];
    s_onto = "root.arm";
    check_that((merged(s_body, s_sword, EMBED_NULL, 0) == REDDO2D_READ) && (s_counts.added == 1u) &&
                   out_is(CHECK_BONES
                          "slot root.arm.sleeve\nslot root.arm.blade attachment face\n"
                          "skin sword\nattachment root.arm.blade.face region path sword/face\nend\n" CHECK_WALK(
                              "4") "animation turn\ntime 0\nroot.arm.rotate(deg 5)\n"
                                   "root.arm.blade.attachment(face)\nend\n"),
               "a sword goes on a bone with its image and its animation, in a skin with its name");
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_first, .src = s_out, .cap = CHECK_BYTES);
    check_that((merged(s_first, s_sword, EMBED_NULL, 0) == REDDO2D_READ) && (s_counts.kept == 1u) && out_is(s_first),
               "the same sword a second time changes nothing");
    // a mix plays the turn of the sword, and the sword then changes under it
    static const char s_changed[] = "skeleton sword\nbone hand rotation 90\nslot hand.blade attachment face\n"
                                    "animation turn\ntime 0\nhand.rotate(deg 7)\nend\n";
    PlatformText mixed;
    platform_text_begun(&mixed, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    static const Reddo2dMixPart s_part = {.name = "turn"};
    const unsigned int mix =
        EMBED_CALL(reddo2d_merge.mixed, Reddo2dMergeCfg, .into = {s_first, length_of(s_first)}, .name = "both",
                   .parts_read = &s_part, .parts = 1u, .steps = 1u, .text_out = &mixed, .counts_out = &s_counts,
                   .refused_out = &s_refused, .line_out = &s_line, .owner = g_view_owner);
    const char *const bytes = platform_text_bytes(&mixed);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_first, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&mixed);
    check_that((mix == REDDO2D_READ) && (merged(s_first, s_changed, EMBED_NULL, 1) == REDDO2D_READ) &&
                   (s_counts.replaced == 1u) &&
                   EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_out, .other = "root.arm.rotate(deg 7)",
                              .other_len = 22u, .cap = CHECK_BYTES),
               "a new motion of the sword takes the place of the old one, where a mix plays it");
    s_onto = "root.leg";
    check_that(merged(s_body, s_sword, EMBED_NULL, 0) == REDDO2D_NAME_UNKNOWN, "a bone that is not there is a refusal");
    s_onto = "root.arm";
    check_that((merged(s_body, CHECK_BONES CHECK_RUN, EMBED_NULL, 0) == REDDO2D_RANGE) &&
                   (s_refused == REDDO2D_MERGE_FROM),
               "a thing with more bones is a refusal");
    // a sword with bars for its turns out of the page goes on with its views alone
    static const char s_round[] = "skeleton sword\nbone hand rotation 90\nbone hand.out bar true\nslot hand.blade\n"
                                  "animation cut\ntime 0\nhand.out.rotate(deg 5)\nend\n"
                                  "animation cut_0\ntime 0\nhand.rotate(deg 5)\nend\n";
    check_that((merged(s_body, s_round, EMBED_NULL, 0) == REDDO2D_READ) && (s_counts.added == 1u) &&
                   EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_out, .other = "animation cut_0", .other_len = 15u,
                              .cap = CHECK_BYTES) &&
                   (merged(s_body, s_round, "cut", 0) == REDDO2D_RANGE),
               "the bars of a sword stay out of the body, and a motion that turns them is a refusal");
    s_onto = EMBED_NULL;
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    static const char s_into[] = CHECK_BONES CHECK_WALK("1") CHECK_RUN;
    static const char s_from[] = CHECK_BONES "event step\n" CHECK_WALK("2") CHECK_JUMP("root.arm");
    check_that((merged(s_into, s_from, EMBED_NULL, 0) == REDDO2D_READ) && counts_are(1u, 0u, 1u) &&
                   out_is(CHECK_BONES CHECK_WALK("1") CHECK_RUN CHECK_JUMP("root.arm") "\n"),
               "a new animation goes to the end, and one whose name is there stays out");
    check_that((merged(s_into, s_from, EMBED_NULL, 1) == REDDO2D_READ) && counts_are(1u, 1u, 0u) &&
                   out_is(CHECK_BONES CHECK_WALK("2") CHECK_RUN CHECK_JUMP("root.arm") "\n"),
               "with replace it takes the place of the old one");
    check_that((merged(s_into, s_from, "walk", 1) == REDDO2D_READ) && counts_are(0u, 1u, 0u) &&
                   out_is(CHECK_BONES CHECK_WALK("2") CHECK_RUN),
               "a name picks its animation alone");
    check_that((merged(CHECK_BONES CHECK_JUMP("root"), s_from, "walk", 0) == REDDO2D_READ) &&
                   out_is(CHECK_BONES CHECK_JUMP("root") "\n" CHECK_WALK("2")),
               "a text with no line end at its end gets one before the animation");
    check_that((merged(s_into, s_from, "swim", 0) == REDDO2D_NAME_UNKNOWN) && (s_refused == REDDO2D_MERGE_FROM) &&
                   (s_line == 0u),
               "a name that the other skeleton does not have is a refusal");
    static const char s_leg[] = CHECK_BONES "bone root.leg\n" CHECK_WALK("2") CHECK_JUMP("root.leg");
    check_that((merged(s_into, s_leg, EMBED_NULL, 1) != REDDO2D_READ) && (s_refused == REDDO2D_MERGE_FROM) &&
                   (s_line == 11u),
               "a bone that is not there is a refusal at its line in the text of the animation");
    check_that((merged("bone\n", s_from, EMBED_NULL, 0) != REDDO2D_READ) && (s_refused == REDDO2D_MERGE_INTO),
               "a text that does not read is a refusal of its own");
    cleaned_checked();
    onto_checked();
    return check_ended();
}
