// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pace.c: the pacer of a window, a job on a worker of its own (pace.h)
#include "pace.h"

#include "base/job_ring/job_ring.h"
#include "base/job_ring/job_workers.h"
#include "base/system_calls/system_calls.h"
#include "base/ticket_order/ticket_order.h"

// The pacer: a job on its worker for each wake of the window. While a part moves, an animation plays or a game
// plays, the job waits for the refresh. Else it waits for the next deadline of the chrome. The window pushes the next
// wait at the end of each frame

// the places of the ring of the pacer, as a power of two
#define PACE_JOBS_SHIFT 2u

// the pause of the pacer where the system has no refresh to wait for
#define REDDO_PAUSE_MS 16ULL

// A wait of the pacer: its word, REDDO_PACER_*, and the generation of the wake that the window read before the push.
// Then come its ticket and whether the window pushed it. Last, 1 from the end of the wait, which the job writes before
// it wakes the window. The window can answer that wake before the job ends, and it then has to push the next wait
typedef struct
{
    embed_atomic_word_value word;
    unsigned int seen;
    embed_u32 ticket;
    int pushed;
    embed_atomic_word over;
} ReddoPace;

// the wake that ends a wait for a deadline, where the window gives another one
static Wake s_pace_wake = WAKE_INIT;

// the window that each wait wakes, and the word that the window gave last
static System *s_pace_system;
static embed_atomic_word_value s_paced;

static int reddo_pace_ran(void *job)
{
    // Explicit cast reads the job of the ring as the wait that the window pushed
    ReddoPace *const pace = (ReddoPace *)job;
    if (pace->word == REDDO_PACER_REFRESH)
    {
        if (system_refresh_wait() == 0)
        {
            platform_paused(REDDO_PAUSE_MS);
        }
    }
    else if (EMBED_CALL(wake_internal.wake_wait_seen_for, WakeCtx, .wake = &s_pace_wake, .seen = pace->seen,
                        .milliseconds_u64 = pace->word - REDDO_PACER_DELAYED))
    {
        // the window gave another deadline, or the program ends
        return 1;
    }
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &pace->over, .value = 1u);
    EMBED_CALL(system_table.wake, SystemCfg, .system = s_pace_system);
    return 1;
}

// the waits of the pacer, one for each place of its ring, and the place of the last one
static ReddoPace s_paces[1u << PACE_JOBS_SHIFT];
static unsigned int s_pace_last;
static EmbedTicketRingSlot s_pace_jobs[1u << PACE_JOBS_SHIFT];
static JobWorkers s_pace_workers = JOB_WORKERS_INIT(reddo_pace_ran, s_pace_jobs, PACE_JOBS_SHIFT);
static int s_pacer_runs;

int reddo_pacer_begun(System *system)
{
    s_pace_system = system;
    s_pacer_runs = job_workers_started(&s_pace_workers, 1u) != 0u;
    return s_pacer_runs;
}

void reddo_pacer_ended(void)
{
    EMBED_CALL(wake_internal.wake_all, WakeCtx, .wake = &s_pace_wake);
    if (s_paces[s_pace_last].pushed)
    {
        job_workers_waited(&s_pace_workers, s_paces[s_pace_last].ticket);
    }
}

void reddo_pace_given(embed_atomic_word_value next)
{
    const ReddoPace *const last = &s_paces[s_pace_last];
    const int waits = last->pushed && !ticket_order_done(&s_pace_workers.jobs, last->ticket) &&
                      (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &last->over) == 0u);
    // with no worker, no job can run. A wait for the same word goes on
    if (!s_pacer_runs || (waits && (next == s_paced)))
    {
        return;
    }
    EMBED_CALL(wake_internal.wake_all, WakeCtx, .wake = &s_pace_wake);
    s_paced = next;
    if (next == REDDO_PACER_STILL)
    {
        return;
    }
    s_pace_last = (s_pace_last + 1u) % (1u << PACE_JOBS_SHIFT);
    ReddoPace *const pace = &s_paces[s_pace_last];
    if (pace->pushed)
    {
        // the wait that had this place a lap ago reads it until its end
        job_workers_waited(&s_pace_workers, pace->ticket);
    }
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &pace->over, .value = 0u);
    pace->word = next;
    pace->seen = EMBED_CALL(wake_internal.wake_read, WakeCtx, .wake = &s_pace_wake);
    pace->ticket = job_workers_push(&s_pace_workers, pace);
    pace->pushed = 1;
}

embed_atomic_word_value reddo_pace_until(unsigned long long next_ms, unsigned long long now_ms)
{
    if (next_ms == 0ULL)
    {
        return REDDO_PACER_STILL;
    }
    // a deadline that passed waits the least, 1 millisecond
    const unsigned long long wait_ms = (next_ms > now_ms) ? (next_ms - now_ms) : 1ULL;
    return (embed_atomic_word_value)(((wait_ms < REDDO_PACER_LONGEST_MS) ? wait_ms : REDDO_PACER_LONGEST_MS) +
                                     REDDO_PACER_DELAYED);
}
