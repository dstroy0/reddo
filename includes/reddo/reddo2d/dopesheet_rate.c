// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// dopesheet_rate.c: the Timeline FPS of Spine changed in the text of a skeleton. The statement `fps` takes the new
// value, and each key stays on its frame. A time in the text is in seconds, and so it changes with the fps. The times
// are those of the keys, of the start of an animation and of the handles of a bezier. Those of a slider and of its keys
// are times too.
//
// A key close to a whole frame goes to that frame, and a key between two frames keeps its place between them. Each
// other line of the text stays as it is
#include "dopesheet_internal.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "skeleton_internal.h"
#include "statement.h"

// the seconds that a key can be off its frame, as a text can round a time to a thousandth
#define RATE_NEAR 0.0006
// the words before the first handle of a bezier: `curve` and `bezier`
// the record of a slider in the ruleset
#define RATE_SLIDER (SKELETON_RULES_IK + REDDO2D_CONSTRAINT_SLIDER)
#define RATE_HANDLES 2u

// the fps of the text and the new one, and the line that takes the text
typedef struct
{
    double from;
    double to;
    VerbaLinea *out;
} DopesheetRate;

// the thousandths of a second that a time of three places can be off a whole count of them
#define RATE_ROUGH 0.001

unsigned int reddo2d_dopesheet_placed(const Reddo2dDopesheetCfg *args)
{
    const double time = (args->seconds > 0.0) ? args->seconds : 0.0;
    const double frames = time * args->fps;
    // a time of an animation is a few minutes at most, and its frames and its thousandths are far inside a long long
    const long long whole = (long long)(frames + 0.5);
    const double off = frames - (double)whole;
    const double thousandths = time * 1000.0;
    const double rough = thousandths - (double)(long long)(thousandths + 0.5);
    const double near = RATE_NEAR * args->fps;
    const int snaps = (rough < RATE_ROUGH) && (rough > -RATE_ROUGH) && (off < near) && (off > -near);
    const long long parts = (long long)((frames * (double)REDDO2D_DOPESHEET_PARTS) + 0.5);
    // the frames of an animation are a few thousand at most, and their parts are far inside an unsigned int
    return (unsigned int)(snaps ? (whole * (long long)REDDO2D_DOPESHEET_PARTS) : parts);
}

// The time `time` in seconds at the new fps. With `snaps`, a time close to a whole frame goes to that frame
static double rate_time(const DopesheetRate *rate, double time, int snaps)
{
    const double frames = time * rate->from;
    // a frame of an animation is far inside a long long, and a time in the text is 0 at least where it snaps
    const double whole = (double)(long long)(frames + 0.5);
    const double off = frames - whole;
    const double near = RATE_NEAR * rate->from;
    return ((snaps && (off < near) && (off > -near)) ? whole : frames) / rate->to;
}

// The bytes from `from` to the word `word` put onto the text, and then the word at the new fps. The answer is the end
// of the word, or `from` where the word is no number
static const char *rate_word_put(const DopesheetRate *rate, const char *from, StatementWord word, int snaps)
{
    double time = 0.0;
    if (statement_number(word, &time) != REDDO2D_READ)
    {
        return from;
    }
    // the word lies after `from` in the same line
    (void)mmgr_line_put_n(rate->out, from, (embed_word)(word.text - from));
    dopesheet_number_put(rate->out, rate_time(rate, time, snaps));
    return word.text + word.length;
}

// The times of the key `line` at the new fps, put with the bytes before them. `own` is the start of its statement, and
// `open` its bracket. The answer is the end of the last time, or `from` where the key has none
static const char *rate_key_put(const DopesheetRate *rate, const SkeletonKeyLine *own, const char *open,
                                const char *from)
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    const char *const end = own->verb + own->rest;
    // the bracket lies inside the statement
    const char *const close =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = open, .cap = (embed_word)(end - open), .byte = ')');
    if (close == EMBED_NULL)
    {
        return from;
    }
    // The value of a key of `time` is a time of the animation that its slider applies. Thus it changes with the fps too
    const StatementWord verb = {.text = own->verb, .length = (unsigned int)(open - own->verb)};
    const int slides = statement_word_is(verb, skeleton_timeline_ruled(REDDO2D_TIMELINE_TIME)->word);
    const char *at = from;
    // the values lie between the brackets of one statement, far inside an unsigned int
    const unsigned int inside = (unsigned int)(close - open) - 1u;
    if (slides && (statement_words_split(open + 1, inside, words, &count) == REDDO2D_READ) && (count == 1u))
    {
        at = rate_word_put(rate, at, words[0], 1);
    }
    // The words after the brackets of a key are its curve. The first and the third number of each four are times, and
    // each number is a time for a slider. The curve lies inside the statement, far inside an unsigned int
    const unsigned int rest = (unsigned int)(end - close) - 1u;
    const int curved = (statement_words_split(close + 1, rest, words, &count) == REDDO2D_READ) &&
                       (count > RATE_HANDLES) && statement_word_is(words[0], skeleton_word(SKELETON_WORD_CURVE)) &&
                       statement_word_is(words[1], skeleton_curve_word(REDDO2D_CURVE_BEZIER));
    // a word after the handles is no number, and it stays
    for (unsigned int word = RATE_HANDLES; curved && (word < count); word += slides ? 1u : 2u)
    {
        at = rate_word_put(rate, at, words[word], 0);
    }
    return at;
}

// The times of the slider of the `count` words at `words` at the new fps, put with the bytes before them. Its frame,
// the ends of its range and its scale are in seconds. `end` is the end of the statement. The answer is the end of the
// last one, or `from` for none
static const char *rate_slider_put(const DopesheetRate *rate, const StatementWord *words, unsigned int count,
                                   const char *from, const char *end)
{
    const char *at = from;
    int boned = 0;
    int scaled = 0;
    // the keys and their values come in pairs after the word of the kind and the name
    for (unsigned int word = 2u; (word + 1u) < count; word += 2u)
    {
        const int scales = skeleton_key_is(words[word], RATE_SLIDER, STATEMENT_NUMBER, REDDO2D_SLIDER_SCALE);
        const int times = skeleton_key_is(words[word], RATE_SLIDER, STATEMENT_NUMBER, REDDO2D_SLIDER_TIME) ||
                          skeleton_key_is(words[word], RATE_SLIDER, STATEMENT_NUMBER, REDDO2D_SLIDER_TO) ||
                          skeleton_key_is(words[word], RATE_SLIDER, STATEMENT_NUMBER, REDDO2D_SLIDER_MAX);
        boned = boned || skeleton_key_is(words[word], RATE_SLIDER, STATEMENT_LIST, 0u);
        scaled = scaled || scales;
        at = (scales || times) ? rate_word_put(rate, at, words[word + 1u], times) : at;
    }
    if (boned && !scaled)
    {
        // a slider with no `scale` has 1 second for each unit, and the new fps gives it another one
        const char *const past = statement_word_end(end, words[count - 1u]);
        (void)mmgr_line_put_n(rate->out, at, (embed_word)(past - at));
        skeleton_key_word_put(rate->out, RATE_SLIDER, STATEMENT_NUMBER, REDDO2D_SLIDER_SCALE);
        dopesheet_number_put(rate->out, rate_time(rate, 1.0, 0));
        at = past;
    }
    return at;
}

// The times of the line `line` at the new fps, put with the bytes before them. The answer is the end of the last one,
// or `from` where the line has none
static const char *rate_line_put(const DopesheetRate *rate, StatementLine line, const char *from)
{
    SkeletonKeyLine own;
    const char *const open =
        (skeleton_key_line(line.text, line.length, &own) == REDDO2D_READ)
            ? EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = own.verb, .cap = own.rest, .byte = '(')
            : EMBED_NULL;
    if (open != EMBED_NULL)
    {
        return rate_key_put(rate, &own, open, from);
    }
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    const int timed = skeleton_begins(line, SKELETON_RULES_TIME);
    const int animates = skeleton_begins(line, SKELETON_RULES_ANIMATION);
    const int slides = skeleton_begins(line, RATE_SLIDER);
    if ((!timed && !animates && !slides) ||
        (statement_words_split(line.text, line.length, words, &count) != REDDO2D_READ))
    {
        return from;
    }
    if (slides)
    {
        return rate_slider_put(rate, words, count, from, line.text + line.length);
    }
    // the name of an animation can be `start`, and the keys come after it
    unsigned int word = animates ? 2u : 1u;
    while (animates && (word < count) &&
           !skeleton_key_is(words[word], SKELETON_RULES_ANIMATION, STATEMENT_NUMBER, SKELETON_SEQUENCE_START))
    {
        word += 1u;
    }
    word += animates ? 1u : 0u;
    return (word < count) ? rate_word_put(rate, from, words[word], 1) : from;
}

// the line of the head with the fps `fps` onto `out`
static void rate_fps_put(VerbaLinea *out, double fps)
{
    mmgr_line_put(out, skeleton_key_word(SKELETON_RULES_HEAD, STATEMENT_NUMBER, SKELETON_HEAD_FPS));
    mmgr_line_ch(out, ' ');
    dopesheet_number_put(out, fps);
}

int reddo2d_dopesheet_rated(const Reddo2dDopesheetCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    if (!(skeleton->fps > 0.0) || !(args->fps > 0.0))
    {
        return 0;
    }
    const DopesheetRate rate = {.from = skeleton->fps, .to = args->fps, .out = args->out};
    const char *const fps = skeleton_key_word(SKELETON_RULES_HEAD, STATEMENT_NUMBER, SKELETON_HEAD_FPS);
    // the statement of the fps, and that of the name, which a new statement of the fps follows
    unsigned int own = 0u;
    unsigned int named = 0u;
    unsigned int lines = 0u;
    for (unsigned int at = 0u; at < args->length;)
    {
        const StatementLine line = statement_line(args->text, args->length, at);
        lines += 1u;
        own = ((own == 0u) && statement_begins(line, fps)) ? lines : own;
        named = ((named == 0u) && skeleton_begins(line, SKELETON_RULES_HEAD)) ? lines : named;
        at = line.next;
    }
    unsigned int number = 0u;
    for (unsigned int at = 0u; at < args->length;)
    {
        const StatementLine line = statement_line(args->text, args->length, at);
        const char *from = args->text + at;
        number += 1u;
        if (number == own)
        {
            (void)mmgr_line_put_n(args->out, from, (embed_word)(line.text - from));
            rate_fps_put(args->out, args->fps);
            from = line.text + line.length;
        }
        else
        {
            from = rate_line_put(&rate, line, from);
        }
        // the rest of the line lies inside the text
        (void)mmgr_line_put_n(args->out, from, (embed_word)((args->text + line.next) - from));
        if ((own == 0u) && (number == named))
        {
            rate_fps_put(args->out, args->fps);
            mmgr_line_ch(args->out, '\n');
        }
        at = line.next;
    }
    args->lines_out[0] = 1u;
    args->lines_out[1] = lines + 1u;
    return ((own != 0u) || (named != 0u)) && (mmgr_line_ok(args->out) != EMBED_FALSE);
}
