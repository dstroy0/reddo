// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// tones_test.c: the check of the sound sets. A set and its SFZ files read into their zones, with the values that a head
// takes from the one above it. A program that the set does not have takes another one. A line with a fault gives the
// path of its file and its number. A recording reads when a note needs it, and one with no file has a refusal
#include "../../../../../../includes/reddo/music/tones.h"
#include "sound_files.h"

#define RECORDING_FRAMES 600u

static ToneSet s_set;
static char s_refused[TONE_PATH_BYTES];
static embed_u32 s_line;
static embed_u32 s_turn[TONE_KEYS];
static short s_sound[RECORDING_FRAMES * 2u];

static embed_u32 set_read(const char *name)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_turn, .val = 0, .bytes = EMBED_SIZEOF(s_turn));
    return tones_read(&s_set, file_path(name, path), s_refused, &s_line);
}

static int refused_is(const char *name)
{
    char path[PATH_MAX_LEN];
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_refused, .other = file_path(name, path),
                      .cap = TONE_PATH_BYTES) != 0;
}

// the zone and the count of the recordings of the next note of `key` from the first file of the set
static const ToneZone *zone_next(embed_u32 key, embed_u32 velocity, embed_u32 layer)
{
    return tones_zone(&s_set, 0u, key, velocity, layer, &s_turn[key]);
}

static embed_u32 layers_next(embed_u32 key, embed_u32 velocity)
{
    return tones_layers(&s_set, 0u, key, velocity, s_turn[key]);
}

// the zone at `at` of the file `file` of the set
static const ToneZone *zone_of(embed_u32 file, embed_u32 at)
{
    return &s_set.files[file]->zones[at];
}

static void zones_checked(void)
{
    text_file("heads.sfz", "// a note, with <region> in it\n"
                           "<control> default_path=takes\\\n"
                           "<global> ampeg_release=0.5 volume=-3 tune=7\n"
                           "<group> transpose=1 lovel=1 hivel=80 loop_mode=loop_continuous\n"
                           "<region> sample=a low take.flac key=40 tune=-5 // the tune goes on the transpose\n"
                           "<region> lokey=41 hikey=50 pitch_keycenter=45\n"
                           "sample=two.flac loop_start=10 loop_end=99 offset=3 cutoff=2500\n"
                           "<group>\n"
                           "<region>key=60 sample=two.flac tune=-20 transpose=-2 pan=-150 unknown_word=9 volume=1.5\n"
                           "<region> key=61 ampeg_attack=0.25 ampeg_hold=1 ampeg_decay=2 ampeg_sustain=40\n"
                           "<region> sample=two.flac hikey=-1\n");
    text_file("heads.txt", "# a set\n\nsounds 1\ntone 1 0 heads.sfz -6.5\n");
    check_that((set_read("heads.txt") == TONES_READ) && (s_set.count == 1u) && (s_set.files[0]->volume == -650) &&
                   (s_set.files[0]->zones_count == 4u) && (s_set.files[0]->samples_count == 2u),
               "a region with a recording is a zone, and two zones share one recording");
    if (s_set.count == 0u)
    {
        return;
    }
    const ToneZone *const first = zone_of(0u, 0u);
    check_that((first->key_low == 40u) && (first->key_high == 40u) && (first->root == 40u) &&
                   (first->velocity_low == 1u) && (first->velocity_high == 80u) && (first->release == 500u) &&
                   (first->volume == -300) && (first->loop == TONE_LOOP_ON),
               "a region takes the values of its group and of the file");
    check_that((first->tune == 95) && (zone_of(0u, 2u)->tune == -220),
               "the transpose goes onto the tune, with either word first");
    const ToneZone *const second = zone_of(0u, 1u);
    check_that((second->key_low == 41u) && (second->key_high == 50u) && (second->root == 45u) &&
                   (second->loop_start == 10u) && (second->loop_end == 99u) && (second->from == 3u) &&
                   (second->cutoff == 2500u) && (second->tune == 107),
               "a region goes on over the lines after its head");
    const ToneZone *const third = zone_of(0u, 2u);
    check_that((third->velocity_low == 0u) && (third->velocity_high == 127u) && (third->loop == TONE_LOOP_OWN) &&
                   (third->pan == -100) && (third->volume == 150) && (third->release == 500u),
               "a new group begins at the values of the file, and a word with no meaning here passes");
    check_that((zone_next(127u, 64u, 0u) == EMBED_NULL) && (zone_next(40u, 81u, 0u) == EMBED_NULL) &&
                   (zone_next(40u, 80u, 0u) == first) && (zone_next(50u, 1u, 0u) == second),
               "a note takes the zone of its key and its velocity, and a zone with the key -1 has no note");
    char wanted[PATH_MAX_LEN];
    char path[TONE_PATH_BYTES];
    check_that(tones_path(s_set.files[0], &s_set.files[0]->samples[0], path) &&
                   (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = path,
                               .other = file_path("takes/a low take.flac", wanted), .cap = TONE_PATH_BYTES) != 0),
               "a recording has the folder of the control before it, and a name with blanks");
    tones_ended(&s_set);
    static const ToneFile s_file = {.text = "takes\\low.wav", .path = "C:\\sets\\one.sfz"};
    const ToneSample sample = {.name_length = 13u};
    check_that(tones_path(&s_file, &sample, path) &&
                   (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = path, .other = "C:\\sets\\takes/low.wav",
                               .cap = TONE_PATH_BYTES) != 0),
               "the folder of a set stays as it is, and only a path inside a file changes its marks");
}

static void turns_checked(void)
{
    text_file("turns.sfz", "<group> key=38 seq_length=3 sample=x.flac\n<region> seq_position=1\n"
                           "<region> seq_position=2\n<region> seq_position=3\n");
    text_file("turns.txt", "sounds 1\ndrums 1 turns.sfz\n");
    int right = set_read("turns.txt") == TONES_READ;
    for (embed_u32 at = 0u; right && (at < 7u); at += 1u)
    {
        right = zone_next(38u, 100u, 0u) == zone_of(0u, at % 3u);
    }
    check_that(right, "the zones with turns play one after the other");
    tones_ended(&s_set);
    text_file("layers.sfz", "<global> sample=x.flac\n<region> hikey=60 seq_length=2 seq_position=1\n"
                            "<region> hikey=60 seq_length=2 seq_position=2\n<region> lokey=50 lovel=64\n");
    text_file("layers.txt", "sounds 1\ntone 1 0 layers.sfz\n");
    right = set_read("layers.txt") == TONES_READ;
    for (embed_u32 at = 0u; right && (at < 5u); at += 1u)
    {
        right = (layers_next(55u, 64u) == 2u) && (zone_next(55u, 64u, 0u) == zone_of(0u, at % 2u)) &&
                (zone_next(55u, 64u, 1u) == zone_of(0u, 2u));
    }
    check_that(right && (layers_next(55u, 63u) == 1u) && (layers_next(49u, 64u) == 1u) &&
                   (zone_next(70u, 64u, 0u) == zone_of(0u, 2u)) && (zone_next(70u, 64u, 1u) == EMBED_NULL),
               "two zones of the same key play at once, and the turn goes on by one for both");
    tones_ended(&s_set);
}

static void programs_checked(void)
{
    text_file("one.sfz", "<region> sample=x.flac\n");
    text_file("two words.sfz", "<region> sample=x.flac\n");
    text_file("programs.txt", "sounds 1\ntone 10 0 one.sfz\ntone 10 8 one.sfz 3\ntone 40 0 \"two words.sfz\"\n"
                              "drums 5 one.sfz\ntone 3 1 one.sfz\n");
    check_that((set_read("programs.txt") == TONES_READ) && (s_set.count == 5u), "a name with a blank has quotes");
    check_that((tones_found(&s_set, 0u, 9u, 0u) == 0u) && (tones_found(&s_set, 0u, 9u, 8u) == 1u) &&
                   (tones_found(&s_set, 0u, 9u, 3u) == 0u),
               "a variation that the set does not have takes the variation 0");
    check_that((tones_found(&s_set, 0u, 30u, 0u) == 0u) && (tones_found(&s_set, 0u, 127u, 0u) == 2u) &&
                   (tones_found(&s_set, 0u, 5u, 0u) == 4u) && (tones_found(&s_set, 0u, 0u, 0u) == 4u) &&
                   (tones_found(&s_set, 1u, 0u, 0u) == 3u),
               "a program that the set does not have takes the nearest one below it, or else the first one");
    tones_ended(&s_set);
    text_file("tones.txt", "sounds 1\ntone 1 0 one.sfz\n");
    check_that((set_read("tones.txt") == TONES_READ) && (tones_found(&s_set, 1u, 0u, 0u) == TONE_NONE),
               "a set with no drums has none");
    tones_ended(&s_set);
}

// whether the set `text` has a refusal with the answer `answer` at the line `line` of the file `name`
static int refuses(const char *text, embed_u32 answer, const char *name, embed_u32 line)
{
    text_file("bad.txt", text);
    const int right = (set_read("bad.txt") == answer) && refused_is(name) && ((line == 0u) || (s_line == line));
    tones_ended(&s_set);
    return right;
}

static void refusals_checked(void)
{
    check_that((set_read("none.txt") == TONES_UNREAD) && refused_is("none.txt"), "a set with no file has a refusal");
    tones_ended(&s_set);
    check_that(refuses("", TONES_LINE, "bad.txt", 0u) && refuses("tone 1 0 one.sfz\n", TONES_LINE, "bad.txt", 1u) &&
                   refuses("sounds 2\n", TONES_LINE, "bad.txt", 1u),
               "a set with no head, or with that of another version, has a refusal");
    check_that(refuses("sounds 1\n\ntone 0 0 one.sfz\n", TONES_LINE, "bad.txt", 3u) &&
                   refuses("sounds 1\ntone 129 0 one.sfz\n", TONES_LINE, "bad.txt", 2u) &&
                   refuses("sounds 1\ntone 1 128 one.sfz\n", TONES_LINE, "bad.txt", 2u) &&
                   refuses("sounds 1\ntone 1 0\n", TONES_LINE, "bad.txt", 2u) &&
                   refuses("sounds 1\ntone 1 0 one.sfz 1 2\n", TONES_LINE, "bad.txt", 2u) &&
                   refuses("sounds 1\ntone 1 0 one.sfz loud\n", TONES_LINE, "bad.txt", 2u) &&
                   refuses("sounds 1\nhorn 1 0 one.sfz\n", TONES_LINE, "bad.txt", 2u),
               "a line that is no statement has a refusal with its number");
    check_that(refuses("sounds 1\ntone 1 0 one.sfz\ndrums 1 absent.sfz\n", TONES_UNREAD, "absent.sfz", 0u),
               "an SFZ file that is not there gives its path");
    static const char *const s_faults[] = {"<region> sample=x.flac\nkey=loud\n",
                                           "<region> sample=x.flac\n<chord>\n",
                                           "<region> sample=x.flac\n<region sample=y.flac\n",
                                           "<region> sample=x.flac\nloop_mode=round\n",
                                           "<region> sample=x.flac\nloop_start=-1\n",
                                           "<region> sample=x.flac\nword\n"};
    int right = 1;
    for (embed_u32 at = 0u; at < (EMBED_SIZEOF(s_faults) / EMBED_SIZEOF(s_faults[0])); at += 1u)
    {
        text_file("fault.sfz", s_faults[at]);
        right = right && refuses("sounds 1\ntone 1 0 fault.sfz\n", TONES_LINE, "fault.sfz", 2u);
    }
    check_that(right, "a fault of an SFZ file gives the path of that file and the line");
}

static void recordings_checked(void)
{
    for (embed_u32 at = 0u; at < RECORDING_FRAMES; at += 1u)
    {
        // both values are inside 16 bits
        s_sound[at * 2u] = (short)((embed_i32)at * 40 - 12000);
        s_sound[(at * 2u) + 1u] = (short)(12000 - (embed_i32)at * 37);
    }
    flac_file("right.flac", s_sound, RECORDING_FRAMES);
    wave_file("right.wav", s_sound, RECORDING_FRAMES, 0u, 0u);
    text_file("wrong.flac", "this is no recording");
    text_file("sounds.sfz", "<region> key=1 sample=right.flac\n<region> key=2 sample=wrong.flac\n"
                            "<region> key=3 sample=none.flac\n<region> key=4 sample=right.wav\n");
    text_file("sounds.txt", "sounds 1\ntone 1 0 sounds.sfz\n");
    const int read = set_read("sounds.txt") == TONES_READ;
    check_that(read && (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg,
                                   .word = &s_set.files[0]->samples[0].tried) == 0u),
               "a recording does not read before a note needs it");
    if (!read)
    {
        return;
    }
    const ToneSample *const sample = tones_sample(&s_set, 0u, zone_of(0u, 0u));
    int right = (sample != EMBED_NULL) && (sample->count == RECORDING_FRAMES) && (sample->channels == 2u) &&
                (sample->rate == SOUND_FILE_RATE);
    for (embed_u32 at = 0u; right && (at < (RECORDING_FRAMES * 2u)); at += 1u)
    {
        right = sample->frames[at] == ((embed_i32)s_sound[at] * 256);
    }
    check_that(right, "a recording of 16 bits has its samples in 24 bits");
    const ToneSample *const wave = tones_sample(&s_set, 0u, zone_of(0u, 3u));
    check_that((wave != EMBED_NULL) && (sample != EMBED_NULL) && (wave->count == sample->count) &&
                   (wave->channels == 2u) && (wave->rate == SOUND_FILE_RATE) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = wave->frames, .other = sample->frames,
                               .bytes = EMBED_SIZEOF(embed_i32) * RECORDING_FRAMES * 2u) == 0),
               "a WAV file has the same samples as the FLAC file of its sound");
    check_that((tones_sample(&s_set, 0u, zone_of(0u, 1u)) == EMBED_NULL) &&
                   (s_set.files[0]->samples[1].answer == TONES_SOUND) &&
                   (tones_sample(&s_set, 0u, zone_of(0u, 2u)) == EMBED_NULL) &&
                   (s_set.files[0]->samples[2].answer == TONES_UNREAD),
               "a file that is no recording, and one that is not there, have a refusal");
    tones_ended(&s_set);
}

// the zone `at` of the set as the read of its recording leaves it, whether its loop has these values
static int loop_is(embed_u32 at, embed_u8 loop, embed_u32 start, embed_u32 end)
{
    const ToneZone *const zone = zone_of(0u, at);
    return (tones_sample(&s_set, 0u, zone) != EMBED_NULL) && (zone->loop == loop) && (zone->loop_start == start) &&
           (zone->loop_end == end);
}

static void loops_checked(void)
{
    wave_file("round.wav", s_sound, RECORDING_FRAMES, 100u, 499u);
    wave_file("plain.wav", s_sound, RECORDING_FRAMES, 0u, 0u);
    text_file("round.sfz", "<region> key=1 sample=round.wav\n<region> key=2 sample=round.wav loop_mode=no_loop\n"
                           "<region> key=3 sample=round.wav loop_mode=loop_sustain loop_start=0\n"
                           "<region> key=4 sample=round.wav loop_end=300\n<region> key=5 sample=plain.wav\n"
                           "<region> key=6 sample=plain.wav loop_mode=loop_continuous loop_start=5 loop_end=9\n");
    text_file("round.txt", "sounds 1\ntone 1 0 round.sfz\n");
    const int read = set_read("round.txt") == TONES_READ;
    check_that(read && loop_is(0u, TONE_LOOP_ON, 100u, 499u) && loop_is(4u, TONE_LOOP_NONE, 0u, 0u),
               "a zone that names no loop has that of its recording");
    check_that(read && (zone_of(0u, 1u)->loop == TONE_LOOP_NONE) && loop_is(2u, TONE_LOOP_KEY, 0u, 499u) &&
                   loop_is(3u, TONE_LOOP_ON, 100u, 300u) && loop_is(5u, TONE_LOOP_ON, 5u, 9u),
               "each word of a loop goes ahead of the recording");
    tones_ended(&s_set);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("tones", s_folder);
    zones_checked();
    turns_checked();
    programs_checked();
    refusals_checked();
    recordings_checked();
    loops_checked();
    return check_ended();
}
