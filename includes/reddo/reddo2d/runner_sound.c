// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// runner_sound.c: the sounds of the steps of a world as orders of the mixer. The music, the ambience and the jingle are
// the decks 1 to 3 of the mixer (game.h). The music and the ambience go round, and a jingle holds the music.
//
// Each volume of an order goes by the volume of its sound, from the line of the sound in the game. A music or an
// ambience that plays already goes on, and it takes the volume and the balance of the new play alone. A full ring drops
// an order, and the step goes on
#include "runner_internal.h"

// a number in 16.16 from -1 to 1 as a gain of the mixer
static embed_i32 sound_gain(embed_i32 value)
{
    return value / (REDDO2D_FIXED(1) / AUDIO_GAIN_ONE);
}

// The volume of the sound that the order `order` is for. A play brings it from the line of the sound. A deck keeps it
// for the orders after the play, and a deck that plays a kept sound again takes that of the kept one
static embed_i32 sound_volume(Reddo2dRunner *runner, const Reddo2dSoundOrder *order)
{
    embed_i32 *const plays = &runner->deck_volume[order->deck];
    embed_i32 *const kept = &runner->kept_volume[order->deck];
    *plays = (order->kind == REDDO2D_AUDIO_PLAY) ? runner->play.game.sounds[order->sound].volume : *plays;
    *plays = (order->kind == REDDO2D_AUDIO_RESUME) ? *kept : *plays;
    *kept = (order->kind == REDDO2D_AUDIO_KEEP) ? *plays : *kept;
    return *plays;
}

// the order `order` of a step put into the mixer of `runner`
static void sound_put(Reddo2dRunner *runner, const Reddo2dSoundOrder *order)
{
    const int goes_round = (order->deck == REDDO2D_DECK_MUSIC) || (order->deck == REDDO2D_DECK_AMBIENCE);
    // the steps are 32767 at most and the speed is 1 at least, and thus the frames hold in 32 bits
    const embed_u64 frames = ((embed_u64)(unsigned int)order->steps * AUDIO_RATE) / runner->play.game.speed;
    // two numbers from 0 to 1 in 16.16, whose product fits 64 bits and then 32
    const embed_i32 volume = (embed_i32)(((embed_i64)order->volume * sound_volume(runner, order)) / REDDO2D_FIXED(1));
    AudioCfg cfg = {.mixer = &runner->mixer,
                    .sound = order->sound,
                    .gain = sound_gain(volume),
                    .balance = sound_gain(order->balance),
                    .deck = order->deck,
                    .looped = goes_round ? 1u : 0u,
                    .stays = goes_round ? 1u : 0u,
                    // a pitch is above 0
                    .pitch = (unsigned int)order->pitch,
                    .fade = (unsigned int)((frames > 0xffffffffULL) ? 0xffffffffULL : frames),
                    .holds = (order->deck == REDDO2D_DECK_JINGLE) ? REDDO2D_DECK_MUSIC : REDDO2D_DECK_NONE};
    switch (order->kind)
    {
    case REDDO2D_AUDIO_PLAY:
        (void)audio.played(&cfg);
        break;
    case REDDO2D_AUDIO_KEEP:
        (void)audio.kept(&cfg);
        break;
    case REDDO2D_AUDIO_RESUME:
        (void)audio.resumed(&cfg);
        break;
    default:
        cfg.stops = (order->kind == REDDO2D_AUDIO_STOP) ? 1u : 0u;
        cfg.gain = (cfg.stops != 0u) ? 0 : cfg.gain;
        (void)audio.changed(&cfg);
        break;
    }
}

void runner_sounds_put(Reddo2dRunner *runner, int quiet)
{
    const unsigned int count = (runner->device.open != 0u) ? runner->world.sounds_played : 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const Reddo2dSoundOrder *const order = &runner->world.sound_played[at];
        if (!quiet || (order->deck != REDDO2D_DECK_NONE))
        {
            sound_put(runner, order);
        }
    }
}

void runner_sounds_stopped(Reddo2dRunner *runner)
{
    for (unsigned int deck = 0u; (runner->device.open != 0u) && (deck < REDDO2D_DECKS); deck += 1u)
    {
        (void)EMBED_CALL(audio.changed, AudioCfg, .mixer = &runner->mixer, .deck = deck, .stops = 1u);
    }
}
