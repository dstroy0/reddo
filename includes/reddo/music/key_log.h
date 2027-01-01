// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// key_log.h: each message of the keyboards in a session, in the order in which they came, in a shadow (file_paging.h).
// A record is a range of them, and so is what a person played with no record. Thus a session of any length takes no
// more memory, and its keys are all there up to its end (key_log.c)
#ifndef REDDO_KEY_LOG_H
#define REDDO_KEY_LOG_H
#include "take.h"
#include "tempo.h"
#include "text/file_paging/file_paging.h"

// the messages that wait for one write
#define KEY_LOG_STAGE 64u

// The log. `paged` has the shadow alone, and no text. `stage` has the `staged` messages after the `written` ones of the
// file. `open` is 1 while the log takes messages
typedef struct
{
    FilePaged paged;
    TakeKey stage[KEY_LOG_STAGE];
    embed_u32 staged;
    embed_u32 open;
    embed_u64 written;
} KeyLog;

// The messages from the number `from` to before the number `to`, as they sound from the frame `start` of the song to
// the frame `end`. One before `start` counts as early (TakeKey), and one after `end` does not count. Those that are
// still down end there. Then `back` frames come off each place, as for a pass of a song that goes around
typedef struct
{
    embed_u64 from;
    embed_u64 to;
    embed_u64 start;
    embed_u64 end;
    embed_u64 back;
} KeyRange;

// the log with no message yet, whose file goes to `path`. The first write makes the file. The answer is 0 where the
// path is too long
int key_log_begun(KeyLog *log, const char *path);
// The number that the next message gets
embed_u64 key_log_count(const KeyLog *log);
// `key` after the other messages. The answer is 0 where the log takes none, as the file took no write
int key_log_put(KeyLog *log, const TakeKey *key);
// The message with the number `number` into `out`. The answer is 0 where the log has none
int key_log_at(KeyLog *log, embed_u64 number, TakeKey *out);
// the messages that wait, into the file. The answer is 0 where the log takes no more
int key_log_settled(KeyLog *log);
// The pass `pass` of `range`, from 0 on, in a song that goes around in `cycle`, into `out`. The places of the log go on
// over the turns. The answer is 0 past the last pass
int key_range_passed(const KeyRange *range, const MusicCycle *cycle, embed_u64 pass, KeyRange *out);
// The messages of `range` after those of `take` (take_heard). The answer is a TAKE_*
unsigned int key_log_read(KeyLog *log, const KeyRange *range, MusicTake *take);
// the log given back, and its file removed
void key_log_ended(KeyLog *log);

#endif
