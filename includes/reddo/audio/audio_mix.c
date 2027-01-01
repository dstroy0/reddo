// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// audio_mix.c: the mixer (audio.h). The ring holds the orders as segments of one order each. The thread of the game
// fills the next segment and publishes it, and the thread of the device takes the front segment and releases it.
//
// A pass of the mix clears the sum, then adds each voice. A voice adds each sample times the gain of its channel,
// shifted down by 15 bits. A sum of 32 voices stays inside 32 bits. The pass then clamps each sample of the sum to 16
// bits. The adds go in any order and give the same bits, as each add is whole. Thus a voice that ends takes the place
// of the last voice.
//
// A voice at its own pitch adds the frames of its sound as they lie. Another one goes between two frames of its sound
// for each frame of the output, and its frames go into a buffer first. A fade moves the gain once for each
// AUDIO_FADE_STEP frames.
//
// The lanes add AUDIO_LANES samples at a time, and the samples past the last whole step go one at a
// time
#include "audio.h"
#include "embed_compiler_directives.h"
#include "memoria_operor/memoria_operor.h"

#if EMBED_HAS_VECTOR_SIZE && EMBED_HAS_BUILTIN(__builtin_convertvector) &&                                             \
    EMBED_HAS_BUILTIN(__builtin_elementwise_min) && EMBED_HAS_BUILTIN(__builtin_elementwise_max)
#define AUDIO_VECTOR 1
#else
#define AUDIO_VECTOR 0
#endif

// the least and the most sample of 16 bits with a sign
#define AUDIO_SAMPLE_LEAST (-32768)
#define AUDIO_SAMPLE_MOST 32767

#if AUDIO_VECTOR
// AUDIO_LANES samples of 16 bits and of 32 bits with a sign
typedef embed_i16 AudioShorts EMBED_VECTOR(16);
typedef embed_i32 AudioWords EMBED_VECTOR(32);
_Static_assert(EMBED_SIZEOF(AudioWords) == AUDIO_LANES * EMBED_SIZEOF(embed_i32),
               "AudioWords holds AUDIO_LANES samples");

// the value `value` in each lane
static inline AudioWords mix_splat(embed_i32 value)
{
    const AudioWords lanes = {0};
    return lanes + value;
}

// the two numbers at `pair` in turn, as the samples of the channels lie
static inline AudioWords mix_paired(const embed_i32 *pair)
{
    return (AudioWords){pair[0], pair[1], pair[0], pair[1], pair[0], pair[1], pair[0], pair[1]};
}
#endif

_Static_assert(AUDIO_CHANNELS == 2u, "the gains of a voice are those of the left and the right channel");
_Static_assert((EMBED_SIZEOF(AudioOrder) & (EMBED_SIZEOF(AudioOrder) - 1u)) == 0u,
               "the bytes of an order are a power of two, as the ring takes them");
_Static_assert((AUDIO_ORDERS & (AUDIO_ORDERS - 1u)) == 0u, "AUDIO_ORDERS is a power of two, as the ring takes it");
_Static_assert((long long)AUDIO_VOICES *(AUDIO_SAMPLE_MOST + 1LL) <= 0x7fffffffLL,
               "a sum of AUDIO_VOICES voices at full gain stays inside 32 bits");

void audio_mixer_begun(const AudioCfg *args)
{
    AudioMixer *const mixer = args->mixer;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = mixer, .val = 0, .bytes = EMBED_SIZEOF(*mixer));
    mixer->sounds = args->sounds;
    mixer->sounds_count = args->sounds_count;
    // the gain is above 0, and an unsigned int holds it
    EMBED_ATOMIC_STORE(&mixer->loudness, (unsigned int)AUDIO_GAIN_ONE);
    (void)anularis.init(&(AnularisCfg){.ring = &mixer->orders,
                                       .buf = mixer->order_bytes,
                                       .capacity = EMBED_SIZEOF(mixer->order_bytes),
                                       .segment_count = AUDIO_ORDERS});
}

void audio_stated(const AudioCfg *args)
{
    EMBED_ATOMIC_STORE(&args->mixer->state, args->state);
}

void audio_loudness(const AudioCfg *args)
{
    const embed_i32 low = (args->gain < 0) ? 0 : args->gain;
    // the gain is above 0, and an unsigned int holds it
    EMBED_ATOMIC_STORE(&args->mixer->loudness, (unsigned int)((low > AUDIO_GAIN_ONE) ? AUDIO_GAIN_ONE : low));
}

// The bits of a gain of a voice below 1/32768. Thus a slow fade moves in each of its steps
#define MIX_GAIN_BITS 8

// The order `order` put in the ring of `mixer`. The answer is AUDIO_READ, or AUDIO_FULL
static unsigned int mix_ordered(AudioMixer *mixer, const AudioOrder *order)
{
    embed_word at = 0u;
    if (!anularis.seg_next(&(AnularisCfg){.ring = &mixer->orders, .out_index = &at}))
    {
        return AUDIO_FULL;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = anularis.seg_at(&(AnularisCfg){.ring = &mixer->orders, .index = at}),
               .src = order, .bytes = EMBED_SIZEOF(*order));
    anularis.seg_publish(&(AnularisCfg){.ring = &mixer->orders});
    return AUDIO_READ;
}

unsigned int audio_played(const AudioCfg *args)
{
    const AudioOrder order = {.kind = AUDIO_ORDER_PLAY,
                              .sound = args->sound,
                              .gain = args->gain,
                              .balance = args->balance,
                              .deck = args->deck,
                              .looped = args->looped,
                              .pitch = args->pitch,
                              .fade = args->fade,
                              .start = args->start,
                              .holds = args->holds,
                              .stays = args->stays};
    return mix_ordered(args->mixer, &order);
}

unsigned int audio_changed(const AudioCfg *args)
{
    const AudioOrder order = {.kind = AUDIO_ORDER_CHANGE,
                              .gain = args->gain,
                              .balance = args->balance,
                              .deck = args->deck,
                              .fade = args->fade,
                              .stops = args->stops};
    return mix_ordered(args->mixer, &order);
}

unsigned int audio_kept(const AudioCfg *args)
{
    const AudioOrder order = {.kind = AUDIO_ORDER_KEEP, .deck = args->deck};
    return mix_ordered(args->mixer, &order);
}

unsigned int audio_resumed(const AudioCfg *args)
{
    const AudioOrder order = {.kind = AUDIO_ORDER_RESUME, .deck = args->deck, .fade = args->fade};
    return mix_ordered(args->mixer, &order);
}

// the voice `voice` given back, as the last voice takes its place
static void mix_voice_given(AudioMixer *mixer, unsigned int voice)
{
    mixer->voices -= 1u;
    mixer->voice[voice] = mixer->voice[mixer->voices];
}

// The place of the voice that plays on the deck `deck`, AUDIO_VOICES for none
static unsigned int mix_deck_found(const AudioMixer *mixer, unsigned int deck)
{
    unsigned int found = AUDIO_VOICES;
    for (unsigned int voice = 0u; voice < mixer->voices; voice += 1u)
    {
        found = (mixer->voice[voice].deck == deck) ? voice : found;
    }
    return found;
}

// The voice that a new sound takes: the next free one, else the one with no deck that is furthest into its sound. Where
// each voice has a deck, the first one goes
static unsigned int mix_voice_taken(AudioMixer *mixer)
{
    if (mixer->voices < AUDIO_VOICES)
    {
        mixer->voices += 1u;
        return mixer->voices - 1u;
    }
    unsigned int furthest = AUDIO_VOICES;
    for (unsigned int voice = 0u; voice < AUDIO_VOICES; voice += 1u)
    {
        const int first = furthest == AUDIO_VOICES;
        const int further = first || (mixer->voice[voice].at > mixer->voice[furthest].at);
        furthest = ((mixer->voice[voice].deck == 0u) && further) ? voice : furthest;
    }
    return (furthest < AUDIO_VOICES) ? furthest : 0u;
}

// the number `value` clamped from `least` to AUDIO_GAIN_ONE
static embed_i32 mix_bounded(embed_i32 value, embed_i32 least)
{
    const embed_i32 low = (value < least) ? least : value;
    return (low > AUDIO_GAIN_ONE) ? AUDIO_GAIN_ONE : low;
}

// The goal of each channel of `voice` from the gain and the balance of an order, each clamped to its range. A balance
// to one side takes its share from the gain of the other side. With no `fade` the voice is there at once
static void mix_goal_set(AudioVoice *voice, embed_i32 gain, embed_i32 balance, unsigned int fade)
{
    const embed_i32 kept = mix_bounded(gain, 0);
    const embed_i32 side = mix_bounded(balance, -AUDIO_GAIN_ONE);
    // a gain of 16 bits with its MIX_GAIN_BITS has 24 bits
    voice->goal[0] = ((kept * (AUDIO_GAIN_ONE - ((side > 0) ? side : 0))) >> 15) * (1 << MIX_GAIN_BITS);
    voice->goal[1] = ((kept * (AUDIO_GAIN_ONE + ((side < 0) ? side : 0))) >> 15) * (1 << MIX_GAIN_BITS);
    voice->left = fade;
    voice->gain[0] = (fade == 0u) ? voice->goal[0] : voice->gain[0];
    voice->gain[1] = (fade == 0u) ? voice->goal[1] : voice->gain[1];
}

// the voice `made` put on `mixer`. One on a deck ends the voice that plays there
static void mix_voice_begun(AudioMixer *mixer, const AudioVoice *made)
{
    const unsigned int old = (made->deck != 0u) ? mix_deck_found(mixer, made->deck) : AUDIO_VOICES;
    const unsigned int voice = (old < AUDIO_VOICES) ? old : mix_voice_taken(mixer);
    mixer->voice[voice] = *made;
}

// the order `order` of a play. A sound that the mixer does not have, or that has no frame, plays nothing
static void mix_play_taken(AudioMixer *mixer, const AudioOrder *order)
{
    if ((order->sound >= mixer->sounds_count) || (mixer->sounds[order->sound].count == 0u) ||
        (order->deck > AUDIO_DECKS))
    {
        return;
    }
    const unsigned int asked = (order->pitch == 0u) ? AUDIO_PITCH_ONE : order->pitch;
    const unsigned int raised = (asked < AUDIO_PITCH_LEAST) ? AUDIO_PITCH_LEAST : asked;
    AudioVoice made = {.sound = order->sound,
                       .at = order->start,
                       .pitch = (raised > AUDIO_PITCH_MOST) ? AUDIO_PITCH_MOST : raised,
                       .deck = order->deck,
                       .looped = order->looped,
                       .holds = order->holds};
    const unsigned int old = (order->deck != 0u) ? mix_deck_found(mixer, order->deck) : AUDIO_VOICES;
    AudioVoice *const held = &mixer->voice[(old < AUDIO_VOICES) ? old : 0u];
    if ((order->stays != 0u) && (old < AUDIO_VOICES) && (held->sound == order->sound) && (held->stops == 0u))
    {
        held->pitch = made.pitch;
        mix_goal_set(held, order->gain, order->balance, order->fade);
        return;
    }
    mix_goal_set(&made, order->gain, order->balance, order->fade);
    mix_voice_begun(mixer, &made);
}

// The order `order` of a change on each voice of its deck. A voice that stops with no fade ends here
static void mix_change_taken(AudioMixer *mixer, const AudioOrder *order)
{
    unsigned int voice = 0u;
    while (voice < mixer->voices)
    {
        AudioVoice *const held = &mixer->voice[voice];
        const int named = held->deck == order->deck;
        const int ends = named && (order->stops != 0u) && (order->fade == 0u);
        if (named)
        {
            held->stops = order->stops;
            mix_goal_set(held, order->gain, order->balance, order->fade);
        }
        if (ends)
        {
            mix_voice_given(mixer, voice);
        }
        voice += ends ? 0u : 1u;
    }
}

// The order `order` that keeps the voice of a deck, or that plays the kept one again. A kept voice has the goal of its
// fade as its gain
static void mix_deck_taken(AudioMixer *mixer, const AudioOrder *order)
{
    const unsigned int deck = order->deck;
    if ((deck == 0u) || (deck > AUDIO_DECKS))
    {
        return;
    }
    const unsigned int bit = 1u << (deck - 1u);
    const unsigned int voice = mix_deck_found(mixer, deck);
    if (order->kind == AUDIO_ORDER_KEEP)
    {
        mixer->kept_bits |= (voice < AUDIO_VOICES) ? bit : 0u;
        mixer->kept[deck] = (voice < AUDIO_VOICES) ? mixer->voice[voice] : mixer->kept[deck];
        return;
    }
    const AudioVoice *const held = &mixer->voice[(voice < AUDIO_VOICES) ? voice : 0u];
    const int there = (voice < AUDIO_VOICES) && (held->sound == mixer->kept[deck].sound) && (held->stops == 0u);
    // a deck that still plays the kept sound goes on with it
    if (((mixer->kept_bits & bit) == 0u) || there)
    {
        return;
    }
    AudioVoice made = mixer->kept[deck];
    made.stops = 0u;
    made.waited = 0u;
    made.left = order->fade;
    for (unsigned int channel = 0u; channel < AUDIO_CHANNELS; channel += 1u)
    {
        made.gain[channel] = (order->fade == 0u) ? made.goal[channel] : 0;
    }
    mix_voice_begun(mixer, &made);
}

// each order in the ring taken and released
static void mix_orders_taken(AudioMixer *mixer)
{
    embed_word at = 0u;
    while (anularis.seg_front(&(AnularisCfg){.ring = &mixer->orders, .out_index = &at}))
    {
        AudioOrder order;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &order,
                   .src = anularis.seg_at(&(AnularisCfg){.ring = &mixer->orders, .index = at}),
                   .bytes = EMBED_SIZEOF(order));
        anularis.seg_release(&(AnularisCfg){.ring = &mixer->orders});
        switch (order.kind)
        {
        case AUDIO_ORDER_PLAY:
            mix_play_taken(mixer, &order);
            break;
        case AUDIO_ORDER_CHANGE:
            mix_change_taken(mixer, &order);
            break;
        default:
            mix_deck_taken(mixer, &order);
            break;
        }
    }
}

// The `count` samples at `samples`, each times the gain of its channel at `gain` and shifted down by 15 bits, added
// into the sum `sum`. The first sample is one of the left channel. With `lanes`, the whole steps of AUDIO_LANES go as
// lanes
static void mix_added(embed_i32 *sum, const embed_i16 *samples, unsigned int count, const embed_i32 *gain, int lanes)
{
    unsigned int at = 0u;
#if AUDIO_VECTOR
    if (lanes)
    {
        const AudioWords gains = mix_paired(gain);
        for (; (at + AUDIO_LANES) <= count; at += AUDIO_LANES)
        {
            AudioShorts taken;
            AudioWords total;
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &taken, .src = &samples[at], .bytes = EMBED_SIZEOF(taken));
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &total, .src = &sum[at], .bytes = EMBED_SIZEOF(total));
            total += (__builtin_convertvector(taken, AudioWords) * gains) >> 15;
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &sum[at], .src = &total, .bytes = EMBED_SIZEOF(total));
        }
    }
#else
    (void)lanes;
#endif
    for (; at < count; at += 1u)
    {
        sum[at] += ((embed_i32)samples[at] * gain[at & 1u]) >> 15;
    }
}

// The `count` samples of the sum `sum` clamped to 16 bits into `out`. With `lanes`, the whole steps of AUDIO_LANES go
// as lanes
static void mix_clamped(embed_i16 *out, const embed_i32 *sum, unsigned int count, int lanes)
{
    unsigned int at = 0u;
#if AUDIO_VECTOR
    if (lanes)
    {
        const AudioWords least = mix_splat(AUDIO_SAMPLE_LEAST);
        const AudioWords most = mix_splat(AUDIO_SAMPLE_MOST);
        for (; (at + AUDIO_LANES) <= count; at += AUDIO_LANES)
        {
            AudioWords total;
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &total, .src = &sum[at], .bytes = EMBED_SIZEOF(total));
            const AudioShorts clamped = __builtin_convertvector(
                __builtin_elementwise_min(__builtin_elementwise_max(total, least), most), AudioShorts);
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &out[at], .src = &clamped, .bytes = EMBED_SIZEOF(clamped));
        }
    }
#endif
    for (; at < count; at += 1u)
    {
        const embed_i32 low = (sum[at] < AUDIO_SAMPLE_LEAST) ? AUDIO_SAMPLE_LEAST : sum[at];
        // the clamp keeps the sample inside 16 bits with a sign
        out[at] = (embed_i16)((low > AUDIO_SAMPLE_MOST) ? AUDIO_SAMPLE_MOST : low);
    }
}

// The part of `sound` that a voice plays, from `start` up to `end`. A voice that loops has the loop of the sound, or
// all of it where the loop has no frame inside the sound
typedef struct
{
    unsigned int start;
    unsigned int end;
} MixSpan;

static MixSpan mix_spanned(const AudioSound *sound, unsigned int looped)
{
    const int inside = (sound->loop_end <= sound->count) && (sound->loop_start < sound->loop_end);
    const MixSpan loop = {sound->loop_start, sound->loop_end};
    const MixSpan whole = {0u, sound->count};
    return ((looped != 0u) && inside) ? loop : whole;
}

// The next `frames` frames of `voice` at most, as they play. `from` takes their place. They lie in the sound itself, or
// in the buffer of `mixer` for a voice at another pitch. The voice goes on past them, and one that loops goes round.
// The answer is their count, 0 for a voice at its end
static unsigned int mix_frames_taken(AudioMixer *mixer, AudioVoice *voice, unsigned int frames, const embed_i16 **from)
{
    const AudioSound *const sound = &mixer->sounds[voice->sound];
    const MixSpan span = mix_spanned(sound, voice->looped);
    const unsigned int length = span.end - span.start;
    if (voice->at >= span.end)
    {
        if (voice->looped == 0u)
        {
            return 0u;
        }
        voice->at = span.start + ((voice->at - span.end) % length);
    }
    if ((voice->pitch == AUDIO_PITCH_ONE) && (voice->part == 0u))
    {
        const unsigned int left = span.end - voice->at;
        const unsigned int taken = (left < frames) ? left : frames;
        *from = &sound->frames[(embed_word)voice->at * AUDIO_CHANNELS];
        voice->at += taken;
        return taken;
    }
    unsigned int made = 0u;
    for (; (made < frames) && (voice->at < span.end); made += 1u)
    {
        const unsigned int after = voice->at + 1u;
        // the frame after the last one is the first one of the loop, or the last one again
        const unsigned int next = (after < span.end) ? after : ((voice->looped != 0u) ? span.start : voice->at);
        for (unsigned int channel = 0u; channel < AUDIO_CHANNELS; channel += 1u)
        {
            const embed_i32 one = sound->frames[((embed_word)voice->at * AUDIO_CHANNELS) + channel];
            const embed_i32 other = sound->frames[((embed_word)next * AUDIO_CHANNELS) + channel];
            // half of the part has 15 bits, and a place between two samples of 16 bits is one too
            const embed_i32 part = (embed_i32)(voice->part >> 1u);
            mixer->pitched[(made * AUDIO_CHANNELS) + channel] = (embed_i16)(one + (((other - one) * part) >> 15));
        }
        const unsigned int moved = voice->part + voice->pitch;
        voice->at += moved >> 16u;
        voice->part = moved & 0xffffu;
        const int round = (voice->looped != 0u) && (voice->at >= span.end);
        voice->at = round ? (span.start + ((voice->at - span.end) % length)) : voice->at;
    }
    *from = mixer->pitched;
    return made;
}

// the gain of each channel of `voice` taken `frames` frames on toward its goal
static void mix_faded(AudioVoice *voice, unsigned int frames)
{
    for (unsigned int channel = 0u; channel < AUDIO_CHANNELS; channel += 1u)
    {
        const embed_i64 way = (embed_i64)voice->goal[channel] - voice->gain[channel];
        // the frames are at most those left, and a place between two gains holds in 32 bits
        voice->gain[channel] += (embed_i32)((way * frames) / voice->left);
    }
    voice->left -= frames;
}

// The voice `voice` added into the first `frames` frames of the sum, with the gain `loudness` of all voices. The answer
// is 1 where it ends
static int mix_voice_added(AudioMixer *mixer, AudioVoice *voice, unsigned int frames, embed_i32 loudness, int lanes)
{
    unsigned int done = 0u;
    while (done < frames)
    {
        const unsigned int rest = frames - done;
        const unsigned int step = (voice->left < AUDIO_FADE_STEP) ? voice->left : AUDIO_FADE_STEP;
        const unsigned int asked = ((voice->left != 0u) && (step < rest)) ? step : rest;
        const embed_i16 *from = EMBED_NULL;
        const unsigned int taken = mix_frames_taken(mixer, voice, asked, &from);
        if (taken == 0u)
        {
            return 1;
        }
        // each gain is AUDIO_GAIN_ONE at most, and the product stays in 32 bits
        const embed_i32 gain[AUDIO_CHANNELS] = {((voice->gain[0] >> MIX_GAIN_BITS) * loudness) >> 15,
                                                ((voice->gain[1] >> MIX_GAIN_BITS) * loudness) >> 15};
        mix_added(&mixer->sum[done * AUDIO_CHANNELS], from, taken * AUDIO_CHANNELS, gain, lanes);
        done += taken;
        if (voice->left != 0u)
        {
            mix_faded(voice, (taken < voice->left) ? taken : voice->left);
            if ((voice->left == 0u) && (voice->stops != 0u))
            {
                return 1;
            }
        }
    }
    // a sound that loops has no end
    return (voice->looped == 0u) && (voice->at >= mixer->sounds[voice->sound].count);
}

// Whether the voice `voice` waits, as another voice holds its deck. A voice that waited and can go on fades in again
static int mix_waits(const AudioMixer *mixer, AudioVoice *voice)
{
    int held = 0;
    for (unsigned int other = 0u; (voice->deck != 0u) && (other < mixer->voices); other += 1u)
    {
        held = held || (mixer->voice[other].holds == voice->deck);
    }
    if (!held && (voice->waited != 0u))
    {
        // a voice on its way to its end goes on with that fade
        const int back = voice->stops == 0u;
        voice->gain[0] = back ? 0 : voice->gain[0];
        voice->gain[1] = back ? 0 : voice->gain[1];
        voice->left = back ? AUDIO_FADE_BACK : voice->left;
    }
    voice->waited = held ? 1u : 0u;
    return held;
}

// One pass of the mix of `mixer` into the `frames` frames at `out`, AUDIO_BLOCK at most. The gain of each voice takes
// the gain `loudness` of all voices. A voice at its end gives its place to the last voice
static void mix_pass(AudioMixer *mixer, embed_i16 *out, unsigned int frames, embed_i32 loudness, int lanes)
{
    const unsigned int samples = frames * AUDIO_CHANNELS;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = mixer->sum, .val = 0, .bytes = samples * EMBED_SIZEOF(embed_i32));
    unsigned int voice = 0u;
    while (voice < mixer->voices)
    {
        AudioVoice *const held = &mixer->voice[voice];
        const int ended = !mix_waits(mixer, held) && mix_voice_added(mixer, held, frames, loudness, lanes);
        if (ended)
        {
            mix_voice_given(mixer, voice);
        }
        voice += ended ? 0u : 1u;
    }
    mix_clamped(out, mixer->sum, samples, lanes);
}

// The `count` frames at `out` mixed from `mixer` in passes of AUDIO_BLOCK, after the orders start their voices. A
// paused mixer makes no pass. The frames of a muted mixer and of a paused one are silence
static void mix_all(const AudioCfg *args, int lanes)
{
    AudioMixer *const mixer = args->mixer;
    // one read of each holds for the whole call, as the other thread can write them at any time
    const unsigned int state = EMBED_ATOMIC_LOAD(&mixer->state);
    // the gain is AUDIO_GAIN_ONE at most, inside 32 bits with a sign
    const embed_i32 loudness = (embed_i32)EMBED_ATOMIC_LOAD(&mixer->loudness);
    if (state != AUDIO_PAUSED)
    {
        mix_orders_taken(mixer);
        for (unsigned int at = 0u; at < args->count; at += AUDIO_BLOCK)
        {
            const unsigned int frames = ((args->count - at) < AUDIO_BLOCK) ? args->count - at : AUDIO_BLOCK;
            mix_pass(mixer, &args->out[at * AUDIO_CHANNELS], frames, loudness, lanes);
        }
    }
    if (state != AUDIO_SOUNDING)
    {
        // the count of the frames widens to a size before the product
        EMBED_CALL(memor.set, MemoriaCfg, .dst = args->out, .val = 0,
                   .bytes = (embed_word)args->count * AUDIO_CHANNELS * EMBED_SIZEOF(embed_i16));
    }
}

void audio_mixed(const AudioCfg *args)
{
    mix_all(args, 1);
}

void audio_mixed_scalar(const AudioCfg *args)
{
    mix_all(args, 0);
}
