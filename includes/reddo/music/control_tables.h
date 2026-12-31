// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// control_tables.h: how the controls of a tone move its sound, from measurements on an SC-55 (synth_voice.c). A control
// moves the place in its table, and thus the same change is long for a slow tone and short for a fast one
#ifndef REDDO_CONTROL_TABLES_H
#define REDDO_CONTROL_TABLES_H
#include "embed_types.h"

#define CONTROL_TIMES 128u
// no change of the release goes past this place, near 29 s
#define CONTROL_RELEASE_TOP 58u
#define CONTROL_GLIDES 15u
#define CONTROL_DELAYS 9u
#define CONTROL_OPENS 25u
#define CONTROL_DAMPINGS 16u

// The time of each step of the attack, and of the decay and the release, in ms. The steps from 48 and from 51 on go on
// at the ratio of those before them
static const embed_u32 s_attacks[CONTROL_TIMES] = {
    0u,       10u,      26u,      48u,      60u,      86u,      108u,     134u,     160u,     194u,     220u,
    244u,     282u,     324u,     368u,     402u,     454u,     506u,     556u,     616u,     682u,     750u,
    830u,     906u,     998u,     1090u,    1192u,    1308u,    1424u,    1554u,    1688u,    1844u,    1998u,
    2170u,    2354u,    2536u,    2778u,    3026u,    3278u,    3548u,    3858u,    4164u,    4528u,    4908u,
    5306u,    5708u,    6170u,    6720u,    7273u,    7872u,    8520u,    9221u,    9980u,    10801u,   11690u,
    12652u,   13693u,   14820u,   16040u,   17360u,   18789u,   20335u,   22009u,   23820u,   25780u,   27902u,
    30198u,   32683u,   35373u,   38284u,   41435u,   44845u,   48536u,   52531u,   56854u,   61533u,   66597u,
    72078u,   78010u,   84430u,   91379u,   98899u,   107038u,  115847u,  125381u,  135700u,  146868u,  158955u,
    172037u,  186196u,  201520u,  218105u,  236055u,  255482u,  276508u,  299265u,  323895u,  350552u,  379402u,
    410627u,  444422u,  480998u,  520584u,  563428u,  609798u,  659984u,  714301u,  773088u,  836713u,  905574u,
    980103u,  1060765u, 1148066u, 1242552u, 1344814u, 1455492u, 1575279u, 1704924u, 1845239u, 1997102u, 2161463u,
    2339351u, 2531880u, 2740254u, 2965777u, 3209860u, 3474031u, 3759944u};
static const embed_u32 s_releases[CONTROL_TIMES] = {
    0u,       44u,      66u,      90u,      122u,     162u,     190u,     222u,     274u,     316u,     368u,
    404u,     470u,     526u,     592u,     658u,     726u,     810u,     898u,     984u,     1080u,    1202u,
    1318u,    1432u,    1576u,    1724u,    1882u,    2048u,    2242u,    2428u,    2654u,    2878u,    3138u,
    3398u,    3694u,    4012u,    4358u,    4712u,    5120u,    5548u,    6018u,    6510u,    7040u,    7648u,
    8298u,    8948u,    9728u,    10514u,   11434u,   12322u,   13358u,   14457u,   15647u,   16935u,   18329u,
    19837u,   21470u,   23237u,   25149u,   27219u,   29459u,   31883u,   34507u,   37347u,   40421u,   43748u,
    47348u,   51245u,   55462u,   60027u,   64967u,   70314u,   76101u,   82364u,   89143u,   96479u,   104419u,
    113013u,  122314u,  132380u,  143275u,  155067u,  167829u,  181641u,  196590u,  212769u,  230280u,  249232u,
    269744u,  291944u,  315971u,  341975u,  370120u,  400581u,  433549u,  469230u,  507848u,  549644u,  594880u,
    643839u,  696827u,  754176u,  816245u,  883422u,  956128u,  1034817u, 1119982u, 1212157u, 1311918u, 1419889u,
    1536746u, 1663220u, 1800103u, 1948251u, 2108592u, 2282129u, 2469948u, 2673225u, 2893231u, 3131344u, 3389054u,
    3667973u, 3969847u, 4296565u, 4650172u, 5032881u, 5447087u, 5895382u};

// The time of an octave of the glide in ms, for the portamento times 0, 8, 16 and so on up to 112
static const embed_u16 s_glides[CONTROL_GLIDES] = {0u,   40u,  80u,   121u,  161u,  242u,  323u, 485u,
                                                   649u, 971u, 1298u, 1960u, 2599u, 4006u, 6008u};

// the wait of the vibrato in ms, for the changes 0, 6, 13, 19, 25, 32, 38, 44 and 50 of its delay
static const embed_u8 s_delay_steps[CONTROL_DELAYS] = {0u, 6u, 13u, 19u, 25u, 32u, 38u, 44u, 50u};
static const embed_u16 s_delays[CONTROL_DELAYS] = {0u, 80u, 165u, 310u, 500u, 720u, 930u, 1250u, 1750u};

// the cutoff of a tone with an open filter, in cents above 16 Hz, for each step that the cutoff goes down
static const embed_u16 s_opens[CONTROL_OPENS] = {12600u, 11473u, 9772u, 9622u, 9472u, 9223u, 8973u, 8873u, 8773u,
                                                 8673u,  8573u,  8473u, 8373u, 8256u, 8139u, 8022u, 7906u, 7789u,
                                                 7672u,  7556u,  7439u, 7322u, 7206u, 7089u, 6973u};

// the damping of the filter in 1/1024, for the resonances 32, 36, 40 and so on up to 92
static const embed_u16 s_dampings[CONTROL_DAMPINGS] = {2276u, 2048u, 2048u, 1829u, 1625u, 1296u, 1151u, 1024u,
                                                       914u,  813u,  726u,  575u,  457u,  323u,  203u,  131u};

#endif
