// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// key_log.c: the messages of a session in a shadow (key_log.h). Each has the same size, and thus its number gives its
// place in the file. A write that the disk refuses closes the log, and the messages before it still read
#include "key_log.h"

#include "platform/platform_pool.h"

_Static_assert(EMBED_SIZEOF(TakeKey) == 16u, "key_log.c: a message of the file has 16 bytes, and none without a name");

int key_log_begun(KeyLog *log, const char *path)
{
    *log = (KeyLog){0};
    log->open = (EMBED_CALL(file_paging_open, FilePagingOpenCfg, .paged = &log->paged, .path = "", .shadow = path,
                            .owner = g_game_owner) == FILE_PAGE_DONE)
                    ? 1u
                    : 0u;
    return log->open != 0u;
}

embed_u64 key_log_count(const KeyLog *log)
{
    return log->written + log->staged;
}

int key_log_at(KeyLog *log, embed_u64 number, TakeKey *out)
{
    if (number >= log->written)
    {
        const embed_u64 at = number - log->written;
        *out = (at < log->staged) ? log->stage[at] : (TakeKey){0};
        return at < log->staged;
    }
    return EMBED_CALL(file_paging_shadow_read, FilePagingShadowCfg, .paged = &log->paged, .bytes = (char *)out,
                      .size = EMBED_SIZEOF(TakeKey), .at = number * EMBED_SIZEOF(TakeKey)) == FILE_PAGE_DONE;
}

int key_log_settled(KeyLog *log)
{
    unsigned long long at = 0ULL;
    if ((log->open != 0u) && (log->staged != 0u))
    {
        const FilePageAnswer put =
            EMBED_CALL(file_paging_shadow_put, FilePagingShadowCfg, .paged = &log->paged,
                       .text = (const char *)log->stage, .size = log->staged * EMBED_SIZEOF(TakeKey), .at_out = &at);
        log->open = (put == FILE_PAGE_DONE) ? 1u : 0u;
        log->written += (put == FILE_PAGE_DONE) ? log->staged : 0u;
        log->staged = 0u;
    }
    return log->open != 0u;
}

int key_log_put(KeyLog *log, const TakeKey *key)
{
    if ((log->open == 0u) || ((log->staged == KEY_LOG_STAGE) && !key_log_settled(log)))
    {
        return 0;
    }
    log->stage[log->staged] = *key;
    log->staged += 1u;
    return 1;
}

// `key` of the log into `take`, as `range` has it. The answer is 0 where the pool has no room
static int key_ranged(const KeyRange *range, MusicTake *take, TakeKey key)
{
    if (key.frame > range->end)
    {
        return 1;
    }
    if (key.frame < range->start)
    {
        key.early = 1u;
        key.frame = range->start;
    }
    key.frame -= range->back;
    return take_heard(take, &key);
}

int key_range_passed(const KeyRange *range, const MusicCycle *cycle, embed_u64 pass, KeyRange *out)
{
    *out = *range;
    if (cycle->to == 0ULL)
    {
        return pass == 0ULL;
    }
    const embed_u64 length = cycle->to - cycle->from;
    const embed_u64 from = (pass == 0ULL) ? 0ULL : (cycle->to + ((pass - 1ULL) * length));
    const embed_u64 to = cycle->to + (pass * length);
    out->start = (range->start > from) ? range->start : from;
    // a key at the turn is the first one of the next pass alone
    out->end = (range->end < to) ? range->end : (to - 1ULL);
    out->back = pass * length;
    return (pass == 0ULL) || (from < range->end);
}

unsigned int key_log_read(KeyLog *log, const KeyRange *range, MusicTake *take)
{
    (void)key_log_settled(log);
    const embed_u64 to = (range->to < log->written) ? range->to : log->written;
    TakeKey part[KEY_LOG_STAGE];
    for (embed_u64 at = range->from; at < to; at += KEY_LOG_STAGE)
    {
        const embed_u64 count = ((to - at) < KEY_LOG_STAGE) ? (to - at) : KEY_LOG_STAGE;
        if (EMBED_CALL(file_paging_shadow_read, FilePagingShadowCfg, .paged = &log->paged, .bytes = (char *)part,
                       .size = count * EMBED_SIZEOF(TakeKey), .at = at * EMBED_SIZEOF(TakeKey)) != FILE_PAGE_DONE)
        {
            return TAKE_UNREAD;
        }
        for (embed_u64 each = 0ULL; each < count; each += 1ULL)
        {
            if (!key_ranged(range, take, part[each]))
            {
                return TAKE_NO_CELL;
            }
        }
    }
    return TAKE_READ;
}

void key_log_ended(KeyLog *log)
{
    if (log->paged.owner != EMBED_NULL)
    {
        EMBED_CALL(file_paging_close, FilePagingCfg, .paged = &log->paged);
    }
    *log = (KeyLog){0};
}
