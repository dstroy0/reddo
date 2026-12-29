// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// soundtrack_test.c: the check of the sounds of the events of a skeleton, and of the track that mixes them. The sounds
// of the check are WAV files whose samples all have one value. Thus a sample of the track says which sounds play in it.
//
// The bank finds a file with and without the end of its name, and two events share a sound. It keeps the refusal of a
// file that is not there. The track starts each sound at the sample of its key, at the volume and the balance of the
// key, in each play. The videos of an export have the sound in turn with their frames
#include "../../../../../../includes/reddo/reddo2d/export.h"
#include "../../../../../../includes/reddo/reddo2d/export_sink.h"
#include "../../../../../../includes/reddo/reddo2d/soundtrack.h"
#include "../../../check/check.h"
#include "platform/platform.h"

#include "endian/endian.h"
#include "memoria_operor/memoria_operor.h"

// The samples of a second of the check, the samples of each of its sounds, and the bytes of a WAV file before its data
#define CHECK_RATE 8000u
#define CHECK_SAMPLES 400u
#define CHECK_WAVE_HEAD 44u
#define CHECK_FILE (1u << 20u)

static char s_root[PATH_MAX_LEN];
static Reddo2dSheet s_sheet;
static Reddo2dSoundBank s_bank;
static Reddo2dSoundtrack s_track;
static embed_i16 s_out[CHECK_RATE * 3u * AUDIO_CHANNELS];
static unsigned char s_file[CHECK_FILE];
static unsigned long long s_size;
static unsigned int s_line;
static unsigned int s_step;
// the encoding of the sound of the next AVI
static unsigned int s_encoding;

static const char s_text[] =
    "skeleton box\nsize 40 40\nfps 10\naudio sounds\nbone root\nslot root.a attachment square\nskin default\n"
    "attachment root.a.square region\nrect 0 0 10 10 color ff0000ff\nend\nend\n"
    "event step audio step volume 0.5\nevent far/hit audio far/hit.wav\nevent again audio step\nevent plain int 3\n"
    "event gone audio gone\n"
    "animation move\ntime 0\nevent step\ntime 0.5\nevent far/hit volume 1 balance 1\nevent plain\n"
    "root.translate(px 0 0)\ntime 1\nroot.translate(px 4 0)\nend\n"
    "animation lost\ntime 0\nevent gone\ntime 1\nroot.translate(px 4 0)\nend\n"
    "animation quiet\ntime 0\nroot.translate(px 0 0)\ntime 1\nroot.translate(px 4 0)\nend\n";

// the path of `relative` in the folder of the check into `path`
static void path_of(const char *relative, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, relative);
    (void)mmgr_line_finish(&line);
}

static void word_put(unsigned char *at, unsigned int value, mmgr_endian_width width)
{
    (void)EMBED_CALL(parva_extremitas.wr, EndianCfg, .dst = at, .val = value, .width = width);
}

static unsigned int word_at(unsigned long long at)
{
    // the read of 32 bits fits a word
    return (unsigned int)EMBED_CALL(parva_extremitas.rd, EndianCfg, .src = s_file + at, .width = MMGR_ENDIAN_32);
}

// a WAV file `relative` of one channel at CHECK_RATE, whose CHECK_SAMPLES samples are `value`
static void wave_written(const char *relative, unsigned int value)
{
    static unsigned char s_wave[CHECK_WAVE_HEAD + (2u * CHECK_SAMPLES)];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_wave, .src = "RIFF\0\0\0\0WAVEfmt ", .bytes = 16u);
    word_put(s_wave + 4, (CHECK_WAVE_HEAD - 8u) + (2u * CHECK_SAMPLES), MMGR_ENDIAN_32);
    word_put(s_wave + 16, 16u, MMGR_ENDIAN_32);
    word_put(s_wave + 20, 1u, MMGR_ENDIAN_16);
    word_put(s_wave + 22, 1u, MMGR_ENDIAN_16);
    word_put(s_wave + 24, CHECK_RATE, MMGR_ENDIAN_32);
    word_put(s_wave + 28, CHECK_RATE * 2u, MMGR_ENDIAN_32);
    word_put(s_wave + 32, 2u, MMGR_ENDIAN_16);
    word_put(s_wave + 34, 16u, MMGR_ENDIAN_16);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_wave + 36, .src = "data", .bytes = 4u);
    word_put(s_wave + 40, 2u * CHECK_SAMPLES, MMGR_ENDIAN_32);
    for (unsigned int at = 0u; at < CHECK_SAMPLES; at += 1u)
    {
        word_put(s_wave + CHECK_WAVE_HEAD + ((embed_word)at * 2u), value, MMGR_ENDIAN_16);
    }
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    check_that(platform_file_written(path, s_wave, EMBED_SIZEOF(s_wave)), relative);
}

// 1 where the samples of the track from `from` up to `to` are `left` and `right`
static int samples_are(unsigned int from, unsigned int to, int left, int right)
{
    int same = 1;
    for (unsigned int at = from; at < to; at += 1u)
    {
        same = same && (s_out[(embed_word)at * 2u] == left) && (s_out[((embed_word)at * 2u) + 1u] == right);
    }
    return same;
}

static void bank_checked(void)
{
    const unsigned int answer =
        EMBED_CALL(reddo2d_sound_bank.read, Reddo2dSoundBankCfg, .bank = &s_bank, .skeleton_read = &s_sheet.skeleton,
                   .folder = s_root, .rate = CHECK_RATE, .owner = g_view_owner);
    check_that((answer == REDDO2D_READ) && (s_bank.count == 3u), "two events with one path share a sound");
    check_that((s_bank.answer[0] == REDDO2D_READ) && (s_bank.sounds[0].count == CHECK_SAMPLES) &&
                   (s_bank.answer[1] == REDDO2D_READ) && (s_bank.event[2] == 0u),
               "a path reads with and without the end of its name, and in a folder in the folder");
    check_that((s_bank.event[3] == REDDO2D_NONE) && (s_bank.answer[s_bank.event[4]] == REDDO2D_UNREAD),
               "an event with no path has no sound, and a file that is not there is a refusal of its own");
    unsigned char first[REDDO2D_BANK_DIGEST];
    unsigned char second[REDDO2D_BANK_DIGEST];
    Reddo2dSoundBankCfg digest = {
        .skeleton_read = &s_sheet.skeleton, .folder = s_root, .digest_out = first, .owner = g_view_owner};
    int whole = reddo2d_sound_bank.digest(&digest) == REDDO2D_READ;
    digest.digest_out = second;
    whole = whole && (reddo2d_sound_bank.digest(&digest) == REDDO2D_READ);
    check_that(
        whole && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = first, .other = second, .bytes = EMBED_SIZEOF(first)) == 0),
        "the same files have the same digest");
    digest.folder = "nowhere";
    whole = whole && (reddo2d_sound_bank.digest(&digest) == REDDO2D_READ);
    check_that(
        whole && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = first, .other = second, .bytes = EMBED_SIZEOF(first)) != 0),
        "other files have another digest");
    char path[REDDO2D_ART_PATH];
    check_that((EMBED_CALL(reddo2d_sound_bank.found, Reddo2dSoundBankCfg, .folder = "nowhere", .audio = s_root,
                           .name = "sounds/step", .name_length = 11u, .path_out = path) == REDDO2D_READ),
               "a folder of sounds with a root of its own does not follow the skeleton");
}

// the sounds that a loop of `animation` meets from `from` up to `to`, with the first two at `keys`
static unsigned int met(unsigned int animation, double from, double to, Reddo2dSoundtrackKey *keys)
{
    return EMBED_CALL(reddo2d_soundtrack.met, Reddo2dSoundtrackCfg, .skeleton_read = &s_sheet.skeleton,
                      .bank_read = &s_bank, .animation = animation, .from = from, .to = to, .keys_out = keys,
                      .count = 2u);
}

static void met_checked(void)
{
    Reddo2dSoundtrackKey keys[2];
    check_that((met(0u, 0.0, 0.1, keys) == 1u) && (keys[0].sound == 0u) && (keys[0].volume == 0.5f) &&
                   (keys[0].balance == 0.0f),
               "a step from the begin meets the key at 0, with its volume");
    check_that((met(0u, 0.1, 0.5, keys) == 0u) && (met(0u, 0.5, 0.6, keys) == 1u) && (keys[0].sound == 1u) &&
                   (keys[0].balance == 1.0f),
               "a key counts for the step that begins at it, and not for the one that ends there");
    check_that((met(0u, 0.9, 1.1, keys) == 1u) && (keys[0].sound == 0u) && (met(0u, 7.45, 7.55, keys) == 1u) &&
                   (keys[0].sound == 1u),
               "a loop meets its keys in each play");
    check_that((met(0u, 0.0, 9.0, keys) == 2u) && (met(1u, 0.0, 9.0, keys) == 0u),
               "a long step meets each key once, and a sound that does not read has no place");
    unsigned long long events[REDDO2D_EVENTS / 64u] = {0ULL};
    EMBED_CALL(reddo2d_soundtrack.events, Reddo2dSoundtrackCfg, .skeleton_read = &s_sheet.skeleton, .animation = 0u,
               .events_out = events);
    check_that(events[0] == 11ULL, "the events of an animation are those that its keys name");
}

static void track_checked(void)
{
    unsigned int count = 0u;
    check_that(
        (EMBED_CALL(reddo2d_soundtrack.counted, Reddo2dSoundtrackCfg, .skeleton_read = &s_sheet.skeleton,
                    .bank_read = &s_bank, .animation = 0u, .count_out = &count, .line_out = &s_line) == REDDO2D_READ) &&
            (count == 2u),
        "the keys of the events with a sound count");
    EMBED_CALL(reddo2d_soundtrack.begun, Reddo2dSoundtrackCfg, .track = &s_track, .skeleton_read = &s_sheet.skeleton,
               .bank_read = &s_bank);
    EMBED_CALL(reddo2d_soundtrack.animated, Reddo2dSoundtrackCfg, .track = &s_track, .animation = 0u, .plays = 2.0,
               .second = (double)CHECK_RATE);
    // the parts of the mix are of no even count, and the sounds start inside them
    for (unsigned int at = 0u; at < (CHECK_RATE * 3u);)
    {
        const unsigned int left = (CHECK_RATE * 3u) - at;
        const unsigned int part = (left < 701u) ? left : 701u;
        EMBED_CALL(reddo2d_soundtrack.mixed, Reddo2dSoundtrackCfg, .track = &s_track,
                   .out = &s_out[(embed_word)at * 2u], .count = part);
        at += part;
    }
    check_that(samples_are(0u, CHECK_SAMPLES, 1000, 1000) && samples_are(CHECK_SAMPLES, CHECK_RATE / 2u, 0, 0),
               "a key at the start plays at the volume of its event, and its sound ends");
    check_that(samples_are(CHECK_RATE / 2u, (CHECK_RATE / 2u) + CHECK_SAMPLES, 0, 600) &&
                   samples_are((CHECK_RATE / 2u) + CHECK_SAMPLES, CHECK_RATE, 0, 0),
               "a key starts its sound at the sample of its time, and its balance leaves one channel");
    check_that(samples_are(CHECK_RATE, CHECK_RATE + CHECK_SAMPLES, 1000, 1000) &&
                   samples_are((CHECK_RATE * 3u) / 2u, ((CHECK_RATE * 3u) / 2u) + CHECK_SAMPLES, 0, 600) &&
                   samples_are(CHECK_RATE * 2u, CHECK_RATE * 3u, 0, 0),
               "the second play has its sounds again, and there is no third play");
}

// The file `relative` of the check read. The answer is its size, or 0 where it does not read
static unsigned long long file_read(const char *relative)
{
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    s_size = 0ULL;
    return platform_file_read(path, s_file, EMBED_SIZEOF(s_file), &s_size) ? s_size : 0ULL;
}

// The place of the count `count` of the four letters `name` in the last file, or 0 where it has fewer
static unsigned long long name_found(const char *name, unsigned int count)
{
    unsigned long long found = 0ULL;
    unsigned int left = count;
    unsigned long long from = 0ULL;
    while ((left != 0u) && ((from + 4ULL) <= s_size))
    {
        // the file of the check fits a size
        const unsigned char *const next =
            EMBED_CALL(memor.chr, MemoriaCfg, .src = s_file + from, .val = (unsigned char)name[0],
                       .bytes = (embed_word)(s_size - from));
        if ((next == EMBED_NULL) || ((unsigned long long)(next - s_file) + 4ULL > s_size))
        {
            break;
        }
        const int here = EMBED_CALL(memor.cmp, MemoriaCfg, .src = next, .other = name, .bytes = 4u) == 0;
        left -= here ? 1u : 0u;
        // the place is inside the file
        found = here ? (unsigned long long)(next - s_file) : found;
        from = (unsigned long long)(next - s_file) + 1ULL;
    }
    return (left == 0u) ? found : 0ULL;
}

// the animation `animation` exported in `format` to `relative`, with its sound where `audio` is 1
static unsigned int video_made(unsigned int format, const char *animation, const char *relative, unsigned int audio)
{
    static Reddo2dExportSettings s_settings;
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    EMBED_CALL(reddo2d_export_settings.begun, Reddo2dExportSettingsCfg, .format = format, .settings = &s_settings);
    s_settings.fps = 10.0;
    s_settings.audio = audio;
    s_settings.audio_encoding = s_encoding;
    s_settings.animation_type = REDDO2D_EXPORT_SINGLE;
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_settings.animation, .src = animation,
                     .cap = REDDO2D_CHAIN_BYTES);
    s_line = 0u;
    return EMBED_CALL(reddo2d_export.rendered, Reddo2dExportCfg, .text = s_text, .length = EMBED_SIZEOF(s_text) - 1u,
                      .folder = s_root, .out = path, .settings_read = &s_settings, .skin = REDDO2D_NONE,
                      .sheet = &s_sheet, .owner = g_view_owner, .line_out = &s_line, .step_out = &s_step);
}

// An AVI with its sound as AC-3. `harness.py reddo2d ac3` compares that sound with the one of move.avi
static void coded_checked(void)
{
    s_encoding = REDDO2D_AUDIO_AC3;
    check_that((video_made(REDDO2D_FORMAT_AVI, "move", "coded.avi", 1u) == REDDO2D_READ) &&
                   (file_read("coded.avi") != 0ULL) && (name_found("auds", 1u) != 0ULL),
               "an AVI takes its sound as AC-3");
    // the head of the sound comes after the second name of a format: its tag, its channels and its rate
    const unsigned long long head = name_found("strf", 2u);
    check_that((head != 0ULL) && (word_at(head + 8ULL) == ((2u << 16u) | 0x2000u)) &&
                   (word_at(head + 12ULL) == REDDO2D_EXPORT_SOUND_RATE) && (word_at(head + 16ULL) == 24000u),
               "the head of the sound has the tag of AC-3 and its bytes in a second");
    // the third byte of the word is that of the sync word of AC-3 in the order of the file
    check_that((word_at(name_found("01wb", 1u) + 8ULL) & 0xffffu) == 0x770bu, "a chunk starts with a frame of AC-3");
    check_that((video_made(REDDO2D_FORMAT_AVI, "quiet", "coded_quiet.avi", 1u) == REDDO2D_READ) &&
                   (file_read("coded_quiet.avi") != 0ULL) && (name_found("auds", 1u) == 0ULL),
               "an animation with no sound has no stream of AC-3");
    check_that((video_made(REDDO2D_FORMAT_MOV, "move", "coded.mov", 1u) == REDDO2D_READ) &&
                   (file_read("coded.mov") != 0ULL) && (name_found("sowt", 1u) != 0ULL),
               "a MOV keeps its sound as PCM");
    s_encoding = REDDO2D_AUDIO_PCM;
}

static void video_checked(void)
{
    coded_checked();
    check_that((video_made(REDDO2D_FORMAT_AVI, "move", "move.avi", 1u) == REDDO2D_READ) &&
                   (file_read("move.avi") != 0ULL) && (name_found("auds", 1u) != 0ULL) &&
                   (name_found("01wb", 20u) != 0ULL) && (name_found("01wb", 21u) == 0ULL),
               "an AVI has a chunk of sound for each frame, and its index has them too");
    const unsigned long long chunk = name_found("01wb", 6u);
    check_that((word_at(chunk + 4ULL) == (4410u * 4u)) && (word_at(chunk + 8ULL) == (600u << 16u)),
               "the sound of the sixth frame starts with its key, in the right channel alone");
    check_that((video_made(REDDO2D_FORMAT_MOV, "move", "move.mov", 1u) == REDDO2D_READ) &&
                   (file_read("move.mov") != 0ULL) && (name_found("sowt", 1u) != 0ULL) &&
                   (name_found("trak", 2u) != 0ULL) && (name_found("co64", 2u) != 0ULL),
               "a MOV has a track of sound beside the track of its frames");
    check_that((video_made(REDDO2D_FORMAT_WEBM, "move", "move.webm", 1u) == REDDO2D_READ) &&
                   (file_read("move.webm") != 0ULL) && (name_found("A_VO", 1u) != 0ULL) &&
                   (name_found("\x1c\x53\xbb\x6b", 2u) != 0ULL),
               "a WebM has a track of Vorbis, and its cues at the end");
    check_that((video_made(REDDO2D_FORMAT_WEBM, "quiet", "quiet.webm", 1u) == REDDO2D_READ) &&
                   (file_read("quiet.webm") != 0ULL) && (name_found("A_VO", 1u) == 0ULL),
               "a WebM of an animation with no sound has the track of its frames alone");
    check_that((video_made(REDDO2D_FORMAT_MP4, "move", "move.mp4", 1u) == REDDO2D_READ) &&
                   (file_read("move.mp4") != 0ULL) && (name_found("fLaC", 1u) != 0ULL) &&
                   (name_found("dfLa", 1u) != 0ULL) && (name_found("trak", 2u) != 0ULL),
               "an MP4 has a track of FLAC beside the track of its frames");
    check_that((video_made(REDDO2D_FORMAT_MP4, "quiet", "quiet.mp4", 1u) == REDDO2D_READ) &&
                   (file_read("quiet.mp4") != 0ULL) && (name_found("fLaC", 1u) == 0ULL),
               "an MP4 of an animation with no sound has the track of its frames alone");
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    check_that((video_made(REDDO2D_FORMAT_MP4, "lost", "lost.mp4", 1u) == REDDO2D_UNREAD) &&
                   (mmgr_owner_in_use(g_view_owner) == before),
               "an MP4 that refuses gives back its cells");
    check_that((video_made(REDDO2D_FORMAT_WEBM, "lost", "lost.webm", 1u) == REDDO2D_UNREAD) &&
                   (mmgr_owner_in_use(g_view_owner) == before),
               "a WebM that refuses gives back its cells");
    check_that((video_made(REDDO2D_FORMAT_AVI, "move", "mute.avi", 0u) == REDDO2D_READ) &&
                   (file_read("mute.avi") != 0ULL) && (name_found("auds", 1u) == 0ULL),
               "with Include audio off, the video has no sound");
    check_that((video_made(REDDO2D_FORMAT_MOV, "quiet", "quiet.mov", 1u) == REDDO2D_READ) &&
                   (file_read("quiet.mov") != 0ULL) && (name_found("sowt", 1u) == 0ULL),
               "an animation with no key of a sound has no track of it");
    check_that((video_made(REDDO2D_FORMAT_AVI, "lost", "lost.avi", 1u) == REDDO2D_UNREAD) && (s_line == 16u),
               "a sound that is not there refuses at the line of its event");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("soundtrack", s_root);
    char folder[PATH_MAX_LEN];
    path_of("sounds/far", folder);
    (void)platform_folders_made(folder, 0755u);
    wave_written("sounds/step.wav", 2000u);
    wave_written("sounds/far/hit.wav", 600u);
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    const unsigned int read =
        EMBED_CALL(reddo2d_sheet.read, Reddo2dSheetCfg, .text = s_text, .length = EMBED_SIZEOF(s_text) - 1u,
                   .sheet = &s_sheet, .owner = g_view_owner, .line_out = &s_line, .step_out = &s_step);
    check_that(read == REDDO2D_READ, "the skeleton of the check reads");
    if (read == REDDO2D_READ)
    {
        bank_checked();
        met_checked();
        track_checked();
        EMBED_CALL(reddo2d_sound_bank.ended, Reddo2dSoundBankCfg, .bank = &s_bank, .owner = g_view_owner);
    }
    EMBED_CALL(reddo2d_sheet.ended, Reddo2dSheetCfg, .sheet = &s_sheet, .owner = g_view_owner);
    video_checked();
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell of the sounds goes back");
    return check_ended();
}
