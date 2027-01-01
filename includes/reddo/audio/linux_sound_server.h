// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// linux_sound_server.h: the sound server of a Linux desktop, for the device of Linux (linux_audio.c). A server holds
// the outputs of the system, and the programs play through it. PulseAudio and PipeWire both take the same messages on a
// socket of the user, and no library stands between (linux_sound_server.c)
#ifndef LINUX_SOUND_SERVER_H
#define LINUX_SOUND_SERVER_H
#include "audio_device.h"

// A stream on a server: its socket, the channel that its frames go to, and the bytes that the server waits for. `empty`
// counts the times that the server had no frame of the stream to play. A wait
// on the socket ends where the word `stopped` is not 0
typedef struct
{
    int socket;
    embed_u32 channel;
    embed_u32 wanted;
    embed_u32 empty;
    const embed_atomic_u32 *stopped;
} SoundServer;

// A stream of `bits` bits in AUDIO_CHANNELS at AUDIO_RATE opened on the server, AUDIO_BITS or AUDIO_WIDE_BITS, with a
// buffer of `frames` frames. It plays on the output of the id `id`. An empty id is the default output, and so is one
// that the server does not have. The answer is 0 where no server takes it
int sound_server_opened(SoundServer *server, const char *id, embed_u32 frames, embed_u32 bits,
                        const embed_atomic_u32 *stopped);
// The wait for the next message of the server, whose request goes onto `wanted`. The answer is 0 where the stream ended
int sound_server_waited(SoundServer *server);
// the `bytes` bytes of frames at `frames` to the server. The answer is 0 where it does not take them
int sound_server_written(SoundServer *server, const void *frames, embed_u32 bytes);
void sound_server_closed(SoundServer *server);
// The outputs of the server into `outputs`, AUDIO_OUTPUTS at most. The answer is their count, 0 with no server
unsigned int sound_server_listed(AudioOutput *outputs);
// the name of this program into `out` of AUDIO_OUTPUT_BYTES bytes, as the kernel has it
void sound_program_named(char *out);

#endif
