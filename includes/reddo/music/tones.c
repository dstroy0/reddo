// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// tones.c: the read of a sound set, of its SFZ files and of their recordings (tones.h). The words of both texts are in
// the ruleset of the studio.
//
// An SFZ file has heads and words. A word goes into the values of its head, and a head takes the values of the one
// above it. Thus a region has those of its group, and a group has those of the file. A word that no voice plays passes,
// as each player of SFZ has it
#include "tones.h"

#include "../audio/audio.h"
#include "../audio/flac_read.h"
#include "../reddo2d/game_files.h"
#include "../reddo2d/statement.h"
#include "base/job_ring/job_ring.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "music_rules.h"

// the version of a set, and the words of its lines
#define SET_VERSION 1.0
#define SET_HEAD 0u
#define SET_TONE 1u
#define SET_DRUMS 2u
#define SET_NOTE 3u
#define SET_PROGRAMS 128u

// the heads of an SFZ file, and its marks
#define HEAD_CONTROL 0u
#define HEAD_REGION 4u
// the bytes of the longest head, its end among them
#define HEAD_BYTES 10u
#define MARK_COMMENT 0u
#define MARK_OPEN 1u
#define MARK_CLOSE 2u
#define MARK_VALUE 3u

// the words of an SFZ file
#define SFZ_SAMPLE 0u
#define SFZ_FOLDER 1u
#define SFZ_KEY 2u
#define SFZ_KEY_LOW 3u
#define SFZ_KEY_HIGH 4u
#define SFZ_ROOT 5u
#define SFZ_VELOCITY_LOW 6u
#define SFZ_VELOCITY_HIGH 7u
#define SFZ_LOOP 8u
#define SFZ_LOOP_START 9u
#define SFZ_LOOP_END 10u
#define SFZ_OFFSET 11u
#define SFZ_VOLUME 12u
#define SFZ_PAN 13u
#define SFZ_TUNE 14u
#define SFZ_TRANSPOSE 15u
#define SFZ_ATTACK 16u
#define SFZ_HOLD 17u
#define SFZ_DECAY 18u
#define SFZ_SUSTAIN 19u
#define SFZ_RELEASE 20u
#define SFZ_CUTOFF 21u
#define SFZ_TURNS 22u
#define SFZ_TURN 23u
#define SFZ_CROSSFADE 24u

// the bits after the point of a number of statement_fixed, and the half of its one
#define FIXED_BITS 16u
#define FIXED_HALF 32768
// the bytes of a text of a set at most
#define TEXT_MOST (16ULL << 20u)
#define SOUND_MOST (512ULL << 20u)

// The values of a head: those of a zone, its transpose in semitones, and the place and the length of the name of its
// recording. The transpose goes onto the tune at the end of the zone, as either word can come first
typedef struct
{
    ToneZone zone;
    embed_i32 transpose;
    embed_u32 name;
    embed_u32 name_length;
} SfzHead;

// The read of an SFZ file: the values of each head, the head that the words go to, and the folder of the control
typedef struct
{
    ToneFile *file;
    SfzHead head[HEAD_REGION + 1u];
    embed_u32 open;
    embed_u32 folder;
    embed_u32 folder_length;
    // the word whose value the next words of the line go on with
    StatementWord key;
    StatementWord value;
} SfzRead;

// a recording that a voice needs: its file and its place there
typedef struct
{
    ToneFile *file;
    embed_u32 sample;
} SampleAsked;

static JobRing s_jobs = JOB_RING_INIT(s_jobs);

static const char *word_of(embed_u32 table, embed_u32 code)
{
    return music_words(table)->words[code];
}

// The bytes of the file at `path` into a cell of the persistent tier with `more` bytes after them. The answer is a
// TONES_* of the read
static embed_u32 text_read(const char *path, embed_u64 most, int temporary, void **cell, embed_u64 *length)
{
    unsigned long long size = 0ULL;
    unsigned long long got = 0ULL;
    if (!EMBED_CALL(reddo2d_game_files.size, Reddo2dGameFilesCfg, .path = path, .bytes_out = &size) || (size > most))
    {
        return TONES_UNREAD;
    }
    *cell = temporary ? g_platform_guard->temporary_buf_alloc(size + 1ULL, g_game_owner)
                      : g_platform_guard->persistent_buf_alloc(size + 1ULL, g_game_owner);
    if (*cell == EMBED_NULL)
    {
        return TONES_NO_CELL;
    }
    *length = size;
    const int whole = EMBED_CALL(reddo2d_game_files.read, Reddo2dGameFilesCfg, .path = path, .out = *cell,
                                 .capacity = size, .bytes_out = &got) &&
                      (got == size);
    return whole ? TONES_READ : TONES_UNREAD;
}

// `length` bytes of the path `path` up to its last folder, the mark after it among them
static embed_u32 folder_length(const char *path)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = TONE_PATH_BYTES);
    const embed_word name = EMBED_CALL(cellul.span_not_last, CatenaFinitaCfg, .src = path, .cap = length,
                                       .other = word_of(MUSIC_WORDS_PATH, 0u));
    // a path is below TONE_PATH_BYTES
    return (embed_u32)(length - name);
}

// The folder of `base` and then the names `one` and `two` into `out`. Each mark of a folder in both
// names becomes that of all systems. `base` is a path of this system, where the other mark can be a letter of a name.
// The answer is 0 for a path that is too long
static int path_joined(char *out, const char *base, StatementWord one, StatementWord two)
{
    char text[TONE_PATH_BYTES];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    const embed_u32 folder = folder_length(base);
    int whole = mmgr_line_put_n(&line, base, folder) == folder;
    whole = whole && (mmgr_line_put_n(&line, one.text, one.length) == one.length);
    whole = whole && (mmgr_line_put_n(&line, two.text, two.length) == two.length);
    const embed_word length = mmgr_line_finish(&line);
    const char other = word_of(MUSIC_WORDS_PATH, 1u)[0];
    char *at = text + ((folder < length) ? folder : length);
    while (at != EMBED_NULL)
    {
        // the place is inside `text`, which this function owns
        at = (char *)EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = at, .cap = length - (embed_word)(at - text),
                                .byte = (embed_u8)other);
        if (at != EMBED_NULL)
        {
            *at = word_of(MUSIC_WORDS_PATH, 0u)[0];
        }
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out, .src = text, .bytes = length + 1u);
    return whole;
}

int tones_path(const ToneFile *file, const ToneSample *sample, char *out)
{
    return path_joined(out, file->path, (StatementWord){file->text + sample->folder, sample->folder_length},
                       (StatementWord){file->text + sample->name, sample->name_length});
}

// `fixed`, a number of statement_fixed, times `scale`, as the nearest whole number
static embed_i32 fixed_scaled(embed_i32 fixed, embed_i32 scale)
{
    // the scale is 1000 at most, and a number of a zone is far below the edge
    return (embed_i32)((((embed_i64)fixed * scale) + FIXED_HALF) >> FIXED_BITS);
}

// a number that is not below 0 and not past `most`
static embed_u32 bounded(embed_i32 value, embed_u32 most)
{
    const embed_u32 up = (value > 0) ? (embed_u32)value : 0u;
    return (up > most) ? most : up;
}

// the place of a frame, which has more digits than a fixed number
static int frame_put(StatementWord word, embed_u32 *out)
{
    double value = 0.0;
    if ((statement_number(word, &value) != REDDO2D_READ) || (value < 0.0) || (value > 4294967295.0))
    {
        return 0;
    }
    // the bounds above keep the number inside 32 bits
    *out = (embed_u32)value;
    return 1;
}

// The number `fixed` as the value of the word `code` in `zone`
static void number_put(ToneZone *zone, embed_u32 code, embed_i32 fixed)
{
    const embed_i32 whole = fixed_scaled(fixed, 1);
    // each value goes through a bound that its place fits
    const embed_u8 key = (embed_u8)bounded(whole, 127u);
    const embed_u32 time = bounded(fixed_scaled(fixed, 1000), 0x7fffffffu);
    switch (code)
    {
    case SFZ_KEY:
        zone->root = key;
        zone->key_low = key;
        zone->key_high = key;
        return;
    case SFZ_KEY_LOW:
        zone->key_low = key;
        return;
    case SFZ_KEY_HIGH:
        // a key of -1 is a zone that no key plays
        zone->key_high = key;
        zone->key_low = (whole < 0) ? 127u : zone->key_low;
        return;
    case SFZ_ROOT:
        zone->root = key;
        return;
    case SFZ_VELOCITY_LOW:
        zone->velocity_low = key;
        return;
    case SFZ_VELOCITY_HIGH:
        zone->velocity_high = key;
        return;
    case SFZ_VOLUME:
        zone->volume = fixed_scaled(fixed, 100);
        return;
    case SFZ_PAN:
        zone->pan = (whole > 100) ? 100 : ((whole < -100) ? -100 : whole);
        return;
    case SFZ_TUNE:
        zone->tune = whole;
        return;
    case SFZ_ATTACK:
        zone->attack = time;
        return;
    case SFZ_HOLD:
        zone->hold = time;
        return;
    case SFZ_DECAY:
        zone->decay = time;
        return;
    case SFZ_SUSTAIN:
        // the sustain is in percent
        zone->sustain = bounded(fixed_scaled(fixed, 10), 1000u);
        return;
    case SFZ_RELEASE:
        zone->release = time;
        return;
    case SFZ_CUTOFF:
        zone->cutoff = bounded(whole, 24000u);
        return;
    case SFZ_CROSSFADE:
        zone->crossfade = time;
        return;
    case SFZ_TURNS:
        zone->turns = (embed_u8)(bounded(whole - 1, 126u) + 1u);
        return;
    case SFZ_TURN:
        zone->turn = (embed_u8)(bounded(whole - 1, 126u) + 1u);
        return;
    default:
        return;
    }
}

// The word of `read` with its whole value into the head that is open. The answer is 0 for a value that does not read
static int value_put(SfzRead *read)
{
    unsigned int code = 0u;
    if ((read->key.length == 0u) || (statement_code(read->key, music_words(MUSIC_WORDS_SFZ), &code) != REDDO2D_READ))
    {
        return 1;
    }
    SfzHead *const head = &read->head[read->open];
    const StatementWord value = read->value;
    // the value lies inside the text of the file
    const embed_u32 place = (embed_u32)(value.text - read->file->text);
    embed_i32 fixed = 0;
    unsigned int loop = 0u;
    switch (code)
    {
    case SFZ_SAMPLE:
        head->name = place;
        head->name_length = value.length;
        return 1;
    case SFZ_FOLDER:
        read->folder = place;
        read->folder_length = value.length;
        return 1;
    case SFZ_LOOP:
        if (statement_code(value, music_words(MUSIC_WORDS_SFZ_LOOP), &loop) != REDDO2D_READ)
        {
            return 0;
        }
        // a code of the table is below 4
        head->zone.loop = (embed_u8)loop;
        return 1;
    case SFZ_LOOP_START:
        return frame_put(value, &head->zone.loop_start);
    case SFZ_LOOP_END:
        return frame_put(value, &head->zone.loop_end);
    case SFZ_OFFSET:
        return frame_put(value, &head->zone.from);
    default:
        break;
    }
    double number = 0.0;
    if ((statement_number(value, &number) != REDDO2D_READ) || (statement_fixed(number, &fixed) != REDDO2D_READ))
    {
        return 0;
    }
    if (code == SFZ_TRANSPOSE)
    {
        head->transpose = fixed_scaled(fixed, 1);
        return 1;
    }
    number_put(&head->zone, code, fixed);
    return 1;
}

// The recording of `head` among those of the file, a new one where no zone before it has it
static embed_u32 sample_put(const SfzRead *read, const SfzHead *head)
{
    ToneFile *const file = read->file;
    for (embed_u32 at = 0u; at < file->samples_count; at += 1u)
    {
        const ToneSample *const sample = &file->samples[at];
        if ((sample->name_length == head->name_length) && (sample->folder == read->folder) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = file->text + sample->name, .other = file->text + head->name,
                        .bytes = head->name_length) == 0))
        {
            return at;
        }
    }
    file->samples[file->samples_count] = (ToneSample){.folder = read->folder,
                                                      .folder_length = read->folder_length,
                                                      .name = head->name,
                                                      .name_length = head->name_length};
    file->samples_count += 1u;
    return file->samples_count - 1u;
}

// the region that is open, at its end, into the zones of the file. One with no recording is no zone
static void region_ended(SfzRead *read)
{
    const SfzHead *const head = &read->head[HEAD_REGION];
    if ((read->open == HEAD_REGION) && (head->name_length != 0u))
    {
        ToneFile *const file = read->file;
        file->zones[file->zones_count] = head->zone;
        file->zones[file->zones_count].tune += head->transpose * 100;
        file->zones[file->zones_count].sample = sample_put(read, head);
        file->zones_count += 1u;
    }
}

// The word `word`, a head such as <region>. The head before it is whole now, and its values go to each one below it.
// Then the new head takes those of the one above it. The answer is 0 for a head that the read does not have
static int head_opened(SfzRead *read, StatementWord word)
{
    unsigned int code = 0u;
    if (statement_code(word, music_words(MUSIC_WORDS_SFZ_HEAD), &code) != REDDO2D_READ)
    {
        return 0;
    }
    region_ended(read);
    for (embed_u32 below = read->open + 1u; (read->open > HEAD_CONTROL) && (below <= HEAD_REGION); below += 1u)
    {
        read->head[below] = read->head[read->open];
    }
    read->open = code;
    if (code > HEAD_CONTROL)
    {
        read->head[code] = read->head[code - 1u];
    }
    return 1;
}

// One word of a line. A head ends the value before it, and so does a word with a value. Each other word goes on with
// the value, as a name can have a blank. The answer is 0 for a line that does not read
static int sfz_word_read(SfzRead *read, StatementWord word)
{
    if (word.text[0] == word_of(MUSIC_WORDS_SFZ_MARK, MARK_OPEN)[0])
    {
        const char *const close = EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = word.text, .cap = word.length,
                                             .byte = (embed_u8)word_of(MUSIC_WORDS_SFZ_MARK, MARK_CLOSE)[0]);
        const int put = value_put(read);
        read->key.length = 0u;
        if (!put || (close == EMBED_NULL))
        {
            return 0;
        }
        // the end of the head is inside the word
        const embed_u32 length = (embed_u32)(close - word.text) + 1u;
        const StatementWord rest = {word.text + length, word.length - length};
        return head_opened(read, (StatementWord){word.text, length}) &&
               ((rest.length == 0u) || sfz_word_read(read, rest));
    }
    const char *const mark = EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = word.text, .cap = word.length,
                                        .byte = (embed_u8)word_of(MUSIC_WORDS_SFZ_MARK, MARK_VALUE)[0]);
    if (mark == EMBED_NULL)
    {
        // the word is in the line of the value
        read->value.length = (unsigned int)((word.text - read->value.text) + word.length);
        return read->key.length != 0u;
    }
    const int put = value_put(read);
    // the mark is inside the word
    const unsigned int length = (unsigned int)(mark - word.text);
    read->key = (StatementWord){word.text, length};
    read->value = (StatementWord){mark + 1, word.length - length - 1u};
    return put;
}

// the lines of the SFZ file `file`, whose text is there, into its zones. A refusal puts its line into `line`
static int sfz_lines_read(ToneFile *file, embed_u32 *line)
{
    SfzRead read = {.file = file, .open = HEAD_REGION};
    const ToneZone start = {.key_high = 127u,
                            .velocity_high = 127u,
                            .root = 60u,
                            .loop = TONE_LOOP_OWN,
                            .loop_start = TONE_FRAME_OWN,
                            .loop_end = TONE_FRAME_OWN,
                            .turns = 1u,
                            .turn = 1u,
                            .sustain = 1000u};
    for (embed_u32 head = 0u; head <= HEAD_REGION; head += 1u)
    {
        read.head[head].zone = start;
    }
    read.open = HEAD_CONTROL;
    embed_u32 at = 0u;
    while (at < file->length)
    {
        *line += 1u;
        const StatementLine text = statement_line(file->text, file->length, at);
        at = text.next;
        const char *const note = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = text.text, .cap = text.length,
                                            .other = word_of(MUSIC_WORDS_SFZ_MARK, MARK_COMMENT), .other_cap = 3u);
        // the comment is inside the line
        const embed_u32 length = (note != EMBED_NULL) ? (embed_u32)(note - text.text) : text.length;
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        int whole = statement_words_split(text.text, length, words, &count) == REDDO2D_READ;
        for (embed_u32 word = 0u; whole && (word < count); word += 1u)
        {
            whole = sfz_word_read(&read, words[word]);
        }
        whole = whole && value_put(&read);
        read.key.length = 0u;
        if (!whole)
        {
            return 0;
        }
    }
    region_ended(&read);
    return 1;
}

// The count of the regions of the `length` bytes at `text`, or more where a comment has one
static embed_u32 regions_counted(const char *text, embed_u64 length)
{
    embed_u32 count = 0u;
    const char *const name = word_of(MUSIC_WORDS_SFZ_HEAD, HEAD_REGION);
    const char *at = text;
    while (at != EMBED_NULL)
    {
        at = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = at, .cap = length - (embed_word)(at - text), .other = name,
                        .other_cap = HEAD_BYTES);
        if (at != EMBED_NULL)
        {
            count += 1u;
            at += 1;
        }
    }
    return count;
}

// the SFZ file at the path of `file` read into its zones
static embed_u32 sfz_read(ToneFile *file, embed_u32 *line)
{
    void *text = EMBED_NULL;
    embed_u64 length = 0ULL;
    embed_u32 answer = text_read(file->path, TEXT_MOST, 1, &text, &length);
    if (answer == TONES_READ)
    {
        // a file with no region takes a cell too
        const embed_u64 zones = regions_counted((const char *)text, length) + 1ULL;
        const embed_u64 bytes = zones * (EMBED_SIZEOF(ToneSample) + EMBED_SIZEOF(ToneZone));
        file->cell = g_platform_guard->persistent_buf_alloc(bytes + length + 1ULL, g_game_owner);
        answer = (file->cell != EMBED_NULL) ? TONES_READ : TONES_NO_CELL;
        if (answer == TONES_READ)
        {
            // the samples have the wider alignment, and thus they go first
            file->samples = (ToneSample *)file->cell;
            file->zones = (ToneZone *)(void *)(file->samples + zones);
            char *const kept = (char *)(void *)(file->zones + zones);
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = kept, .src = text, .bytes = length);
            kept[length] = 0;
            file->text = kept;
            // the length is below TEXT_MOST
            file->length = (embed_u32)length;
            answer = sfz_lines_read(file, line) ? TONES_READ : TONES_LINE;
        }
    }
    if (text != EMBED_NULL)
    {
        g_platform_guard->buf_release(text, g_game_owner);
    }
    return answer;
}

// a number of a set from `low` up to `high` into `value`
static int set_number(StatementWord word, embed_i32 low, embed_i32 high, embed_i32 scale, embed_i32 *value)
{
    double number = 0.0;
    embed_i32 fixed = 0;
    if ((statement_number(word, &number) != REDDO2D_READ) || (statement_fixed(number, &fixed) != REDDO2D_READ))
    {
        return 0;
    }
    *value = fixed_scaled(fixed, scale);
    return (*value >= low) && (*value <= high);
}

// A line of a set with `count` words into a new file of the set, whose SFZ file reads too. `refused` and `line` get
// the place of a refusal in that file
static embed_u32 set_line_read(ToneSet *set, const char *path, const StatementWord *words, embed_u32 count,
                               char *refused, embed_u32 *line)
{
    unsigned int code = 0u;
    embed_i32 program = 0;
    embed_i32 variation = 0;
    embed_i32 volume = 0;
    if ((statement_code(words[0], music_words(MUSIC_WORDS_SOUNDS), &code) != REDDO2D_READ) || (code == SET_HEAD) ||
        (code == SET_NOTE))
    {
        return TONES_LINE;
    }
    // a tone has its variation before its path, and a drum set has none
    const embed_u32 name = (code == SET_TONE) ? 3u : 2u;
    const int whole = ((count == (name + 1u)) || (count == (name + 2u))) &&
                      set_number(words[1], 1, (embed_i32)SET_PROGRAMS, 1, &program) &&
                      ((code == SET_DRUMS) || set_number(words[2], 0, 127, 1, &variation)) &&
                      ((count == (name + 1u)) || set_number(words[name + 1u], -9600, 9600, 100, &volume));
    if (!whole)
    {
        return TONES_LINE;
    }
    if (set->count == TONE_FILES)
    {
        return TONES_FULL;
    }
    ToneFile *const file = (ToneFile *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(ToneFile), g_game_owner);
    if (file == EMBED_NULL)
    {
        return TONES_NO_CELL;
    }
    // the bounds above keep both numbers at 0 or more
    *file = (ToneFile){.drums = (code == SET_DRUMS) ? 1u : 0u,
                       .program = (embed_u32)(program - 1),
                       .variation = (embed_u32)variation,
                       .volume = volume};
    set->files[set->count] = file;
    set->count += 1u;
    if (!path_joined(file->path, path, words[name], (StatementWord){words[name].text, 0u}))
    {
        return TONES_LINE;
    }
    embed_u32 inside = 0u;
    const embed_u32 answer = sfz_read(file, &inside);
    if (answer != TONES_READ)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = refused, .src = file->path, .bytes = TONE_PATH_BYTES);
        *line = inside;
    }
    return answer;
}

embed_u32 tones_read(ToneSet *set, const char *path, char *refused, embed_u32 *line)
{
    *set = (ToneSet){0};
    *line = 0u;
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = refused, .src = path, .cap = TONE_PATH_BYTES);
    void *cell = EMBED_NULL;
    embed_u64 length = 0ULL;
    embed_u32 answer = text_read(path, TEXT_MOST, 1, &cell, &length);
    const char *const text = (const char *)cell;
    int headed = 0;
    embed_u32 at = 0u;
    embed_u32 number = 0u;
    while ((answer == TONES_READ) && (at < length))
    {
        number += 1u;
        // the length is below TEXT_MOST
        const StatementLine each = statement_line(text, (embed_u32)length, at);
        at = each.next;
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        *line = number;
        const int split = statement_words_split(each.text, each.length, words, &count) == REDDO2D_READ;
        const int note = split && ((count == 0u) || (words[0].text[0] == word_of(MUSIC_WORDS_SOUNDS, SET_NOTE)[0]));
        if (note)
        {
            continue;
        }
        double version = 0.0;
        if (split && !headed)
        {
            headed = (count == 2u) && statement_word_is(words[0], word_of(MUSIC_WORDS_SOUNDS, SET_HEAD)) &&
                     (statement_number(words[1], &version) == REDDO2D_READ) && (version == SET_VERSION);
            answer = headed ? TONES_READ : TONES_LINE;
            continue;
        }
        answer = split ? set_line_read(set, path, words, count, refused, line) : TONES_LINE;
    }
    answer = ((answer == TONES_READ) && !headed) ? TONES_LINE : answer;
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_game_owner);
    }
    return answer;
}

void tones_ended(ToneSet *set)
{
    for (embed_u32 at = 0u; at < set->count; at += 1u)
    {
        ToneFile *const file = set->files[at];
        for (embed_u32 sample = 0u; sample < file->samples_count; sample += 1u)
        {
            if (file->samples[sample].frames != EMBED_NULL)
            {
                g_platform_guard->buf_release(file->samples[sample].frames, g_game_owner);
            }
        }
        if (file->cell != EMBED_NULL)
        {
            g_platform_guard->buf_release(file->cell, g_game_owner);
        }
        g_platform_guard->buf_release(file, g_game_owner);
    }
    *set = (ToneSet){0};
}

embed_u32 tones_found(const ToneSet *set, embed_u32 drums, embed_u32 program, embed_u32 variation)
{
    embed_u32 best = TONE_NONE;
    embed_u32 score = 0u;
    for (embed_u32 at = 0u; at < set->count; at += 1u)
    {
        const ToneFile *const file = set->files[at];
        if (file->drums != drums)
        {
            continue;
        }
        // the same program goes first, with its own variation and then the variation 0. Then come the programs below
        // it, the nearest one first, and last those above it
        const int own = file->program == program;
        const embed_u32 other = (file->variation == 0u) ? 2u : 1u;
        const embed_u32 below =
            (file->program < program) ? (0x100u + file->program) : (0x80u - (file->program & 0x7fu));
        const embed_u32 now = own ? (0x1000u + ((file->variation == variation) ? 4u : other)) : ((below * 4u) + other);
        best = (now > score) ? at : best;
        score = (now > score) ? now : score;
    }
    return best;
}

// the zone `layer` of those of `file` that a note of `key` at `velocity` plays in its turn `turn`, or EMBED_NULL
static const ToneZone *layer_found(const ToneFile *file, embed_u32 key, embed_u32 velocity, embed_u32 turn,
                                   embed_u32 layer)
{
    embed_u32 left = layer;
    for (embed_u32 at = 0u; at < file->zones_count; at += 1u)
    {
        const ToneZone *const zone = &file->zones[at];
        if ((key < zone->key_low) || (key > zone->key_high) || (velocity < zone->velocity_low) ||
            (velocity > zone->velocity_high) || ((turn % zone->turns) != (zone->turn - 1u)))
        {
            continue;
        }
        if (left == 0u)
        {
            return zone;
        }
        left -= 1u;
    }
    return EMBED_NULL;
}

embed_u32 tones_layers(const ToneSet *set, embed_u32 file, embed_u32 key, embed_u32 velocity, embed_u32 turn)
{
    return (layer_found(set->files[file], key, velocity, turn, 1u) != EMBED_NULL) ? 2u : 1u;
}

const ToneZone *tones_zone(const ToneSet *set, embed_u32 file, embed_u32 key, embed_u32 velocity, embed_u32 layer,
                           embed_u32 *turn)
{
    // the first layer takes the turn, and the second one has the same turn
    const embed_u32 now = *turn - ((layer != 0u) ? 1u : 0u);
    const ToneZone *const zone = layer_found(set->files[file], key, velocity, now, layer);
    *turn += ((layer == 0u) && (zone != EMBED_NULL)) ? 1u : 0u;
    return zone;
}

// The sound of the `length` bytes at `text`, a WAV file or a FLAC file, into `sound`. The answer is 0 for a file that
// is no recording. A WAV file has a depth of 0 there, as its samples come in 24 bits. Its loop goes into `sample`
static int sound_told(const embed_u8 *text, embed_u64 length, FlacSound *sound, ToneSample *sample)
{
    AudioTold told = {0};
    const embed_u32 answer = flac_counted(text, length, sound);
    // a file is below SOUND_MOST bytes, which an unsigned int holds
    if ((answer != FLAC_READ_NOT) || (EMBED_CALL(audio.wave_told, AudioCfg, .text = text,
                                                 .length = (unsigned int)length, .told = &told) != AUDIO_READ))
    {
        return answer == FLAC_READ;
    }
    *sound = (FlacSound){.rate = told.rate, .channels = told.channels, .depth = 0u, .count = told.count};
    sample->loop_start = told.loop_start;
    sample->loop_end = told.loop_end;
    return 1;
}

// the samples of the FLAC file or the WAV file at `text` in 24 bits into `out`, or 0 for a damaged file
static int sound_made(const embed_u8 *text, embed_u64 length, const FlacSound *sound, embed_i32 *out)
{
    if (sound->depth == 0u)
    {
        return EMBED_CALL(audio.wave_samples, AudioCfg, .text = text, .length = (unsigned int)length, .wide = out) ==
               AUDIO_READ;
    }
    void *const work = g_platform_guard->temporary_buf_alloc(FLAC_READ_CELL, g_game_owner);
    if (work == EMBED_NULL)
    {
        return 0;
    }
    const int whole = flac_samples(text, length, out, work) == FLAC_READ;
    g_platform_guard->buf_release(work, g_game_owner);
    const embed_u64 values = (embed_u64)sound->count * sound->channels;
    for (embed_u64 at = 0ULL; whole && (sound->depth < 24u) && (at < values); at += 1ULL)
    {
        // a sample of fewer bits goes up to 24 bits, which 32 bits have room for
        out[at] *= 1 << (24u - sound->depth);
    }
    return whole;
}

// the recording `sample` of `file` read from its FLAC file or its WAV file, with its samples in 24 bits
static embed_u32 sample_read(const ToneFile *file, ToneSample *sample)
{
    char path[TONE_PATH_BYTES];
    void *text = EMBED_NULL;
    embed_u64 length = 0ULL;
    if (!tones_path(file, sample, path))
    {
        return TONES_UNREAD;
    }
    embed_u32 answer = text_read(path, SOUND_MOST, 1, &text, &length);
    FlacSound sound = {0};
    if ((answer == TONES_READ) && !sound_told((const embed_u8 *)text, length, &sound, sample))
    {
        answer = TONES_SOUND;
    }
    if (answer == TONES_READ)
    {
        const embed_u64 values = (embed_u64)sound.count * sound.channels;
        sample->frames =
            (embed_i32 *)g_platform_guard->persistent_buf_alloc(values * EMBED_SIZEOF(embed_i32), g_game_owner);
        answer = (sample->frames != EMBED_NULL) ? TONES_READ : TONES_NO_CELL;
        if ((answer == TONES_READ) && !sound_made((const embed_u8 *)text, length, &sound, sample->frames))
        {
            answer = TONES_SOUND;
        }
        sample->count = sound.count;
        sample->channels = sound.channels;
        sample->rate = sound.rate;
    }
    if (text != EMBED_NULL)
    {
        g_platform_guard->buf_release(text, g_game_owner);
    }
    return answer;
}

// The loop of the recording `sample` of `file` into its zones, for each value that a zone does not give
static void loops_given(const ToneFile *file, embed_u32 sample)
{
    const ToneSample *const from = &file->samples[sample];
    const embed_u8 loop = (from->loop_end != 0u) ? TONE_LOOP_ON : TONE_LOOP_NONE;
    for (embed_u32 at = 0u; at < file->zones_count; at += 1u)
    {
        ToneZone *const zone = &file->zones[at];
        if (zone->sample != sample)
        {
            continue;
        }
        zone->loop = (zone->loop == TONE_LOOP_OWN) ? loop : zone->loop;
        zone->loop_start = (zone->loop_start == TONE_FRAME_OWN) ? from->loop_start : zone->loop_start;
        zone->loop_end = (zone->loop_end == TONE_FRAME_OWN) ? from->loop_end : zone->loop_end;
    }
}

static int sample_tried(const ToneSample *sample)
{
    return EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &sample->tried) != 0u;
}

// the recording of a SampleAsked read, where no thread read it before
static void sample_filled(void *context)
{
    const SampleAsked *const asked = (const SampleAsked *)context;
    ToneSample *const sample = &asked->file->samples[asked->sample];
    if (!sample_tried(sample))
    {
        sample->answer = sample_read(asked->file, sample);
        loops_given(asked->file, asked->sample);
        EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &sample->tried, .value = 1u);
    }
}

const ToneSample *tones_sample(ToneSet *set, embed_u32 file, const ToneZone *zone)
{
    ToneSample *const sample = &set->files[file]->samples[zone->sample];
    if (!sample_tried(sample))
    {
        SampleAsked asked = {set->files[file], zone->sample};
        job_ring_run(&s_jobs, sample_filled, &asked);
    }
    return (sample->answer == TONES_READ) ? sample : EMBED_NULL;
}
