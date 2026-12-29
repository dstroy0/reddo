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
    const unsigned int answer = EMBED_CALL(
        reddo2d_merge.animations, Reddo2dMergeCfg, .into = {into, length_of(into)}, .from = {from, length_of(from)},
        .names_read = &name, .names = (name != EMBED_NULL) ? 1u : 0u, .replaces = replaces, .text_out = &text,
        .counts_out = &s_counts, .refused_out = &s_refused, .line_out = &s_line, .owner = g_view_owner);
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
    return check_ended();
}
