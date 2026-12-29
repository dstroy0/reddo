// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_baker.c: the bake of the sheet of the skeleton and the pacer of the window, as jobs on the workers of the job
// ring
#include "reddo_parts.h"
#include "reddo_text.h"
#include "skeleton/skeleton_editor_keys.h"
#include "skeleton/skeleton_editor_tree.h"
#include "skeleton/skeleton_text.h"

// the bit of the setting `Backface culling` in the word `looks`, over the way of an image that no art has
#define REDDO_LOOK_CULLED 4u

// whether the baker must stop the bake `run`: the window asked for a later one, or reddo ends
static int reddo_bake_stopped(unsigned long long run)
{
    return EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &reddo_state()->baked) != run;
}

// the window woken to show the setup pose, which the bake puts before the whole sheet
static void reddo_bake_put(void)
{
    EMBED_CALL(system_table.wake, SystemCfg, .system = reddo_state()->system);
}

// A bake: its count, and the settings `Missing images` and `Backface culling` for it. Then comes the copy of the
// skeleton that reddo keeps, with no cell where the bake reads the text. The window writes them while no bake runs
typedef struct
{
    embed_atomic_word_value run;
    embed_atomic_word_value looks;
    SkeletonTextCopy copy;
} ReddoBake;

// The bytes of `args` baked into the sheet of the view. They are the whole text, or the cell of the copy of the
// skeleton. The bake reads the whole path, and the editor reads the sheet at that path
static void reddo_text_baked(const EachTextLengthCfg *args)
{
    // Explicit cast reads the context as the bake that the job gave
    const ReddoBake *const bake = (const ReddoBake *)args->context;
    const Reddo *const reddo = reddo_state();
    EMBED_CALL(reddo_sheets.baked, CliServersSheetsCfg, .root = reddo->root, .path = reddo->path, .text = args->text,
               .size = args->length,
               .skeleton_read = (bake->copy.cell != EMBED_NULL) ? &bake->copy.skeleton : EMBED_NULL, .run = bake->run,
               .stopped = reddo_bake_stopped, .put = reddo_bake_put,
               // the word holds a REDDO2D_MISSING_* under REDDO_LOOK_CULLED, and each fits an unsigned int
               .missing = (unsigned int)(bake->looks & (REDDO_LOOK_CULLED - 1u)),
               .culled = ((bake->looks & REDDO_LOOK_CULLED) != 0u) ? 1u : 0u);
}

static void reddo_bake_ran(void *context)
{
    // Explicit cast reads the context as the bake that the job gave
    const ReddoBake *const bake = (const ReddoBake *)context;
    if (bake->copy.cell != EMBED_NULL)
    {
        EMBED_CALL(reddo_text_baked, EachTextLengthCfg, .context = context, .text = (const char *)bake->copy.cell,
                   .length = bake->copy.bytes);
        return;
    }
    (void)EMBED_CALL(reddo_text.whole, ReddoTextCfg, .key = reddo_state()->view_key, .each = reddo_text_baked,
                     .context = context);
}

static void reddo_bake_woken(void *context)
{
    (void)context;
    EMBED_CALL(system_table.wake, SystemCfg, .system = reddo_state()->system);
}

int reddo_job_ran(void *job)
{
    // Explicit cast reads the job of the ring as the job that the window pushed
    const RingJob *const own = (const RingJob *)job;
    own->run(own->context);
    return 1;
}

// One worker, which runs the jobs in the order of their tickets. Thus a bake ended before the wake of the window
static EmbedTicketRingSlot s_bake_jobs[1u << REDDO_JOBS_SHIFT];
static JobWorkers s_bake_workers = JOB_WORKERS_INIT(reddo_job_ran, s_bake_jobs, REDDO_JOBS_SHIFT);
static ReddoBake s_bake;
static RingJob s_bake_work = {reddo_bake_ran, &s_bake};
static RingJob s_bake_wakes = {reddo_bake_woken, EMBED_NULL};
// the tickets of the last bake and of its wake, and whether the window pushed one
static embed_u32 s_bake_tickets[2];
static int s_bake_pushed;

int reddo_baker_begun(void)
{
    return job_workers_started(&s_bake_workers, 1u) != 0u;
}

void reddo_baker_ended(void)
{
    if (s_bake_pushed)
    {
        job_workers_waited(&s_bake_workers, s_bake_tickets[0]);
        job_workers_waited(&s_bake_workers, s_bake_tickets[1]);
        skeleton_text_copy_ended(&s_bake.copy);
    }
}

// The bake of the last count that the window asked for, pushed where no bake runs and none had that count. The wake at
// the end of a bake brings the frame that pushes the next one
static void reddo_bake_due(const Reddo *reddo)
{
    // Explicit cast takes the count of the bakes as a word, which no run of reddo fills
    const embed_atomic_word_value asked = (embed_atomic_word_value)reddo->bakes;
    if ((s_bake_pushed && !ticket_order_done(&s_bake_workers.jobs, s_bake_tickets[0])) || (asked == s_bake.run))
    {
        return;
    }
    // no bake runs, and thus the copy of the last one goes back
    skeleton_text_copy_ended(&s_bake.copy);
    s_bake = (ReddoBake){.run = asked, .looks = reddo->looks};
    (void)skeleton_text_copied(reddo->view_key, &s_bake.copy);
    s_bake_tickets[0] = job_workers_push(&s_bake_workers, &s_bake_work);
    s_bake_tickets[1] = job_workers_push(&s_bake_workers, &s_bake_wakes);
    s_bake_pushed = 1;
}

void reddo_art_changed(void)
{
    // the watch has one thread, and so the count has one writer. A count that wraps still changes
    const embed_atomic_word_value count =
        EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &reddo_state()->art_changed);
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &reddo_state()->art_changed,
               .value = count + 1u);
    EMBED_CALL(system_table.wake, SystemCfg, .system = reddo_state()->system);
}

// The baker asked for the sheet where the serial of the text moved, or a file in the folder of the skeleton changed. A
// change of the settings `Missing images` and `Backface culling` asks for it too. A text and art as the last bake read
// them bake no more (servers_sheets_bake.c)
void reddo_sheet_baked(Reddo *reddo)
{
    ReddoTextMarks marks;
    const embed_atomic_word_value art =
        EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &reddo->art_changed);
    const int shows =
        EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_MISSING);
    const int culls =
        EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_BACKFACE);
    const embed_atomic_word_value looks =
        (shows ? REDDO2D_MISSING_SHOWN : REDDO2D_MISSING_BLACK) | (culls ? REDDO_LOOK_CULLED : 0u);
    const int same = looks == reddo->looks;
    if (!reddo_text_marks(reddo->view_key, &marks) ||
        (same && (marks.serial == reddo->baked_serial) && (art == reddo->art_baked)))
    {
        // the bake of a change that came while another bake ran
        reddo_bake_due(reddo);
        return;
    }
    reddo->looks = looks;
    reddo->baked_serial = marks.serial;
    if (art != reddo->art_baked)
    {
        EMBED_CALL(reddo_skeleton_files.refreshed, ReddoSkeletonEditorCfg, .key = reddo->view_key);
    }
    reddo->art_baked = art;
    reddo->bakes += 1ULL;
    // Explicit cast takes the count of the bakes as a word, which no run of reddo fills
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &reddo->baked,
               .value = (embed_atomic_word_value)reddo->bakes);
    reddo_bake_due(reddo);
}

// The pacer of reddo: a job on its worker for each wake of the window. While a part moves, an animation plays or a game
// plays, the job waits for the refresh. Else it waits for the next deadline of the chrome. The window pushes the next
// wait at the end of each frame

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
        // the window gave another deadline, or reddo ends
        return 1;
    }
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &pace->over, .value = 1u);
    EMBED_CALL(system_table.wake, SystemCfg, .system = reddo_state()->system);
    return 1;
}

// the waits of the pacer, one for each place of its ring, and the place of the last one
static ReddoPace s_paces[1u << REDDO_JOBS_SHIFT];
static unsigned int s_pace_last;
static EmbedTicketRingSlot s_pace_jobs[1u << REDDO_JOBS_SHIFT];
static JobWorkers s_pace_workers = JOB_WORKERS_INIT(reddo_pace_ran, s_pace_jobs, REDDO_JOBS_SHIFT);
static int s_pacer_runs;

int reddo_pacer_begun(void)
{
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

void reddo_pace_told(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const embed_atomic_word_value next = EMBED_CALL(reddo_chrome_paced, ReddoReadCfg, .reddo = args->reddo);
    const ReddoPace *const last = &s_paces[s_pace_last];
    const int waits = last->pushed && !ticket_order_done(&s_pace_workers.jobs, last->ticket) &&
                      (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &last->over) == 0u);
    // with no worker, no job can run. A wait for the same word goes on
    if (!s_pacer_runs || (waits && (next == reddo->paced)))
    {
        return;
    }
    EMBED_CALL(wake_internal.wake_all, WakeCtx, .wake = &s_pace_wake);
    reddo->paced = next;
    if (next == REDDO_PACER_STILL)
    {
        return;
    }
    s_pace_last = (s_pace_last + 1u) % (1u << REDDO_JOBS_SHIFT);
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
