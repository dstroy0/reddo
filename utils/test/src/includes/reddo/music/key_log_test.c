// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// key_log_test.c: the check of the log of the keys (key_log.h). Each message reads back from its file by its number,
// over the ends of the writes and of the reads. A log whose file takes no write closes, and its end removes the file
#include "../../../../../../includes/reddo/music/key_log.h"
#include "platform/platform.h"
#include "song_files.h"

// more than one read of the log, and no whole number of them
#define KEYS 1000u

static KeyLog s_log;

static TakeKey key_made(embed_u32 at)
{
    // a data byte is below 128
    return (TakeKey){.frame = at * 7ULL,
                     .status = ((at % 2u) == 0u) ? 0x90u : 0x80u,
                     .first = (embed_u8)(at % 127u),
                     .second = (embed_u8)((at % 100u) + 1u)};
}

// whether the log gives the messages from `from` to before `to`, as they went in
static int range_reads(embed_u32 from, embed_u32 to)
{
    MusicTake take = {0};
    TakeKey key = {0};
    int right = (key_log_read(&s_log, &(KeyRange){.from = from, .to = to, .end = ~0ULL}, &take) == TAKE_READ) &&
                (take.key.count == (to - from));
    for (embed_u32 at = from; right && (at < to); at += 1u)
    {
        const TakeKey wanted = key_made(at);
        right = platform_array_read(&take.key, at - from, &key) && (key.frame == wanted.frame) &&
                (key.status == wanted.status) && (key.first == wanted.first) && (key.second == wanted.second);
    }
    take_ended(&take);
    return right;
}

static void ranges_checked(void)
{
    char path[PATH_MAX_LEN];
    unsigned long long bytes = 0ULL;
    int right = key_log_begun(&s_log, file_path("keys.log", path));
    for (embed_u32 at = 0u; right && (at < KEYS); at += 1u)
    {
        const TakeKey key = key_made(at);
        right = key_log_put(&s_log, &key) && (((at % 90u) != 0u) || key_log_settled(&s_log));
    }
    check_that(right && (key_log_count(&s_log) == KEYS) && range_reads(0u, KEYS) && range_reads(63u, 65u) &&
                   range_reads(1u, 129u) && range_reads(999u, KEYS) && range_reads(5u, 5u),
               "each range of the keys reads back from the file as it went in");
    TakeKey one = {0};
    right = !key_log_at(&s_log, KEYS, &one);
    for (embed_u32 at = 0u; right && (at < KEYS); at += 1u)
    {
        const TakeKey wanted = key_made(at);
        // some of them wait for the write still
        right = key_log_at(&s_log, at, &one) && (one.frame == wanted.frame) && (one.first == wanted.first);
    }
    check_that(right, "each key reads back by its number, before its write too");
    MusicTake take = {0};
    right = (key_log_read(&s_log, &(KeyRange){.from = 990u, .to = 5000u, .end = ~0ULL}, &take) == TAKE_READ) &&
            (take.key.count == 10ULL);
    take_ended(&take);
    check_that(right, "a range past the last key ends with that key");
    right = platform_file_size(path, &bytes) && (bytes == (KEYS * 16ULL));
    key_log_ended(&s_log);
    check_that(right && !platform_file_size(path, &bytes), "the file has 16 bytes for a key, and it goes with the log");
}

// the keys of a count before the song: a pair that is over, two values of a pedal, and a key that stays down
static void early_checked(void)
{
    static const TakeKey s_early[] = {{.status = 0x90u, .first = 50u, .second = 90u, .early = 1u},
                                      {.status = 0x80u, .first = 50u, .early = 1u},
                                      {.status = 0xb0u, .first = 64u, .second = 90u, .early = 1u},
                                      {.status = 0xb0u, .first = 64u, .second = 127u, .early = 1u},
                                      {.status = 0x90u, .first = 52u, .second = 91u, .early = 1u},
                                      {.frame = 480u, .status = 0x80u, .first = 52u}};
    char path[PATH_MAX_LEN];
    MusicTake take = {0};
    TakeKey pedal = {0};
    TakeKey down = {0};
    TakeKey up = {0};
    int right = key_log_begun(&s_log, file_path("early.log", path));
    for (embed_u32 at = 0u; right && (at < 6u); at += 1u)
    {
        right = key_log_put(&s_log, &s_early[at]);
    }
    right = right && (key_log_read(&s_log, &(KeyRange){.to = 6u, .end = 480ULL}, &take) == TAKE_READ) &&
            (take.key.count == 3ULL) && platform_array_read(&take.key, 0ULL, &pedal) &&
            platform_array_read(&take.key, 1ULL, &down) && platform_array_read(&take.key, 2ULL, &up);
    check_that(right && (pedal.second == 127u) && (down.first == 52u) && (up.status == 0x80u) && (up.frame == 480ULL),
               "the log keeps each key of the count, and a take has those that are still down at its start");
    take_ended(&take);
    key_log_ended(&s_log);
}

// a take from the frame 1000 to the frame 2000. A key goes down before each of the two and up after it
static void punched_checked(void)
{
    static const TakeKey s_played[] = {
        {.frame = 100u, .status = 0x90u, .first = 50u, .second = 90u},  {.frame = 200u, .status = 0x80u, .first = 50u},
        {.frame = 900u, .status = 0x90u, .first = 52u, .second = 91u},  {.frame = 1100u, .status = 0x80u, .first = 52u},
        {.frame = 1900u, .status = 0x90u, .first = 54u, .second = 92u}, {.frame = 2100u, .status = 0x80u, .first = 54u},
        {.frame = 2200u, .status = 0x90u, .first = 56u, .second = 93u}};
    char path[PATH_MAX_LEN];
    MusicTake take = {0};
    TakeKey key[3] = {{0}};
    int right = key_log_begun(&s_log, file_path("punch.log", path));
    for (embed_u32 at = 0u; right && (at < 7u); at += 1u)
    {
        right = key_log_put(&s_log, &s_played[at]);
    }
    right = right &&
            (key_log_read(&s_log, &(KeyRange){.to = 7u, .start = 1000ULL, .end = 2000ULL}, &take) == TAKE_READ) &&
            (take.key.count == 3ULL);
    for (embed_u32 at = 0u; right && (at < 3u); at += 1u)
    {
        right = platform_array_read(&take.key, at, &key[at]);
    }
    check_that(right && (key[0].first == 52u) && (key[0].frame == 1000ULL) && (key[1].frame == 1100ULL) &&
                   (key[2].first == 54u) && (key[2].frame == 1900ULL),
               "a range of the song has the keys inside it, and one that is down at its start from there on");
    take_ended(&take);
    key_log_ended(&s_log);
}

// A record over a cycle from 1000 to 1500 that starts at 800. The places of the log go on over the two turns
static void passes_checked(void)
{
    static const MusicCycle s_cycle = {1000ULL, 1500ULL};
    static const TakeKey s_played[] = {{.frame = 900u, .status = 0x90u, .first = 50u, .second = 90u},
                                       {.frame = 950u, .status = 0x80u, .first = 50u},
                                       {.frame = 1500u, .status = 0x90u, .first = 52u, .second = 91u},
                                       {.frame = 1700u, .status = 0x80u, .first = 52u},
                                       {.frame = 2100u, .status = 0x90u, .first = 54u, .second = 92u},
                                       {.frame = 2150u, .status = 0x80u, .first = 54u}};
    static const embed_u64 s_places[3] = {900ULL, 1000ULL, 1100ULL};
    const KeyRange range = {.to = 6u, .end = 2200ULL};
    char path[PATH_MAX_LEN];
    KeyRange part = {0};
    int right = key_log_begun(&s_log, file_path("passes.log", path));
    for (embed_u32 at = 0u; right && (at < 6u); at += 1u)
    {
        right = key_log_put(&s_log, &s_played[at]);
    }
    for (embed_u32 pass = 0u; right && (pass < 3u); pass += 1u)
    {
        MusicTake take = {0};
        TakeKey key = {0};
        right = key_range_passed(&range, &s_cycle, pass, &part) && (key_log_read(&s_log, &part, &take) == TAKE_READ) &&
                (take.key.count == 2ULL) && platform_array_read(&take.key, 0ULL, &key) &&
                (key.first == (50u + (2u * pass))) && (key.frame == s_places[pass]);
        take_ended(&take);
    }
    check_that(right && ((part.end - part.back) == 1200ULL) && !key_range_passed(&range, &s_cycle, 3ULL, &part),
               "each pass of a cycle has its own keys, at their places in the song");
    check_that(key_range_passed(&range, &(MusicCycle){0}, 0ULL, &part) && (part.end == range.end) &&
                   !key_range_passed(&range, &(MusicCycle){0}, 1ULL, &part),
               "a song with no cycle has one pass");
    key_log_ended(&s_log);
}

static void refused_checked(void)
{
    char path[PATH_MAX_LEN];
    const TakeKey key = key_made(0u);
    // a folder that is not there takes no file
    int right = key_log_begun(&s_log, file_path("no_folder/keys.log", path)) && key_log_put(&s_log, &key);
    check_that(right && !key_log_settled(&s_log) && !key_log_put(&s_log, &key) && (key_log_count(&s_log) == 0ULL) &&
                   range_reads(0u, 0u),
               "a log whose file takes no write closes, and it counts no key that the file has not");
    key_log_ended(&s_log);
    check_that(!key_log_put(&s_log, &key), "a log that did not begin takes no key");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("key_log", s_folder);
    ranges_checked();
    early_checked();
    punched_checked();
    passes_checked();
    refused_checked();
    return check_ended();
}
