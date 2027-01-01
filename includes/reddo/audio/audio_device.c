// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// audio_device.c: the weak defaults of the device (audio_device.h), for a system with no body. The open opens no
// device, the close changes nothing, the list of the outputs is empty, and the program stays at its level. The body of
// a system defines the names, and the linker takes its definitions in place of these.
//
// It also has the workers that play the devices of Linux and of Windows. A device keeps its worker until its close, and
// thus each place has a ring of its own. On one ring, a device that plays on would hold up each later lap
#include "audio_device.h"
#include "embed_compiler_directives.h"

#if defined(__linux__) || defined(_WIN32)
#include "base/job_ring/job_ring.h"
#include "base/job_ring/job_workers.h"

// the places of the ring of one worker, as a power of two
#define DEVICE_JOBS_SHIFT 1u

static int device_ran(void *job)
{
    AudioDevice *const device = (AudioDevice *)job;
    device->run(device);
    return 1;
}

#define DEVICE_WORKERS(at_) JOB_WORKERS_INIT(device_ran, s_slots[at_], DEVICE_JOBS_SHIFT)
static EmbedTicketRingSlot s_slots[AUDIO_DEVICES][1u << DEVICE_JOBS_SHIFT];
static JobWorkers s_workers[AUDIO_DEVICES] = {DEVICE_WORKERS(0), DEVICE_WORKERS(1), DEVICE_WORKERS(2),
                                              DEVICE_WORKERS(3)};
// 1 for each place whose worker has a device
static embed_atomic_u32 s_taken[AUDIO_DEVICES];

unsigned int audio_device_pushed(const AudioDeviceCfg *args, void (*run)(void *device))
{
    AudioDevice *const device = args->device;
    audio_device_named(args);
    device->output = EMBED_NULL;
    device->run = run;
    device->open = 0u;
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->stopped, 0u);
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->given, 0u);
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->playing, 0u);
    for (embed_u32 at = 0u; (at < AUDIO_DEVICES) && (device->open == 0u); at += 1u)
    {
        if (EMBED_ATOMIC_EXCHANGE_32(&s_taken[at], 1u) != 0u)
        {
            continue;
        }
        if (job_workers_started(&s_workers[at], 1u) == 0u)
        {
            (void)EMBED_ATOMIC_EXCHANGE_32(&s_taken[at], 0u);
            continue;
        }
        device->place = at;
        device->open = 1u;
        device->ticket = job_workers_push(&s_workers[at], device);
    }
    return (device->open != 0u) ? AUDIO_READ : AUDIO_NO_DEVICE;
}

void audio_device_waited(const AudioDeviceCfg *args)
{
    AudioDevice *const device = args->device;
    if (device->open == 0u)
    {
        return;
    }
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->stopped, 1u);
    job_workers_waited(&s_workers[device->place], device->ticket);
    device->open = 0u;
    (void)EMBED_ATOMIC_EXCHANGE_32(&s_taken[device->place], 0u);
}
#endif

EMBED_WEAK_DEFAULT(audio_device_opened)
EMBED_WEAK unsigned int EMBED_WEAK_NAME(audio_device_opened)(const AudioDeviceCfg *args)
{
    audio_device_named(args);
    args->device->output = EMBED_NULL;
    args->device->open = 0u;
    return AUDIO_NO_DEVICE;
}

EMBED_WEAK_DEFAULT(audio_device_closed)
EMBED_WEAK void EMBED_WEAK_NAME(audio_device_closed)(const AudioDeviceCfg *args)
{
    args->device->open = 0u;
}

EMBED_WEAK_DEFAULT(audio_device_listed)
EMBED_WEAK unsigned int EMBED_WEAK_NAME(audio_device_listed)(const AudioDeviceCfg *args)
{
    (void)args;
    return 0u;
}

EMBED_WEAK_DEFAULT(audio_device_raised)
EMBED_WEAK unsigned int EMBED_WEAK_NAME(audio_device_raised)(void)
{
    return 0u;
}
