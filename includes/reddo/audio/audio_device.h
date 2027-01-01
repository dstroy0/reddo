// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// audio_device.h: the device of the system that plays a mixer, or the frames of another source. The device opens the
// output of the system at AUDIO_RATE in AUDIO_CHANNELS of 16 bits, or of 32 bits for a source on Linux. Each time the
// output asks for frames, a thread of the device makes them and gives them to it. The close stops that thread and waits
// for its end
//
// Each system has a body of its own. Windows has WASAPI (windows_audio.c), and macOS has CoreAudio (macos_audio.c).
// Linux has its sound server or the PCM devices of ALSA (linux_audio.c).
//
// The open on Windows and on Linux pushes the device as a job to a worker (base/job_ring/job_workers.h), and the
// worker opens the output. The worker is the thread of the device until the close. The open on macOS starts an output
// unit, and CoreAudio calls the unit on a thread of its own. A system with no body takes the defaults of
// audio_device.c, and these open no device. A game with no device plays with no sound
#ifndef AUDIO_DEVICE_H
#define AUDIO_DEVICE_H
#include "audio.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "embed_atomic.h"
#include "platform/platform.h"

typedef struct AudioDeviceCfg AudioDeviceCfg;

// The bits of a sample of the mixer, and those of a source whose output takes them. A wide sample has its full level at
// the top of its 32 bits
#define AUDIO_BITS 16u
#define AUDIO_WIDE_BITS 32u

// A source of a device: `count` frames of AUDIO_CHANNELS into `out`, with samples of `bits` bits, AUDIO_BITS or
// AUDIO_WIDE_BITS. The thread of the device calls it, and the output has less than its buffer until
// the answer
typedef void (*AudioSource)(void *context, void *out, unsigned int count, unsigned int bits);

// The outputs of a list at most, and the bytes of the id and of the name of one, each with its terminator
#define AUDIO_OUTPUTS 16u
#define AUDIO_OUTPUT_BYTES 128u

// the devices that play at one time at most, where a worker plays each
#define AUDIO_DEVICES 4u

// An output of the system: the id that the system knows it by, and the name that it shows
typedef struct
{
    char id[AUDIO_OUTPUT_BYTES];
    char name[AUDIO_OUTPUT_BYTES];
} AudioOutput;

// The device: the mixer that it plays, or a source with its context, which goes ahead of the mixer. `run` is the
// work of the body, `place` and `ticket` are its worker and its job there, and `stopped` is the word that ends it.
// `output` is the output unit of macOS from the open to the close, and EMBED_NULL on the other systems.
//
// `open` is 1 from an open that
// succeeds to the close. `playing` is 1 while the output of the system plays. `given` counts the frames that the device
// gave to the output, and the count wraps at 32 bits. An open sets both to 0.
//
// `id` is the id of the output that the open names, empty for the default one. `frames` is the wish of the open for the
// buffer of the output. `bits` is the bits of a sample that the output takes.
//
// `empty` counts the times that the output had no frame to play, where the system tells of them
typedef struct
{
    AudioMixer *mixer;
    AudioSource source;
    void *context;
    void (*run)(void *device);
    embed_u32 place;
    embed_u32 ticket;
    embed_atomic_u32 stopped;
    embed_atomic_u32 playing;
    embed_atomic_u32 given;
    embed_atomic_u32 empty;
    void *output;
    unsigned int open;
    unsigned int frames;
    unsigned int bits;
    char id[AUDIO_OUTPUT_BYTES];
} AudioDevice;

// The device `device` opened on the mixer `mixer`, or on the source `source` with `context`. The output is that of the
// id `id`. The default one opens for EMBED_NULL, for an empty id, or where the system has the id no more. The answer is
// AUDIO_READ, or AUDIO_NO_DEVICE where the system has no body, starts no thread, or gives no output unit. A thread that
// the system then gives no output ends, and the game has no sound.
//
// `frames` is a wish for the frames of the buffer, and 0 leaves them to the system. A small buffer answers a key
// sooner, and a system can give a larger one
unsigned int audio_device_opened(const AudioDeviceCfg *args);
// The device `device` closed: its thread stops, and the call waits for its end. A device that is not open changes
// nothing. After the close, the caller can give back the cells of the sounds
void audio_device_closed(const AudioDeviceCfg *args);
// The outputs of the system, AUDIO_OUTPUTS at most, into `outputs_out`. The answer is their count, and 0 for a system
// with no body
unsigned int audio_device_listed(const AudioDeviceCfg *args);
// This program put ahead of the other programs of the system. The answer is 1, or 0 where the system does not let it.
//
// All threads of the program have one level then, as the job rings need it. On Linux the call raises each thread that
// is there, and a later one takes the level of the thread that starts it. Thus no other thread starts one during the
// call
unsigned int audio_device_raised(void);

struct AudioDeviceCfg
{
    AudioDevice *device;
    AudioMixer *mixer;
    AudioSource source;
    void *context;
    const char *id;
    unsigned int frames;
    AudioOutput *outputs_out;
};

// what the device of the call plays, and the id of its output, empty for the default one, put into the device
EMBED_INLINE void audio_device_named(const AudioDeviceCfg *args)
{
    args->device->mixer = args->mixer;
    args->device->source = args->source;
    args->device->context = args->context;
    args->device->frames = args->frames;
    args->device->bits = AUDIO_BITS;
    (void)EMBED_ATOMIC_EXCHANGE_32(&args->device->empty, 0u);
    args->device->id[0] = '\0';
    if (args->id != EMBED_NULL)
    {
        (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = args->device->id, .src = args->id,
                         .cap = AUDIO_OUTPUT_BYTES);
    }
}

// The open of a body that plays on a worker: the worker runs `run` with the device until the close. AUDIO_DEVICES of
// them play at one time. The answer is that of audio_device_opened (audio_device.c)
unsigned int audio_device_pushed(const AudioDeviceCfg *args, void (*run)(void *device));
// the close of that body, which waits for the end of `run` (audio_device.c)
void audio_device_waited(const AudioDeviceCfg *args);

// the next `count` frames of what `device` plays into `out`
EMBED_INLINE void audio_device_mixed(const AudioDevice *device, void *out, unsigned int count)
{
    if (device->source != EMBED_NULL)
    {
        device->source(device->context, out, count, device->bits);
        return;
    }
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = device->mixer, .out = (embed_i16 *)out, .count = count);
}

typedef struct
{
    unsigned int (*opened)(const AudioDeviceCfg *args);
    void (*closed)(const AudioDeviceCfg *args);
    unsigned int (*listed)(const AudioDeviceCfg *args);
    unsigned int (*raised)(void);
} AudioDeviceNs;
EMBED_TABLE_LAYOUT(AudioDeviceNs, opened, closed, listed, raised);
EMBED_TABLE_STORAGE AudioDeviceNs audio_device EMBED_UNUSED = {
    .opened = audio_device_opened,
    .closed = audio_device_closed,
    .listed = audio_device_listed,
    .raised = audio_device_raised,
};

#endif
