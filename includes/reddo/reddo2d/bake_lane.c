// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// bake_lane.c: the lanes of a bake, which draw its frames at the same time, each a job of the workers of a ring. A lane
// is a copy of the bake with its own pose, physics, track, frame, layer, clip and vertices. It has the raster and the
// frames of the companions of its own too. The art, the regions and the records of the frames are those of the bake.
//
// Each lane steps the pose of every frame, as the physics of a frame needs the frames before it. A lane draws only the
// frames whose place modulo the count of the lanes is its own place. Thus no two lanes write one record or one place
// of a page, and the frames are the same at each count of lanes. The lanes of a live skeleton take whole animations in
// place of frames (bake.c)
#include "bake_internal.h"
#include "base/job_ring/job_workers.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

// The parts of a lane in the cell of its pass. First come its bake, its frame, its layer and its cover. Then come the
// four parts of its clip, its vertices, the raster of a companion and the frame of each kind of companion. Each of
// these is a part of the bake too. Last comes the room of its paint
#define LANE_PARTS 13u
#define LANE_PARTS_OWN 12u

// The lanes of one pass. It holds what a lane runs, the page that the pass fills, and the count of the lanes. Then
// comes the word of the end of the pass: 0, or 1 more than the place of the first frame that no lane needs to draw
typedef struct
{
    unsigned int (*run)(Bake *bake, const BakeLane *lane);
    unsigned int page;
    Raster *page_raster;
    unsigned int count;
    embed_atomic_u32 ends;
} LanePass;

// A lane as a job. It holds its pass, its bake, and its place. Then come the parts of its cell that it clears before
// its first frame, EMBED_NULL for the first lane. Last are its answer, and the place of the frame that refused
typedef struct
{
    LanePass *pass;
    Bake *bake;
    unsigned char *unclear;
    embed_word unclear_bytes;
    BakeLane lane;
    unsigned int answer;
    unsigned int refused_at;
} LaneRun;

unsigned long long bake_room_bytes(const Bake *bake)
{
    const unsigned long long of_parts = reddo2d_svg_room(&bake->whole->shapes.document, bake->width, bake->height);
    const Reddo2dSvgDocument *const art = bake->args->art_read;
    const unsigned long long of_art = (art != EMBED_NULL) ? reddo2d_svg_room(art, bake->width, bake->height) : 0ULL;
    return (((of_art > of_parts) ? of_art : of_parts) + 7ULL) & ~7ULL;
}

// the bytes of each part of the cell of a lane of `bake` into `parts`, and their sum as the answer
static unsigned long long lane_measured(const Bake *bake, unsigned long long *parts)
{
    const unsigned long long *const whole = bake->measure->parts;
    // the parts of the cell of the bake that a lane has of its own (bake.c)
    static const unsigned int s_own[LANE_PARTS_OWN] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 10u, 12u, 13u, 14u};
    unsigned long long bytes = 0ULL;
    for (unsigned int at = 0u; at < LANE_PARTS_OWN; at += 1u)
    {
        parts[at] = whole[s_own[at]];
        bytes += parts[at];
    }
    parts[LANE_PARTS_OWN] = bake_room_bytes(bake);
    return bytes + parts[LANE_PARTS_OWN];
}

// The lane bake at `cell`: a copy of `bake`, with the parts of a lane in the cell. The parts after the bake are not
// clear. The lane clears them on its own thread, and starts the frames of its companions with no image
static Bake *lane_laid(const Bake *bake, unsigned char *cell, const unsigned long long *parts)
{
    unsigned char *place[LANE_PARTS];
    unsigned char *next = cell;
    for (unsigned int at = 0u; at < LANE_PARTS; at += 1u)
    {
        place[at] = next;
        next += parts[at];
    }
    Bake *const own = (Bake *)(void *)place[0];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = own, .src = bake, .bytes = EMBED_SIZEOF(Bake));
    own->held_args = *bake->args;
    own->held_args.refused_out = &own->refused;
    own->args = &own->held_args;
    own->refused = 0u;
    own->frame.pixels = (Color *)(void *)place[1];
    own->layer.pixels = (Color *)(void *)place[2];
    own->cover = (float *)(void *)place[3];
    own->clip.points = (VectorPoint *)(void *)place[4];
    own->clip.work = (VectorFillWork *)(void *)place[5];
    own->clip.scratch = (VectorFillWork *)(void *)place[6];
    own->clip.counts = place[7];
    own->positions = (float *)(void *)place[8];
    own->companion.pixels = (Color *)(void *)place[9];
    for (unsigned int kind = 0u; kind < REDDO2D_COMPANIONS; kind += 1u)
    {
        own->companion_frame[kind].pixels = (Color *)(void *)place[10u + kind];
    }
    own->room = (void *)place[LANE_PARTS_OWN];
    return own;
}

// The end of the pass moved to the place `place`, where it is not before that place. The lowest place stays. Thus the
// refusal of the first frame comes back at each order of the threads
static void lane_ends_at(embed_atomic_u32 *ends, unsigned int place)
{
    embed_u32 had = EMBED_CALL(embed_atomic_u32_table.load, EmbedAtomicU32LoadCfg, .word = ends);
    while (((had == 0u) || (had > (place + 1u))) && !EMBED_CALL(embed_atomic_u32_table.swap_if, EmbedAtomicU32SwapIfCfg,
                                                                .word = ends, .expected = &had, .value = place + 1u))
    {
    }
}

unsigned int bake_lane_asked(const Bake *bake, const BakeLane *lane)
{
    // Explicit cast reads the word of the pass, which the pass of the lane holds
    embed_atomic_u32 *const ends = (embed_atomic_u32 *)lane->ends;
    const embed_u32 end = EMBED_CALL(embed_atomic_u32_table.load, EmbedAtomicU32LoadCfg, .word = ends);
    if ((end != 0u) && ((bake->frames_count + 1u) >= end))
    {
        return REDDO2D_STOPPED;
    }
    const Reddo2dBakeCfg *const args = bake->args;
    // the first lane runs on the thread of the call, and the caller answers on that thread alone
    if ((lane->at != 0u) || (args->stopped == EMBED_NULL) || (args->stopped(args->context) == 0))
    {
        return REDDO2D_READ;
    }
    lane_ends_at(ends, 0u);
    return REDDO2D_STOPPED;
}

// A lane run from its first frame to its last. A refusal ends the other lanes at that frame. The answer is always 1,
// and the worker that ran the lane stays for the next job
static int lane_ran(void *context)
{
    // Explicit cast reads the context as the lane that the start gave
    LaneRun *const run = (LaneRun *)context;
    if (run->unclear != EMBED_NULL)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = run->unclear, .val = 0u, .bytes = run->unclear_bytes);
        // a companion with no image has a color of its own, and the clear comes before it
        bake_companions_begun(run->bake);
    }
    run->bake->frames_count = 0u;
    run->answer = run->pass->run(run->bake, &run->lane);
    run->refused_at = run->bake->frames_count;
    if ((run->answer != REDDO2D_READ) && (run->answer != REDDO2D_STOPPED))
    {
        lane_ends_at(&run->pass->ends, run->refused_at);
    }
    return 1;
}

// the ring of the lanes as a shift, 2^5 places. A pass pushes BAKE_LANES - 1 lanes at most
#define LANE_JOBS_SHIFT 5u

// the workers of each bake of the program, and the places of their ring
static EmbedTicketRingSlot s_lane_jobs[1u << LANE_JOBS_SHIFT];
static JobWorkers s_lane_workers = JOB_WORKERS_INIT(lane_ran, s_lane_jobs, LANE_JOBS_SHIFT);

// The pass of `count` lanes run, the first on the thread of the call. A lane with no worker to run it runs on
// the thread of the call after the first. The answer is REDDO2D_READ, or the refusal of the lane whose frame came
// first. A lane that only stopped gives its answer where no lane has a refusal.
//
// Each lane after the first has `bytes` bytes of parts after the `own` bytes of its bake
static unsigned int lanes_ran(Bake *const *lanes, LanePass *pass, unsigned long long own, unsigned long long bytes)
{
    const Bake *const bake = lanes[0];
    const unsigned int count = pass->count;
    LaneRun runs[BAKE_LANES];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = runs, .val = 0u, .bytes = EMBED_SIZEOF(runs));
    EMBED_CALL(embed_atomic_u32_table.store, EmbedAtomicU32StoreCfg, .word = &pass->ends, .value = 0u);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        runs[at].pass = pass;
        runs[at].bake = lanes[at];
        // the parts of a lane are parts of the cell of the bake, which a size holds
        runs[at].unclear = (at == 0u) ? EMBED_NULL : ((unsigned char *)(void *)lanes[at] + (embed_word)own);
        runs[at].unclear_bytes = (embed_word)bytes;
        runs[at].lane = (BakeLane){at, count, pass->page, pass->page_raster, &pass->ends};
    }
    const embed_u32 helpers = (count > 1u) ? job_workers_started(&s_lane_workers, count - 1u) : 0u;
    embed_u32 ticket[BAKE_LANES];
    for (unsigned int at = 1u; (at < count) && (at <= helpers); at += 1u)
    {
        ticket[at] = job_workers_push(&s_lane_workers, &runs[at]);
    }
    (void)lane_ran(&runs[0]);
    unsigned int answer = runs[0].answer;
    unsigned int first = runs[0].refused_at;
    for (unsigned int at = 1u; at < count; at += 1u)
    {
        if (at <= helpers)
        {
            job_workers_waited(&s_lane_workers, ticket[at]);
        }
        else
        {
            (void)lane_ran(&runs[at]);
        }
        const LaneRun *const run = &runs[at];
        const int refused = (run->answer != REDDO2D_READ) && (run->answer != REDDO2D_STOPPED);
        const int whole = (answer == REDDO2D_READ) || (answer == REDDO2D_STOPPED);
        if (refused && (whole || (run->refused_at < first)))
        {
            answer = run->answer;
            first = run->refused_at;
            *bake->args->refused_out = run->bake->refused;
        }
    }
    return answer;
}

// the lanes that a bake can use: one for each processor and one for each frame, BAKE_LANES at most
static unsigned int lanes_most(const Bake *bake)
{
    const unsigned int processors = platform_processors();
    const unsigned int lanes = (processors < BAKE_LANES) ? processors : BAKE_LANES;
    const unsigned int framed = (bake->measure->frames < lanes) ? bake->measure->frames : lanes;
    return (framed == 0u) ? 1u : framed;
}

// The pass run on its lanes, in one cell of the temporary tier that lasts as long as the pass. The first lane is the
// bake, and the room of its paint comes first in the cell. Then comes each other lane whole. Where the tier has no such
// cell, the pass has a lane less, down to one. The answer is that of the lanes, or REDDO2D_NO_CELL
static unsigned int lanes_lent(Bake *bake, LanePass *pass)
{
    unsigned long long parts[LANE_PARTS];
    const unsigned long long bytes = lane_measured(bake, parts);
    const unsigned long long room = parts[LANE_PARTS_OWN];
    unsigned char *cell = g_platform_guard->temporary_buf_alloc(
        (embed_word)(room + (bytes * (unsigned long long)(pass->count - 1u))), bake->args->owner);
    while ((cell == EMBED_NULL) && (pass->count > 1u))
    {
        pass->count -= 1u;
        cell = g_platform_guard->temporary_buf_alloc(
            (embed_word)(room + (bytes * (unsigned long long)(pass->count - 1u))), bake->args->owner);
    }
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    Bake *lanes[BAKE_LANES] = {bake};
    for (unsigned int at = 1u; at < pass->count; at += 1u)
    {
        lanes[at] = lane_laid(bake, cell + (embed_word)(room + (bytes * (at - 1u))), parts);
    }
    bake->room = cell;
    const unsigned int answer = lanes_ran(lanes, pass, parts[0], bytes - parts[0]);
    bake->room = EMBED_NULL;
    g_platform_guard->buf_release(cell, bake->args->owner);
    return answer;
}

unsigned int bake_lanes_ran(Bake *bake, unsigned int (*run)(Bake *bake, const BakeLane *lane), unsigned int page,
                            Raster *page_raster)
{
    // the count of a pass that found its cell serves the passes after it
    bake->lanes_count = (bake->lanes_count == 0u) ? lanes_most(bake) : bake->lanes_count;
    // a live skeleton paints nothing onto a page, and one lane with no room ends that pass
    const int clear = (bake->args->live != EMBED_NULL) && (page_raster != EMBED_NULL);
    LanePass pass = {.run = run, .page = page, .page_raster = page_raster, .count = clear ? 1u : bake->lanes_count};
    bake->kept_left = BAKE_KEPT_BYTES / pass.count;
    unsigned int answer = clear ? lanes_ran(&bake, &pass, 0ULL, 0ULL) : lanes_lent(bake, &pass);
    // the kept frames can hold the cells that the pass lacks, and the pass runs again without them at any count
    while ((answer == REDDO2D_NO_CELL) && (bake_kept_ended(bake) || (pass.count > 1u)))
    {
        // The paints of all the lanes take cells at the same time, and fewer lanes take fewer. Thus the pass runs again
        // on half of them, from a clear frame
        const embed_word pixels = (embed_word)bake->width * bake->height;
        EMBED_CALL(memor.set, MemoriaCfg, .dst = bake->frame.pixels, .val = 0u, .bytes = pixels * EMBED_SIZEOF(Color));
        EMBED_CALL(memor.set, MemoriaCfg, .dst = bake->layer.pixels, .val = 0u, .bytes = pixels * EMBED_SIZEOF(Color));
        // the cover of a clip is a part of the cell of the bake, which a size holds
        EMBED_CALL(memor.set, MemoriaCfg, .dst = bake->cover, .val = 0u, .bytes = (embed_word)bake->measure->parts[3]);
        EMBED_CALL(memor.set, MemoriaCfg, .dst = bake->reach, .val = 0u, .bytes = EMBED_SIZEOF(bake->reach));
        bake_companions_begun(bake);
        *bake->args->refused_out = 0u;
        pass.count = (pass.count > 1u) ? (pass.count / 2u) : 1u;
        answer = lanes_lent(bake, &pass);
    }
    bake->lanes_count = pass.count;
    bake->frames_count = bake->measure->frames;
    return answer;
}
