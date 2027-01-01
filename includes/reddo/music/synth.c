// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// synth.c: the voices of the module follow its partials (synth.h). After each message, a partial with a new note gives
// its voice that note. The note that the voice played before goes to the tail of the partial, where it fades. Thus a
// note that loses its partial makes no click.
//
// Each voice is a job of a ring. The call pushes them one after the other, and the workers play them as they come. Each
// job has buses of its own, and the sum of whole numbers is the same in each order
#include "synth.h"

#include "../reddo2d/game_files.h"
#include "base/job_ring/job_workers.h"
#include "clz/clz.h"
#include "memoria_operor/memoria_operor.h"
#include "synth_tables.h"

// the least cents of a level that a gain of SYNTH_ONE_BITS has
#define RATIO_LEAST (-28800 * SYNTH_CENT)
#define RATIO_MOST (16800 * SYNTH_CENT)
// the bits of a logarithm after its point, which are near a fiftieth of a cent
#define LEVEL_BITS 16u

embed_i64 synth_ratio(embed_i64 cents)
{
    if (cents < RATIO_LEAST)
    {
        return 0;
    }
    // the place counts from the least one, and thus it is not below 0
    const embed_u64 place = (embed_u64)(((cents > RATIO_MOST) ? RATIO_MOST : cents) - RATIO_LEAST);
    const embed_u64 whole = place / SYNTH_CENT;
    const embed_u64 part = place % SYNTH_CENT;
    const embed_u64 octave = whole / 1200ULL;
    const embed_u64 semitone = (whole % 1200ULL) / 100ULL;
    const embed_u64 cent = whole % 100ULL;
    const embed_u64 from = s_cents[cent];
    const embed_u64 to = (cent == 99ULL) ? s_semitones[1] : s_cents[cent + 1ULL];
    // both tables have 30 bits after the point, and so has the product
    const embed_u64 ratio = ((embed_u64)s_semitones[semitone] * (from + (((to - from) * part) / SYNTH_CENT))) >> 30u;
    // The least place is 24 octaves down. The octaves less the bits past SYNTH_ONE_BITS are the shift, either way
    const embed_u64 past = 24u + 30u - SYNTH_ONE_BITS;
    return (embed_i64)((octave < past) ? (ratio >> (past - octave)) : (ratio << (octave - past)));
}

embed_i32 synth_level(embed_u64 value)
{
    if (value == 0ULL)
    {
        return 0;
    }
    // the octave is the place of the first bit, which a number that is not 0 has
    const embed_u32 octave = 63u - (embed_u32)EMBED_CALL(clz.lead, ClzCfg, .val = value);
    embed_u64 part = (octave > 31u) ? (value >> (octave - 31u)) : (value << (31u - octave));
    embed_u32 bits = octave;
    // The part is from 1 up to 2, with 31 bits after the point. Each square gives the next bit of its logarithm
    for (embed_u32 at = 0u; at < LEVEL_BITS; at += 1u)
    {
        part = (part * part) >> 31u;
        const embed_u32 above = (embed_u32)(part >> 32u);
        part >>= above;
        bits = (bits << 1u) | above;
    }
    // 64 octaves of 1200 * SYNTH_CENT fit 31 bits
    return (embed_i32)(((embed_u64)bits * 1200ULL * SYNTH_CENT) >> LEVEL_BITS);
}

embed_i32 synth_sine(embed_u32 angle)
{
    const embed_u32 quarter = angle >> 30u;
    const embed_u32 inside = (angle >> 8u) & 0x3fffffu;
    // the second and the last quarter go back
    const embed_u32 way = ((quarter & 1u) != 0u) ? (0x400000u - inside) : inside;
    const embed_u32 step = way >> 16u;
    const embed_i32 from = s_sines[step];
    const embed_i32 to = s_sines[(step < 64u) ? (step + 1u) : step];
    // the low 16 bits are the share between two steps
    const embed_i32 value = from + (((to - from) * (embed_i32)(way & 0xffffu)) >> 16);
    return (quarter >= 2u) ? -value : value;
}

embed_i32 synth_cutoff(embed_u32 hertz)
{
    embed_i32 cents = 0;
    // each step is a semitone, up to the last one of the table of the cutoffs
    while ((cents < (12600 * SYNTH_CENT)) && (((synth_ratio(cents) * 16) >> SYNTH_ONE_BITS) < (embed_i64)hertz))
    {
        cents += 100 * SYNTH_CENT;
    }
    return cents;
}

void synth_begun(Synth *synth, ToneSet *set)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = synth, .val = 0, .bytes = EMBED_SIZEOF(*synth));
    canvas_reset(&synth->canvas);
    synth->set = set;
    for (embed_u32 part = 0u; part < CANVAS_PARTS; part += 1u)
    {
        synth->key[part] = CANVAS_NONE;
    }
}

// The partials that a note of `key` at `velocity` needs, for each part that can play it
static void partials_told(Synth *synth, embed_u32 key, embed_u32 velocity)
{
    for (embed_u32 each = 0u; each < CANVAS_PARTS; each += 1u)
    {
        const embed_u8 *const page = synth->canvas.map[CANVAS_PAGE_PART + each];
        const embed_u32 drums = (page[CANVAS_RHYTHM] != 0u) ? 1u : 0u;
        const embed_u32 file = tones_found(synth->set, drums, page[CANVAS_PROGRAM], page[CANVAS_BANK]);
        // the count is 1 or 2
        synth->canvas.part[each].partials =
            (embed_u8)((file != TONE_NONE) ? tones_layers(synth->set, file, key, velocity, synth->turn[file][key])
                                           : 1u);
    }
}

// the first partial of the note of the partial `at`, which is `at` for a note with one
static embed_u32 first_partial(const Synth *synth, embed_u32 at)
{
    embed_u32 first = at;
    for (embed_u32 each = at; each != 0u; each -= 1u)
    {
        const CanvasPartial *const other = &synth->canvas.partial[each - 1u];
        first =
            ((other->state != CANVAS_FREE) && (other->begun == synth->canvas.partial[at].begun)) ? (each - 1u) : first;
    }
    return first;
}

// The recording of the voice of the partial `at`, which begins to play with it. A live note whose recording is not
// there yet waits for a later call. A voice with no recording gives its partial back
static void voice_arrived(Synth *synth, embed_u32 at)
{
    SynthVoice *const voice = &synth->voice[at];
    const ToneZone *const zone = voice->waits;
    if ((zone != EMBED_NULL) && (synth->live != 0u) && !tones_asked(synth->set, voice->file, zone))
    {
        return;
    }
    const ToneSample *const sample = (zone != EMBED_NULL) ? tones_sample(synth->set, voice->file, zone) : EMBED_NULL;
    voice->waits = EMBED_NULL;
    if (sample != EMBED_NULL)
    {
        voice->zone = zone;
        voice->sample = sample;
        voice->at = (embed_u64)zone->from << 32u;
        return;
    }
    if ((zone != EMBED_NULL) && (synth->unread == EMBED_NULL))
    {
        synth->unread = &synth->set->files[voice->file]->samples[zone->sample];
        synth->unread_file = voice->file;
    }
    canvas_partial_ended(&synth->canvas, at);
}

// the note of the partial `at` into its voice. A note with no zone or no recording gives its partial back
static void voice_begun(Synth *synth, embed_u32 at)
{
    const CanvasPartial *const partial = &synth->canvas.partial[at];
    const embed_u8 *const page = synth->canvas.map[CANVAS_PAGE_PART + partial->part];
    const CanvasPart *const part = &synth->canvas.part[partial->part];
    const embed_u32 first = first_partial(synth, at);
    const embed_u32 drums = (page[CANVAS_RHYTHM] != 0u) ? 1u : 0u;
    const embed_u32 file = tones_found(synth->set, drums, page[CANVAS_PROGRAM], page[CANVAS_BANK]);
    const ToneZone *const zone = (file != TONE_NONE)
                                     ? tones_zone(synth->set, file, partial->key, partial->velocity,
                                                  (first != at) ? 1u : 0u, &synth->turn[file][partial->key])
                                     : EMBED_NULL;
    SynthVoice *const voice = &synth->voice[at];
    *voice = (SynthVoice){.begun = partial->begun};
    const int own = (file != TONE_NONE) && (synth->set->files[file]->program == page[CANVAS_PROGRAM]);
    synth->absent[drums][page[CANVAS_PROGRAM] / 64u] |= own ? 0ULL : ((1ULL << 63u) >> (page[CANVAS_PROGRAM] % 64u));
    if (zone == EMBED_NULL)
    {
        canvas_partial_ended(&synth->canvas, at);
        return;
    }
    // the key of the controller 84 goes ahead of the last key, and it needs no pedal
    const int sent = partial->source != CANVAS_NONE;
    const embed_u32 before = sent ? partial->source : synth->key[partial->part];
    const int glides = (sent || (part->portamento >= 0x40u)) && (before != CANVAS_NONE) && (drums == 0u);
    // a key is below 128
    const embed_i32 apart = ((embed_i32)before - (embed_i32)partial->key) * 100 * SYNTH_CENT;
    // a number that looks like chance, for a drum or a part with a random pan
    const embed_u64 chance = (partial->begun * 0x9e3779b97f4a7c15ULL) >> 57u;
    voice->waits = zone;
    voice->file = file;
    voice->part = partial->part;
    voice->key = partial->key;
    voice->velocity = partial->velocity;
    voice->drums = drums;
    voice->volume = zone->volume + synth->set->files[file]->volume;
    voice->cutoff = (zone->cutoff != 0u) ? synth_cutoff(zone->cutoff) : 0;
    // the second partial goes with the first one, which took the last key of the part
    voice->glide = (first != at) ? synth->voice[first].glide : (glides ? apart : 0);
    // the chance has 7 bits
    voice->pan = (embed_i32)chance;
    synth->key[partial->part] = partial->key;
    voice_arrived(synth, at);
}

// Each voice in step with its partial. A voice whose partial is free or has another note goes to the tail
static void voices_followed(Synth *synth)
{
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        const CanvasPartial *const partial = &synth->canvas.partial[at];
        SynthVoice *const voice = &synth->voice[at];
        const int plays = partial->state != CANVAS_FREE;
        const int own = plays && (voice->begun == partial->begun);
        if (!own && (voice->zone != EMBED_NULL))
        {
            synth->tail[at] = *voice;
        }
        if (!own)
        {
            *voice = (SynthVoice){0};
        }
        if (plays && !own)
        {
            voice_begun(synth, at);
        }
        if (own && (voice->key != partial->key))
        {
            // the voice goes on, and its pitch has the way between the two keys to go. A key is below 128
            voice->glide += ((embed_i32)voice->key - (embed_i32)partial->key) * 100 * SYNTH_CENT;
            voice->key = partial->key;
            synth->key[partial->part] = partial->key;
        }
        voice->released = (partial->state == CANVAS_RELEASED) ? 1u : 0u;
    }
}

void synth_message(Synth *synth, embed_u32 status, embed_u32 first, embed_u32 second)
{
    if (((status & 0xf0u) == 0x90u) && (second != 0u))
    {
        partials_told(synth, first, second);
    }
    canvas_message(&synth->canvas, status, first, second);
    voices_followed(synth);
}

int synth_exclusive(Synth *synth, const embed_u8 *bytes, embed_u32 length)
{
    const int taken = canvas_exclusive(&synth->canvas, bytes, length);
    voices_followed(synth);
    return taken;
}

int synth_sounds(const Synth *synth)
{
    int sounds = 0;
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        sounds = sounds || (synth->voice[at].zone != EMBED_NULL) || (synth->tail[at].zone != EMBED_NULL);
    }
    return sounds;
}

// the places of the ring of the voices as a shift, and the voices of a module at most
#define VOICES_SHIFT 6u
#define VOICES_MOST (CANVAS_PARTIALS * 2u)
// The frames that a job plays at most, and the blocks in them
#define RUN_FRAMES 512u

typedef embed_i64 VoiceBus[SYNTH_BUSES][SYNTH_SIDES][SYNTH_BLOCK];

// A voice as a job of the ring, with its ticket there. It plays `count` frames onto the blocks at `bus`, which are its
// own. `fades` is 1 for a voice of a tail. `plays` is 0 from the end of the voice on
typedef struct
{
    const Synth *synth;
    SynthVoice *voice;
    VoiceBus *bus;
    embed_u32 count;
    embed_u32 ticket;
    int fades;
    int plays;
} VoiceJob;

static int voice_job(void *job)
{
    VoiceJob *const one = (VoiceJob *)job;
    for (embed_u32 done = 0u; done < one->count; done += SYNTH_BLOCK)
    {
        const embed_u32 left = one->count - done;
        VoiceBus *const bus = &one->bus[done / SYNTH_BLOCK];
        EMBED_CALL(memor.set, MemoriaCfg, .dst = bus, .val = 0, .bytes = EMBED_SIZEOF(*bus));
        one->plays = one->plays && synth_voice_played(one->synth, one->voice, *bus,
                                                      (left < SYNTH_BLOCK) ? left : SYNTH_BLOCK, one->fades);
    }
    return 1;
}

static EmbedTicketRingSlot s_slots[1u << VOICES_SHIFT];
static JobWorkers s_voices = JOB_WORKERS_INIT(voice_job, s_slots, VOICES_SHIFT);

// The voices of `synth` that sound, each as a job for `count` frames, into `jobs`. The answer is their count
static embed_u32 jobs_made(Synth *synth, embed_u32 count, VoiceJob *jobs)
{
    embed_u32 made = 0u;
    for (embed_u32 at = 0u; at < VOICES_MOST; at += 1u)
    {
        const int fades = (at & 1u) != 0u;
        SynthVoice *const voice = fades ? &synth->tail[at >> 1u] : &synth->voice[at >> 1u];
        if (voice->zone != EMBED_NULL)
        {
            jobs[made] = (VoiceJob){.synth = synth, .voice = voice, .count = count, .fades = fades, .plays = 1};
            made += 1u;
        }
    }
    return made;
}

// The `made` jobs at `jobs` pushed and then waited for, each on the `blocks` blocks of its own at `bus`
static void jobs_played(VoiceJob *jobs, embed_u32 made, VoiceBus *bus, embed_u32 blocks)
{
    for (embed_u32 at = 0u; at < made; at += 1u)
    {
        jobs[at].bus = bus + ((embed_u64)at * blocks);
        jobs[at].ticket = job_workers_push(&s_voices, &jobs[at]);
    }
    for (embed_u32 at = 0u; at < made; at += 1u)
    {
        job_workers_waited(&s_voices, jobs[at].ticket);
    }
}

// the block `block` of each job onto the buses of `synth`
static void blocks_added(Synth *synth, const VoiceJob *jobs, embed_u32 made, embed_u32 block)
{
    // the buses lie side by side
    embed_i64 *const sum = &synth->bus[0][0][0];
    for (embed_u32 at = 0u; at < made; at += 1u)
    {
        const embed_i64 *const from = &jobs[at].bus[block][0][0][0];
        for (embed_u32 one = 0u; one < (EMBED_SIZEOF(VoiceBus) / EMBED_SIZEOF(embed_i64)); one += 1u)
        {
            sum[one] += from[one];
        }
    }
}

// the voices that came to their end, given back
static void voices_ended(Synth *synth, const VoiceJob *jobs, embed_u32 made)
{
    for (embed_u32 at = 0u; at < made; at += 1u)
    {
        if (jobs[at].plays)
        {
            continue;
        }
        *jobs[at].voice = (SynthVoice){0};
        if (!jobs[at].fades)
        {
            // the voices lie in one table, in the order of their partials
            canvas_partial_ended(&synth->canvas, (embed_u32)(jobs[at].voice - synth->voice));
        }
    }
}

// the next `count` frames, RUN_FRAMES at most, as synth_played gives them
static void run_played(Synth *synth, embed_i32 *out, embed_u32 count)
{
    VoiceJob jobs[VOICES_MOST];
    const embed_u32 made = jobs_made(synth, count, jobs);
    const embed_u32 blocks = (count + SYNTH_BLOCK - 1u) / SYNTH_BLOCK;
    const int shared = (made > 1u) && (synth->workers > 1u) && (job_workers_started(&s_voices, synth->workers) != 0u);
    // the blocks of all voices are for this call alone. With no cell for them, the voices play here
    VoiceBus *const bus = shared ? (VoiceBus *)g_platform_guard->temporary_buf_alloc(
                                       (embed_word)made * blocks * EMBED_SIZEOF(VoiceBus), g_game_owner)
                                 : EMBED_NULL;
    if (bus != EMBED_NULL)
    {
        jobs_played(jobs, made, bus, blocks);
    }
    for (embed_u32 done = 0u; done < count; done += SYNTH_BLOCK)
    {
        const embed_u32 run = ((count - done) < SYNTH_BLOCK) ? (count - done) : SYNTH_BLOCK;
        EMBED_CALL(memor.set, MemoriaCfg, .dst = synth->bus, .val = 0, .bytes = EMBED_SIZEOF(synth->bus));
        if (bus != EMBED_NULL)
        {
            blocks_added(synth, jobs, made, done / SYNTH_BLOCK);
        }
        for (embed_u32 at = 0u; (bus == EMBED_NULL) && (at < made); at += 1u)
        {
            VoiceJob *const one = &jobs[at];
            one->plays = one->plays && synth_voice_played(synth, one->voice, synth->bus, run, one->fades);
        }
        synth_effects_played(synth, run);
        for (embed_u32 at = 0u; at < run; at += 1u)
        {
            // 24 voices and two effects of 24 bits stay inside 32 bits
            out[(done + at) * 2u] = (embed_i32)synth->bus[SYNTH_BUS_OUT][0][at];
            out[((done + at) * 2u) + 1u] = (embed_i32)synth->bus[SYNTH_BUS_OUT][1][at];
        }
    }
    voices_ended(synth, jobs, made);
    if (bus != EMBED_NULL)
    {
        g_platform_guard->buf_release(bus, g_game_owner);
    }
}

void synth_played(Synth *synth, embed_i32 *out, embed_u32 count)
{
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        if (synth->voice[at].waits != EMBED_NULL)
        {
            voice_arrived(synth, at);
        }
    }
    for (embed_u32 done = 0u; done < count; done += RUN_FRAMES)
    {
        const embed_u32 left = count - done;
        run_played(synth, out + ((embed_u64)done * 2ULL), (left < RUN_FRAMES) ? left : RUN_FRAMES);
    }
}
