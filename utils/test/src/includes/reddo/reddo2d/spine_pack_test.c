// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// spine_pack_test.c: the check of the export to the binaries `.skel` of Spine 4.2 and 4.3. A skeleton goes out as the
// JSON and as the binary, and the import of each gives a text. The text of the binary goes out again, and the two
// binaries are the same bytes.
//
// The binary gives each value, and the JSON leaves out a default. Thus the text of the binary goes out as the JSON too.
// The import of that JSON gives the text of the first JSON, but for the keys of the events. Such a key takes a value
// that it leaves out from its event, and the text of the binary has that value.
//
// A binary sample of Spine makes the trip as well. The import gives the same lines for it and for its export. Their
// order can differ, as the export has the order of reddo2d.
//
// The skeleton with each kind of record and each sample make that trip (spine_write_check.h). Each row of the JSON in
// the ruleset has a field or a flag in the bytes of its record. The files go into build/reddo2d_test/spine_pack.
//
// The images of a sequence and a key of one have a check of their bytes of their own
#include "../../../../../../includes/reddo/reddo2d/rules.h"
#include "../../../../../../includes/reddo/reddo2d/statement.h"
#include "spine_write_check.h"

// whether the exports of the check leave out the values that only the editor of Spine reads
static int s_essential;
// the newest ruleset, which an export takes where `s_aged` is not 0
static Reddo2dRules s_newest;
static int s_aged;

// The skeleton of the `size` bytes at `text` exported onto `out`, as the binary where `binary` is not 0 and else as the
// JSON. The answer is the first refusal of the read and the export, with its line into `line`
static unsigned int exported(const char *text, unsigned int size, int binary, PlatformText *out, unsigned int *line)
{
    Reddo2dSkeleton skeleton;
    void *cell = EMBED_NULL;
    unsigned int answer = skeleton_read_back(text, size, &skeleton, &cell, line);
    if (answer == REDDO2D_READ)
    {
        PlatformText notes;
        platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
        const Reddo2dSpineWriteCfg write = {.skeleton_read = &skeleton,
                                            .rules_read = &s_rules,
                                            .text_out = out,
                                            .newest_read = s_aged ? &s_newest : EMBED_NULL,
                                            .notes_out = s_aged ? &notes : EMBED_NULL,
                                            .essential = s_essential,
                                            .owner = g_view_owner,
                                            .line_out = line};
        answer = binary ? reddo2d_spine_write.packed(&write) : reddo2d_spine_write.written(&write);
        platform_text_ended(&notes);
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_view_owner);
    }
    return answer;
}

// The text `from` exported onto `file` as above, and that file imported onto `text`. The files go into the folder of
// the check under the name `name` with the mark `mark`. The answer is the first refusal
static unsigned int tripped(PlatformText *from, int binary, PlatformText *file, PlatformText *text, const char *name,
                            const char *mark)
{
    unsigned int line = 0u;
    char path[PATH_MAX_LEN];
    // a text of the check is far below 4 GiB
    unsigned int answer =
        exported(platform_text_bytes(from), (unsigned int)platform_text_size(from), binary, file, &line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    path_marked(name, mark, binary ? ".skel" : ".json", path);
    (void)platform_file_written(path, platform_text_bytes(file), platform_text_size(file));
    answer = EMBED_CALL(reddo2d_spine.imported, Reddo2dSpineCfg, .text = platform_text_bytes(file),
                        .length = (unsigned int)platform_text_size(file), .name = name, .text_out = text,
                        .owner = g_view_owner, .line_out = &line);
    path_marked(name, mark, binary ? ".skel.skeleton" : ".json.skeleton", path);
    (void)platform_file_written(path, platform_text_bytes(text), platform_text_size(text));
    return answer;
}

// the check `what` of the skeleton `name`, with the answers `answers` of its three trips
static void trip_checked(int held, const char *name, const char *what, const unsigned int *answers)
{
    char message[256];
    VerbaLinea shown = mmgr_line_over(message, EMBED_SIZEOF(message));
    mmgr_line_put(&shown, name);
    mmgr_line_put(&shown, what);
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        mmgr_line_ch(&shown, ' ');
        mmgr_line_decimal(&shown, answers[at], 1u);
    }
    (void)mmgr_line_finish(&shown);
    check_that(held, message);
}

// The place of the next line from `at` on that a JSON has too. A binary has its hash, the table of its texts, and the
// order of its names on lines of their own
static unsigned int line_shared(const char *text, unsigned int size, unsigned int at)
{
    static const char *const s_own[] = {"hash", "strings", "order"};
    int own = 1;
    while (own && (at < size))
    {
        const StatementLine line = statement_line(text, size, at);
        own = 0;
        for (unsigned int word = 0u; word < (EMBED_SIZEOF(s_own) / EMBED_SIZEOF(s_own[0])); word += 1u)
        {
            own = own || statement_begins(line, s_own[word]);
        }
        at = own ? line.next : at;
    }
    return at;
}

// Whether two texts hold the same lines. The lines of the sliders and of the keys of events can differ, and so can
// those that a JSON does not have
static int lines_same(PlatformText *one, PlatformText *other)
{
    // the read of a line takes an unsigned int, and a text of the check is far below 4 GiB
    const unsigned int size = (unsigned int)platform_text_size(one);
    const unsigned int other_size = (unsigned int)platform_text_size(other);
    const char *const text = platform_text_bytes(one);
    const char *const other_text = platform_text_bytes(other);
    unsigned int at = line_shared(text, size, 0u);
    unsigned int other_at = line_shared(other_text, other_size, 0u);
    int same = 1;
    while (same && (at < size) && (other_at < other_size))
    {
        const StatementLine line = statement_line(text, size, at);
        const StatementLine peer = statement_line(other_text, other_size, other_at);
        // the JSON of a beta of 4.3 has the most of a slider with a bone as its time
        const int events = (statement_begins(line, "event") && statement_begins(peer, "event")) ||
                           (statement_begins(line, "slider") && statement_begins(peer, "slider"));
        same = events || ((line.length == peer.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = line.text,
                                                                      .other = peer.text, .bytes = line.length) == 0));
        if (!same)
        {
            // the line of each text where the two part
            char apart[512];
            VerbaLinea shown = mmgr_line_over(apart, EMBED_SIZEOF(apart));
            (void)mmgr_line_put_n(&shown, line.text, (line.length < 200u) ? line.length : 200u);
            mmgr_line_put(&shown, " / ");
            (void)mmgr_line_put_n(&shown, peer.text, (peer.length < 200u) ? peer.length : 200u);
            (void)mmgr_line_finish(&shown);
            check_that(0, apart);
        }
        at = line_shared(text, size, line.next);
        other_at = line_shared(other_text, other_size, peer.next);
    }
    return same && (at >= size) && (other_at >= other_size);
}

// The trips of the text `from` as the skeleton `name`: the JSON, the binary, and the binary of the text of the binary
static void trips_checked(PlatformText *from, const char *name)
{
    PlatformText texts[6];
    for (unsigned int at = 0u; at < 6u; at += 1u)
    {
        platform_text_begun(&texts[at], CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    }
    unsigned int answers[3] = {REDDO2D_UNREAD, REDDO2D_UNREAD, REDDO2D_UNREAD};
    answers[0] = tripped(from, 0, &texts[0], &texts[1], name, "");
    answers[1] = tripped(from, 1, &texts[2], &texts[3], name, "");
    if (answers[1] == REDDO2D_READ)
    {
        answers[2] = tripped(&texts[3], 1, &texts[4], &texts[5], name, "-again");
        platform_text_reset(&texts[5]);
        PlatformText json;
        platform_text_begun(&json, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
        const unsigned int shown = tripped(&texts[3], 0, &json, &texts[5], name, "-shown");
        answers[2] = (answers[2] == REDDO2D_READ) ? shown : answers[2];
        platform_text_ended(&json);
    }
    const int whole = (answers[0] == REDDO2D_READ) && (answers[1] == REDDO2D_READ) && (answers[2] == REDDO2D_READ);
    trip_checked(whole, name, " goes out and comes back, with the answers", answers);
    trip_checked(whole && lines_same(&texts[1], &texts[5]), name, ": the JSON and the binary give one text", answers);
    trip_checked(whole && texts_same(&texts[2], &texts[4]), name, ": the two binaries are the same bytes", answers);
    for (unsigned int at = 0u; at < 6u; at += 1u)
    {
        platform_text_ended(&texts[at]);
    }
}

// the trips of the skeleton `skeleton` as `name`
static void whole_checked(const char *skeleton, const char *name)
{
    PlatformText from;
    platform_text_begun(&from, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    mmgr_line_put(&from.line, skeleton);
    trips_checked(&from, name);
    platform_text_ended(&from);
}

// the trips of each of the `count` samples `samples` that is there
static void samples_checked(const CheckSample *samples, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const CheckSample *const sample = &samples[at];
        char path[PATH_MAX_LEN];
        VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&line, "../spine_samples/");
        mmgr_line_put(&line, sample->folder);
        mmgr_line_put(&line, "/");
        mmgr_line_put(&line, sample->json);
        (void)mmgr_line_finish(&line);
        unsigned long long size = 0ULL;
        if (!platform_file_read(path, s_file, EMBED_SIZEOF(s_file) - 1u, &size))
        {
            continue;
        }
        s_file[size] = '\0';
        PlatformText from;
        platform_text_begun(&from, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
        unsigned int refused = 0u;
        // a file of the check is below CHECK_FILE bytes
        const unsigned int answer =
            EMBED_CALL(reddo2d_spine.imported, Reddo2dSpineCfg, .text = s_file, .length = (unsigned int)size,
                       .name = sample->name, .text_out = &from, .owner = g_view_owner, .line_out = &refused);
        check_that(answer == REDDO2D_READ, sample->name);
        if (answer == REDDO2D_READ)
        {
            trips_checked(&from, sample->name);
        }
        platform_text_ended(&from);
    }
}

// the order of two lines by their bytes, for a sort
static int line_order(const void *left, const void *right)
{
    const StatementLine *const one = (const StatementLine *)left;
    const StatementLine *const other = (const StatementLine *)right;
    const unsigned int least = (one->length < other->length) ? one->length : other->length;
    const embed_iword order = EMBED_CALL(memor.cmp, MemoriaCfg, .src = one->text, .other = other->text, .bytes = least);
    if (order != 0)
    {
        return (order < 0) ? -1 : 1;
    }
    return (one->length == other->length) ? 0 : ((one->length < other->length) ? -1 : 1);
}

// The lines of `text` into `lines`, or their count alone where `lines` is EMBED_NULL. The answer is their count
static unsigned int lines_taken(PlatformText *text, StatementLine *lines)
{
    const char *const bytes = platform_text_bytes(text);
    // a text of the check is far below 4 GiB
    const unsigned int size = (unsigned int)platform_text_size(text);
    unsigned int count = 0u;
    unsigned int at = 0u;
    while (at < size)
    {
        const StatementLine line = statement_line(bytes, size, at);
        // an export in another version has the version of its ruleset
        const unsigned int taken = statement_begins(line, "spine") ? 0u : 1u;
        if ((lines != EMBED_NULL) && (taken != 0u))
        {
            lines[count] = line;
        }
        count += taken;
        at = line.next;
    }
    return count;
}

// Whether two lines hold the same words in any order. The import puts the keys of a line in the order of the ruleset of
// its version
static int words_same(StatementLine one, StatementLine other)
{
    static StatementWord s_words[2][REDDO2D_WORDS];
    unsigned int counts[2] = {0u, 0u};
    int same = (one.length == other.length) &&
               (statement_words_split(one.text, one.length, s_words[0], &counts[0]) == REDDO2D_READ) &&
               (statement_words_split(other.text, other.length, s_words[1], &counts[1]) == REDDO2D_READ) &&
               (counts[0] == counts[1]);
    for (unsigned int at = 0u; same && (at < counts[0]); at += 1u)
    {
        unsigned int found[2] = {0u, 0u};
        for (unsigned int word = 0u; word < counts[0]; word += 1u)
        {
            for (unsigned int side = 0u; side < 2u; side += 1u)
            {
                const StatementWord own = s_words[side][word];
                found[side] += ((own.length == s_words[0][at].length) &&
                                (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own.text, .other = s_words[0][at].text,
                                            .bytes = own.length) == 0))
                                   ? 1u
                                   : 0u;
            }
        }
        same = found[0] == found[1];
    }
    return same;
}

// whether two texts hold the same lines in any order
static int lines_held(PlatformText *one, PlatformText *other)
{
    const unsigned int count = lines_taken(one, EMBED_NULL);
    if ((count == 0u) || (lines_taken(other, EMBED_NULL) != count))
    {
        return 0;
    }
    // the lines of a text of the check are far below the bytes of a size
    StatementLine *const lines =
        g_platform_guard->temporary_buf_alloc(2u * (embed_word)count * EMBED_SIZEOF(StatementLine), g_view_owner);
    if (lines == EMBED_NULL)
    {
        return 0;
    }
    (void)lines_taken(one, lines);
    (void)lines_taken(other, lines + count);
    int same =
        (statement_sorted(lines, count, EMBED_SIZEOF(StatementLine), line_order, g_view_owner) != REDDO2D_NONE) &&
        (statement_sorted(lines + count, count, EMBED_SIZEOF(StatementLine), line_order, g_view_owner) != REDDO2D_NONE);
    for (unsigned int at = 0u; same && (at < count); at += 1u)
    {
        same = words_same(lines[at], lines[count + at]);
    }
    g_platform_guard->buf_release(lines, g_view_owner);
    return same;
}

// A binary sample of Spine: its place under build/spine_samples, and the name of its skeleton
typedef struct
{
    const char *path;
    const char *name;
} CheckBinary;

static const CheckBinary s_binaries[] = {{"../spine_samples/4.2/spineboy/spineboy-pro.skel", "spineboy42-skel"},
                                         {"../spine_samples/raptor/raptor-pro.skel", "raptor-skel"},
                                         {"../spine_samples/owl/owl-pro.skel", "owl-skel"},
                                         {"../spine_samples/stretchyman/stretchyman-pro.skel", "stretchyman-skel"}};

// the binary samples of version 4.3
static const CheckBinary s_late_binaries[] = {
    {"../spine_samples/4.3/spineboy/spineboy-pro.skel", "spineboy43-skel"},
    {"../spine_samples/4.3/alien/alien-pro.skel", "alien43-skel"},
    {"../spine_samples/4.3/cloud-pot/cloud-pot.skel", "cloud-pot43-skel"},
    {"../spine_samples/4.3/coin/coin-pro.skel", "coin43-skel"},
    {"../spine_samples/4.3/goblins/goblins-pro.skel", "goblins43-skel"},
    {"../spine_samples/4.3/mix-and-match/mix-and-match-pro.skel", "mix-and-match43-skel"},
    {"../spine_samples/4.3/owl/owl-pro.skel", "owl43-skel"},
    {"../spine_samples/4.3/raptor/raptor-pro.skel", "raptor43-skel"},
    {"../spine_samples/4.3/stretchyman/stretchyman-pro.skel", "stretchyman43-skel"},
    {"../spine_samples/4.3/tank/tank-pro.skel", "tank43-skel"},
    {"../spine_samples/4.3/vine/vine-pro.skel", "vine43-skel"},
    {"../spine_samples/4.3/diamond/diamond-pro.skel", "diamond43-skel"},
    {"../spine_samples/4.3/hero/hero-pro.skel", "hero43-skel"},
    {"../spine_samples/4.3/snowglobe/snowglobe-pro.skel", "snowglobe43-skel"},
    {"../spine_samples/4.3/celestial-circus/celestial-circus-pro.skel", "celestial-circus43-skel"},
    {"../spine_samples/4.3/dragon/dragon-ess.skel", "dragon43-skel"}};

// the import of each of the `count` binary samples `binaries` and the import of its export give the same lines
static void binaries_checked(const CheckBinary *binaries, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        unsigned long long size = 0ULL;
        if (!platform_file_read(binaries[at].path, s_file, EMBED_SIZEOF(s_file) - 1u, &size))
        {
            continue;
        }
        PlatformText texts[3];
        for (unsigned int text = 0u; text < 3u; text += 1u)
        {
            platform_text_begun(&texts[text], CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
        }
        unsigned int line = 0u;
        unsigned int answers[3] = {REDDO2D_UNREAD, REDDO2D_UNREAD, REDDO2D_READ};
        // a file of the check is below CHECK_FILE bytes
        answers[0] =
            EMBED_CALL(reddo2d_spine.imported, Reddo2dSpineCfg, .text = s_file, .length = (unsigned int)size,
                       .name = binaries[at].name, .text_out = &texts[0], .owner = g_view_owner, .line_out = &line);
        char path[PATH_MAX_LEN];
        path_marked(binaries[at].name, "-first", ".skeleton", path);
        (void)platform_file_written(path, platform_text_bytes(&texts[0]), platform_text_size(&texts[0]));
        answers[1] = (answers[0] == REDDO2D_READ) ? tripped(&texts[0], 1, &texts[1], &texts[2], binaries[at].name, "")
                                                  : answers[1];
        trip_checked((answers[1] == REDDO2D_READ) && lines_held(&texts[0], &texts[2]), binaries[at].name,
                     ": the sample and its export give the same lines", answers);
        // an export in the version of the sample has each byte of it
        static const char s_folder[] = "../spine_samples/";
        const embed_word version =
            EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_rules.version, .cap = REDDO2D_RULE_BYTES);
        const int own = EMBED_CALL(memor.cmp, MemoriaCfg, .src = binaries[at].path + EMBED_SIZEOF(s_folder) - 1u,
                                   .other = s_rules.version, .bytes = version) == 0;
        // the size of a sample is below CHECK_FILE
        const int whole = (platform_text_size(&texts[1]) == size) &&
                          (EMBED_CALL(memor.cmp, MemoriaCfg, .src = platform_text_bytes(&texts[1]), .other = s_file,
                                      .bytes = (embed_word)size) == 0);
        trip_checked(!own || whole, binaries[at].name,
                     ": the export of a sample in its own version has each byte of it", answers);
        for (unsigned int text = 0u; text < 3u; text += 1u)
        {
            platform_text_ended(&texts[text]);
        }
    }
}

// whether a rule from `first` of `count` rules has the member `member`, or takes it as its `in`
static int member_held(unsigned int first, unsigned int count, const char *member)
{
    int held = 0;
    for (unsigned int at = first; at < (first + count); at += 1u)
    {
        const Reddo2dRule *const rule = &s_rules.rules[at];
        const int joined =
            (rule->kind == REDDO2D_FIELD_JOINED) &&
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rule->other, .other = member, .cap = REDDO2D_RULE_BYTES);
        held = held || joined ||
               EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rule->member, .other = member, .cap = REDDO2D_RULE_BYTES);
    }
    return held;
}

// Whether the bytes of the row `rule` of the record `rows` stand apart from the fields of its record `held`. One field
// gathers the lists of names of a skin. The record `constraint` has the type, the name and the animation of each kind
static int apart_held(const Reddo2dRuleRecord *rows, unsigned int held, const Reddo2dRule *rule)
{
    const Reddo2dRuleRecord *const bytes = &s_rules.records[held];
    int gathered = 0;
    for (unsigned int at = bytes->first_rule; at < (bytes->first_rule + bytes->rules); at += 1u)
    {
        gathered = gathered || ((s_rules.rules[at].statement == REDDO2D_RULE_FIELD) &&
                                (s_rules.rules[at].kind == REDDO2D_FIELD_GATHERED));
    }
    const unsigned int one = EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = &s_rules,
                                        .name = "constraint", .at = EMBED_NULL, .type = EMBED_NULL);
    const int listed = (one != REDDO2D_NONE) && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rows->at,
                                                           .other = s_rules.records[one].at, .cap = REDDO2D_RULE_BYTES);
    const int driven =
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rule->member, .other = "animation", .cap = REDDO2D_RULE_BYTES);
    return (gathered && (rule->kind == REDDO2D_RULE_NAMES)) ||
           (listed &&
            (driven || member_held(s_rules.records[one].first_rule, s_rules.records[one].rules, rule->member)));
}

// Each row and each list of a record of the JSON has a field or a flag in the bytes of that record. The names above
// an attachment are the exception, and so is the count of the vertices, which the form of the vertices takes
static void rows_checked(void)
{
    for (unsigned int record = 0u; record < s_rules.records_count; record += 1u)
    {
        const Reddo2dRuleRecord *const rows = &s_rules.records[record];
        const int bytes =
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rows->name, .other = "bytes", .cap = REDDO2D_RULE_BYTES);
        const int key =
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rows->name, .other = "key", .cap = REDDO2D_RULE_BYTES);
        // the walks of the draw order, of its folders and of the maps of a transform take their members themselves
        static const char *const s_walked[] = {"draworder", "folder", "properties", "map"};
        int order = 0;
        for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_walked) / EMBED_SIZEOF(s_walked[0])); at += 1u)
        {
            order = order ||
                    EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rows->type, .other = s_walked[at],
                               .cap = REDDO2D_RULE_BYTES) ||
                    EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rows->name, .other = s_walked[at],
                               .cap = REDDO2D_RULE_BYTES);
        }
        if (bytes || key || order || (rows->rules == 0u))
        {
            continue;
        }
        const unsigned int held = EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = &s_rules,
                                             .name = "bytes", .at = rows->name, .type = rows->type);
        int whole = held != REDDO2D_NONE;
        const char *missed = "none";
        for (unsigned int at = rows->first_rule; whole && (at < (rows->first_rule + rows->rules)); at += 1u)
        {
            const Reddo2dRule *const rule = &s_rules.rules[at];
            const int counted =
                EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rule->key, .other = "count", .cap = REDDO2D_RULE_BYTES);
            const int taken = (rule->statement <= REDDO2D_RULE_TIMELINE) && !counted && !apart_held(rows, held, rule);
            whole = !taken || member_held(s_rules.records[held].first_rule, s_rules.records[held].rules, rule->member);
            missed = whole ? missed : rule->member;
        }
        char message[256];
        VerbaLinea shown = mmgr_line_over(message, EMBED_SIZEOF(message));
        mmgr_line_put(&shown, "each row has its bytes: ");
        mmgr_line_put(&shown, rows->name);
        mmgr_line_put(&shown, " ");
        mmgr_line_put(&shown, rows->type);
        mmgr_line_put(&shown, ", without them: ");
        mmgr_line_put(&shown, missed);
        (void)mmgr_line_finish(&shown);
        check_that(whole, message);
    }
}

// the line of the last refusal of `packed`, 0 for none
static unsigned int s_line;

// The bytes of the skeleton `text` onto s_file, with their count into `size`. The answer is that of the export
static unsigned int packed(const char *text, embed_word *size)
{
    PlatformText file;
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    unsigned int line = 0u;
    // a text of the check is a few hundred bytes at most
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 4096u);
    const unsigned int answer = exported(text, length, 1, &file, &line);
    s_line = line;
    const unsigned long long count = platform_text_size(&file);
    const int held = (count < CHECK_FILE) && platform_text_read(&file, 0ULL, s_file, count);
    // the count is below CHECK_FILE
    *size = held ? (embed_word)count : 0u;
    platform_text_ended(&file);
    return answer;
}

// Whether s_file of `size` bytes holds the `length` bytes at `bytes`, a 0 among them. The search jumps to each byte
// that is the first of them
static int file_has(embed_word size, const char *bytes, embed_word length)
{
    embed_word at = 0u;
    while ((at + length) <= size)
    {
        const char *const found = (const char *)EMBED_CALL(memor.chr, MemoriaCfg, .src = s_file + at,
                                                           .val = (unsigned char)bytes[0], .bytes = size - at);
        if ((found == EMBED_NULL) || (((embed_word)(found - s_file) + length) > size))
        {
            return 0;
        }
        if (EMBED_CALL(memor.cmp, MemoriaCfg, .src = found, .other = bytes, .bytes = length) == 0)
        {
            return 1;
        }
        // the byte lies inside the file
        at = (embed_word)(found - s_file) + 1u;
    }
    return 0;
}

static void sequence_checked(void)
{
    static const char s_sequence[] = "skeleton a\nbone root\nslot root.a\nskin default\n"
                                     "attachment root.a.walk region width 8 height 4 count 5 start 2 digits 3 setup 1\n"
                                     "end\n"
                                     "animation move\ntime 0.5\nroot.a.sequence(walk loop 3 0.25)\nend\n";
    // the count, the start, the digits and the place in the setup pose, and then x and y
    static const char s_images[] = {5, 2, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0};
    // the time 0.5, the code 2 of `loop` below the place 3, and the seconds 0.25
    static const char s_key[] = {0x3f, 0, 0, 0, 0, 0, 0, 0x32, 0x3e, (char)0x80, 0, 0};
    embed_word size = 0u;
    const unsigned int answer = packed(s_sequence, &size);
    const unsigned int answers[3] = {answer, (unsigned int)size, s_line};
    trip_checked(answer == REDDO2D_READ, "sequence", " goes out, with its answer, its bytes and its line", answers);
    check_that((answer == REDDO2D_READ) && file_has(size, s_images, EMBED_SIZEOF(s_images)),
               "the images of a sequence are in the bytes of its region");
    check_that((answer == REDDO2D_READ) && file_has(size, s_key, EMBED_SIZEOF(s_key)),
               "a key of a sequence holds its mode, its place and its seconds");
}

// The export with Nonessential data off: the binary gives the text of the JSON back, and its bytes are fewer
static void essential_checked(void)
{
    static const char s_colored[] =
        "skeleton a\nfps 24\nimages ./images/\nbone root color ff0000ff icon ik\n"
        "slot root.a visible false\nskin default\nattachment root.a.b boundingbox color 10203040\n"
        "vertices 0 0 1 0 1 1\nend\nend\n";
    static const char s_images[] = "./images/";
    static const char s_color[] = {0x10, 0x20, 0x30, 0x40};
    embed_word whole = 0u;
    const int full = (packed(s_colored, &whole) == REDDO2D_READ) &&
                     file_has(whole, s_images, EMBED_SIZEOF(s_images) - 1u) &&
                     file_has(whole, s_color, EMBED_SIZEOF(s_color));
    check_that(full, "a binary with the nonessential values has the path of the images and the color of a box");
    s_essential = 1;
    embed_word size = 0u;
    const int fewer = (packed(s_colored, &size) == REDDO2D_READ) && (size != 0u) && (size < whole);
    check_that(fewer && !file_has(size, s_images, EMBED_SIZEOF(s_images) - 1u) &&
                   !file_has(size, s_color, EMBED_SIZEOF(s_color)),
               "a binary with no nonessential values has neither");
    PlatformText from;
    platform_text_begun(&from, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    mmgr_line_put(&from.line, s_skeleton);
    trips_checked(&from, "essential");
    platform_text_ended(&from);
    s_essential = 0;
}

// The size and the turn of the icon of a bone, which version 4.3 has. The turn has the other sign in Spine, where y
// goes up. The text of the JSON and the binary both give them back
static void icon_checked(void)
{
    static const char s_icon[] = "skeleton a\nfps 24\nbone root color ff0000ff icon ik iconSize 2 iconRotation 45\n"
                                 "bone root.arm x 3 icon star\nanimation a\ntime 0\nroot.rotate(deg 5)\nend\n";
    // the scale 2 and the turn of -45 degrees
    static const char s_look[] = {0x40, 0, 0, 0, (char)0xc2, 0x34, 0, 0};
    embed_word size = 0u;
    check_that((packed(s_icon, &size) == REDDO2D_READ) && file_has(size, s_look, EMBED_SIZEOF(s_look)),
               "the binary has the size and the turn of the icon of a bone");
    whole_checked(s_icon, "icon43");
}

// The binaries of the versions before 4.2 and of 5.0, each by the ruleset of its version
static void olds_checked(void)
{
    static const struct
    {
        const char *rules;
        const char *trip;
        CheckBinary binary;
    } s_olds[] = {{"../../includes/reddo/reddo2d/rulesets/spine3_6.rrs",
                   "old36",
                   {"../spine_samples/3.6/spineboy/spineboy-pro.skel", "spineboy36-skel"}},
                  {"../../includes/reddo/reddo2d/rulesets/spine3_7.rrs",
                   "old37",
                   {"../spine_samples/3.7/spineboy/spineboy-pro.skel", "spineboy37-skel"}},
                  {"../../includes/reddo/reddo2d/rulesets/spine3_8.rrs",
                   "old38",
                   {"../spine_samples/3.8/spineboy/spineboy-pro.skel", "spineboy38-skel"}},
                  {"../../includes/reddo/reddo2d/rulesets/spine4_0.rrs",
                   "old40",
                   {"../spine_samples/4.0/spineboy/spineboy-pro.skel", "spineboy40-skel"}},
                  {"../../includes/reddo/reddo2d/rulesets/spine4_1.rrs",
                   "old41",
                   {"../spine_samples/4.1/spineboy/spineboy-pro.skel", "spineboy41-skel"}},
                  {"../../includes/reddo/reddo2d/rulesets/spine5_0.rrs",
                   "old50",
                   {"../spine_samples/5.0/spineboy/spineboy-pro.skel", "spineboy50-skel"}}};
    // each of these versions has the things of this skeleton
    static const char s_old[] = "skeleton a\n"
                                "size 10 10\n"
                                "bone root\n"
                                "bone root.arm x 3 y -0 length 5 rotation 10\n"
                                "bone root.arm.hand x 5\n"
                                "bone root.target x 6\n"
                                "slot root.arm.b attachment c\n"
                                "slot root.box attachment box\n"
                                "ik reach bones root.arm root.arm.hand target root.target mix 0.5\n"
                                "event step int 2 float 0.5 string a\n"
                                "skin default\n"
                                "attachment root.arm.b.c region width 4 height 4\n"
                                "attachment root.box.box boundingbox\n"
                                "vertices 0 0 4 0 4 4\n"
                                "end\n"
                                "end\n"
                                "skin blue\n"
                                "attachment root.arm.b.c mesh width 4 height 4 hull 4\n"
                                "uvs 0 0 1 0 1 1 0 1\n"
                                "triangles 0 1 2 0 2 3\n"
                                "vertices 0 0 4 0 4 4 0 4\n"
                                "end\n"
                                "end\n"
                                "animation go\n"
                                "time 0\n"
                                "root.arm.rotate(deg 5) curve bezier 0.2 0 0.7 1\n"
                                "root.arm.translate(px 1 2) curve stepped\n"
                                "root.arm.b.attachment(c)\n"
                                "reach.mix(1)\n"
                                "event step\n"
                                "time 0.5\n"
                                "root.arm.rotate(deg 25)\n"
                                "root.arm.translate(px 3 4)\n"
                                "end\n";
    static double s_newest_cell[EMBED_SIZEOF(s_rules_cell) / EMBED_SIZEOF(double)];
    rules_held(CHECK_SPINE_LATE, &s_newest, s_newest_cell);
    s_aged = 1;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_olds) / EMBED_SIZEOF(s_olds[0])); at += 1u)
    {
        rules_begun(s_olds[at].rules);
        whole_checked(s_old, s_olds[at].trip);
        binaries_checked(&s_olds[at].binary, 1u);
    }
}

static void refusals_checked(void)
{
    // twice the 4 vertices, less a hull of 3, less 2 are the 3 triangles
    static const char s_more[] =
        "skeleton a\nbone root\nslot root.a\nskin default\nattachment root.a.b mesh hull 4\n"
        "uvs 0 0 1 0 1 1 0 1\ntriangles 0 1 2 0 2 3 1 2 3\nvertices 0 0 1 0 1 1 0 1\nend\nend\n";
    static const char s_places[] = {0, 1, 2, 0, 2, 3, 1, 2, 3};
    embed_word more = 0u;
    check_that((packed(s_more, &more) == REDDO2D_READ) && file_has(more, s_places, EMBED_SIZEOF(s_places)),
               "each triangle of a mesh goes out, where the hull gives fewer of them");
    static const char s_mesh[] = "skeleton a\nbone root\nslot root.a\nskin default\nattachment root.a.b mesh hull 4\n"
                                 "uvs 0 0 1 0 1 1 0 1\ntriangles 0 1 2\nvertices 0 0 1 0 1 1 0 1\nend\nend\n";
    embed_word size = 1u;
    check_that((packed(s_mesh, &size) == REDDO2D_RANGE) && (size == 0u),
               "a mesh with too few triangles for its vertices is a refusal with no bytes");
    static const char s_shape[] = "skeleton a\nbone root\nslot root.a\nskin default\nattachment root.a.b region\n"
                                  "dot 0 0 color ff0000ff stroke 2\nend\nend\n";
    size = 1u;
    check_that((packed(s_shape, &size) == REDDO2D_NO_IMAGE) && (size == 0u),
               "a region that draws shapes is a refusal with no bytes");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("spine_pack", s_root);
    rules_begun(CHECK_SPINE);
    rows_checked();
    whole_checked(s_skeleton, "whole");
    sequence_checked();
    refusals_checked();
    essential_checked();
    samples_checked(s_samples, EMBED_SIZEOF(s_samples) / EMBED_SIZEOF(s_samples[0]));
    binaries_checked(s_binaries, EMBED_SIZEOF(s_binaries) / EMBED_SIZEOF(s_binaries[0]));
    rules_begun(CHECK_SPINE_LATE);
    rows_checked();
    whole_checked(s_skeleton, "whole43");
    icon_checked();
    whole_checked(s_late, "late");
    sequence_checked();
    refusals_checked();
    essential_checked();
    samples_checked(s_late_samples, EMBED_SIZEOF(s_late_samples) / EMBED_SIZEOF(s_late_samples[0]));
    binaries_checked(s_binaries, EMBED_SIZEOF(s_binaries) / EMBED_SIZEOF(s_binaries[0]));
    binaries_checked(s_late_binaries, EMBED_SIZEOF(s_late_binaries) / EMBED_SIZEOF(s_late_binaries[0]));
    olds_checked();
    return check_ended();
}
