// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// linux_audio.c: the device of Linux (audio_device.h). A desktop has a sound server, which holds the outputs, and the
// device plays through it (linux_sound_server.c). With no server, it plays on the PCM devices of ALSA in the kernel,
// with no library. The id of an output is its name in the server, or the path of a device of the kernel.
//
// With no id, the kernel gives the first device for output, /dev/snd/pcmC0D0p, or that of the next card where one
// refuses. The parameters ask for PCM of 16 bits in two channels at AUDIO_RATE, interleaved, with a buffer of 50 ms at
// most. The kernel picks the rest.
//
// The thread makes LINUX_AUDIO_PERIOD frames at a time and writes them. Each write waits for room. A write that comes
// after the buffer ran out prepares the device again and goes on. Where no output opens, the game goes on with no sound
#if defined(__linux__)
#include "audio_device.h"
#include "linux_sound_server.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/posix/linux/linux_kernel.h"
#include "platform/posix/posix_kernel.h"
#include "text/text.h"

// the policy of the kernel whose threads take turns at one level, and the level of a program that goes ahead
#define LINUX_AUDIO_TURNS 2L
#define LINUX_AUDIO_LEVEL 10
// the folder with an entry for each thread of this program, named by its id
#define LINUX_AUDIO_THREADS "/proc/self/task"
// The cards that the open tries, and the frames of one write, 10 ms. Then the longest buffer of the output, in
// microseconds
#define LINUX_AUDIO_CARDS 8u
#define LINUX_AUDIO_PERIOD 480u
#define LINUX_AUDIO_BUFFER_MOST_US 50000u
// the frames of the buffer in a server, which are of the same time
#define LINUX_AUDIO_BUFFER_FRAMES ((LINUX_AUDIO_BUFFER_MOST_US / 1000u) * (AUDIO_RATE / 1000u))

// The path of the output of card 0, and the place of the digit of its card
#define LINUX_AUDIO_PATH "/dev/snd/pcmC0D0p"
#define LINUX_AUDIO_PATH_CARD 13u
// the path of the control of card 0, and the place of the digit of its card
#define LINUX_AUDIO_CONTROL "/dev/snd/controlC0"
#define LINUX_AUDIO_CONTROL_CARD 17u

// The parameters of a PCM device, as asound.h of Linux lays them out. Each mask holds 256 bits. The masks are the
// access, the format and the subformat, and five more are kept for the kernel. The intervals run from the bits of a
// sample to the time of a tick, and nine more are kept for the kernel
#define LINUX_AUDIO_MASK_WORDS 8u
#define LINUX_AUDIO_MASKS 3u
#define LINUX_AUDIO_MASKS_KEPT 5u
#define LINUX_AUDIO_INTERVALS 12u
#define LINUX_AUDIO_INTERVALS_KEPT 9u
#define LINUX_AUDIO_ACCESS 0u
#define LINUX_AUDIO_FORMAT 1u
#define LINUX_AUDIO_SUBFORMAT 2u
#define LINUX_AUDIO_CHANNELS 2u
#define LINUX_AUDIO_RATE 3u
#define LINUX_AUDIO_BUFFER_TIME 8u
// the interleaved access to read and to write, the format of 16 bits with the low byte first, and the plain subformat
#define LINUX_AUDIO_INTERLEAVED 3u
#define LINUX_AUDIO_S16_LE 2u
#define LINUX_AUDIO_S32_LE 10u
#define LINUX_AUDIO_SUBFORMAT_STANDARD 0u
// the bit of an interval that holds it to whole numbers
#define LINUX_AUDIO_INTEGER 4u

// A mask of the parameters: a bit for each value that the device takes
typedef struct
{
    unsigned int bits[LINUX_AUDIO_MASK_WORDS];
} LinuxAudioMask;

// An interval of the parameters: its least and its most, then its bits. The open ends are bits 0 and 1, the whole
// numbers bit 2, and an empty interval bit 3
typedef struct
{
    unsigned int least;
    unsigned int most;
    unsigned int bits;
} LinuxAudioInterval;

// The parameters of the hardware: the masks and the intervals, then the masks that the caller asks for. The kernel
// fills the rest
typedef struct
{
    unsigned int flags;
    LinuxAudioMask masks[LINUX_AUDIO_MASKS];
    LinuxAudioMask masks_kept[LINUX_AUDIO_MASKS_KEPT];
    LinuxAudioInterval intervals[LINUX_AUDIO_INTERVALS];
    LinuxAudioInterval intervals_kept[LINUX_AUDIO_INTERVALS_KEPT];
    unsigned int asked;
    unsigned int changed;
    unsigned int info;
    unsigned int bits_used;
    unsigned int rate_numerator;
    unsigned int rate_denominator;
    unsigned long fifo_frames;
    unsigned char kept[64];
} LinuxAudioParams;

// A write of frames: the frames written, which the kernel gives back, the frames and their count
typedef struct
{
    long written;
    const void *frames;
    unsigned long count;
} LinuxAudioTransfer;

// What the control of a card tells of the card, as asound.h lays it out: its number, then its texts
typedef struct
{
    int card;
    int filled;
    char id[16];
    char driver[16];
    char name[32];
    char long_name[80];
    char kept[16];
    char mixer[80];
    char components[128];
} LinuxAudioCard;

// What it tells of a PCM device: the device and the stream that the caller asks for, and its card. Then its texts, its
// class, and the counts of its subdevices
typedef struct
{
    unsigned int device;
    unsigned int subdevice;
    int stream;
    int card;
    char id[64];
    char name[80];
    char subname[32];
    int class;
    int subclass;
    unsigned int subdevices;
    unsigned int subdevices_free;
    char sync[16];
    char kept[64];
} LinuxAudioInfo;

_Static_assert((EMBED_SIZEOF(LinuxAudioCard) == 376u) && (EMBED_SIZEOF(LinuxAudioInfo) == 288u),
               "the texts of a card and of a device lay out as asound.h lays them out");
_Static_assert(EMBED_SIZEOF(LinuxAudioInterval) == 12u, "an interval of asound.h is two bounds and a word of bits");
_Static_assert((EMBED_SIZEOF(long) != 8u) || (EMBED_OFFSETOF(LinuxAudioParams, fifo_frames) == 536u),
               "the parameters lay out as asound.h lays them out on a 64-bit system");

// The ioctls of a PCM device, as asound.h makes them. Each has a direction, type 'A', a number and the bytes of its
// argument. The direction is 1 for a write, 2 for a read, and 3 for both
#define LINUX_AUDIO_IOCTL(direction_, number_, size_)                                                                  \
    (((unsigned long)(direction_) << 30u) | ((unsigned long)(size_) << 16u) | ((unsigned long)'A' << 8u) |             \
     (unsigned long)(number_))
#define LINUX_AUDIO_HW_PARAMS LINUX_AUDIO_IOCTL(3u, 0x11u, EMBED_SIZEOF(LinuxAudioParams))
#define LINUX_AUDIO_PREPARE LINUX_AUDIO_IOCTL(0u, 0x40u, 0u)
#define LINUX_AUDIO_WRITE LINUX_AUDIO_IOCTL(1u, 0x50u, EMBED_SIZEOF(LinuxAudioTransfer))
// the ioctls of the control of a card have the type 'U'
#define LINUX_AUDIO_CONTROL_IOCTL(direction_, number_, size_)                                                          \
    (((unsigned long)(direction_) << 30u) | ((unsigned long)(size_) << 16u) | ((unsigned long)'U' << 8u) |             \
     (unsigned long)(number_))
#define LINUX_AUDIO_CARD_INFO LINUX_AUDIO_CONTROL_IOCTL(2u, 0x01u, EMBED_SIZEOF(LinuxAudioCard))
#define LINUX_AUDIO_NEXT_DEVICE LINUX_AUDIO_CONTROL_IOCTL(2u, 0x30u, EMBED_SIZEOF(int))
#define LINUX_AUDIO_DEVICE_INFO LINUX_AUDIO_CONTROL_IOCTL(3u, 0x31u, EMBED_SIZEOF(LinuxAudioInfo))

// The parameters `params` set to take any value, then kept to samples of `bits` bits and a short buffer
static void linux_audio_asked(LinuxAudioParams *params, unsigned int bits)
{
    *params = (LinuxAudioParams){0};
    EMBED_CALL(memor.set, MemoriaCfg, .dst = params->masks, .val = 0xffu, .bytes = EMBED_SIZEOF(params->masks));
    for (unsigned int interval = 0u; interval < LINUX_AUDIO_INTERVALS; interval += 1u)
    {
        params->intervals[interval] = (LinuxAudioInterval){0u, 0xffffffffu, 0u};
    }
    params->masks[LINUX_AUDIO_ACCESS] = (LinuxAudioMask){{1u << LINUX_AUDIO_INTERLEAVED}};
    params->masks[LINUX_AUDIO_FORMAT] =
        (LinuxAudioMask){{1u << ((bits == AUDIO_WIDE_BITS) ? LINUX_AUDIO_S32_LE : LINUX_AUDIO_S16_LE)}};
    params->masks[LINUX_AUDIO_SUBFORMAT] = (LinuxAudioMask){{1u << LINUX_AUDIO_SUBFORMAT_STANDARD}};
    params->intervals[LINUX_AUDIO_CHANNELS] = (LinuxAudioInterval){AUDIO_CHANNELS, AUDIO_CHANNELS, LINUX_AUDIO_INTEGER};
    params->intervals[LINUX_AUDIO_RATE] = (LinuxAudioInterval){AUDIO_RATE, AUDIO_RATE, LINUX_AUDIO_INTEGER};
    params->intervals[LINUX_AUDIO_BUFFER_TIME] = (LinuxAudioInterval){0u, LINUX_AUDIO_BUFFER_MOST_US, 0u};
    params->asked = 0xffffffffu;
}

// The output at `path` opened and prepared for samples of `bits` bits. One that refuses wide samples gets those of
// AUDIO_BITS, and then `bits` has them. The answer is its descriptor, or -1 where it refuses the parameters
static int linux_audio_prepared(const char *path, unsigned int *bits)
{
    const int descriptor = kernel_open(path, KERNEL_O_RDWR | KERNEL_O_CLOEXEC, 0);
    if (descriptor < 0)
    {
        return -1;
    }
    LinuxAudioParams params;
    linux_audio_asked(&params, *bits);
    int taken = kernel_ioctl(descriptor, LINUX_AUDIO_HW_PARAMS, &params) == 0;
    unsigned int own = *bits;
    if (!taken && (own != AUDIO_BITS))
    {
        // the kernel narrows the parameters that it refuses, and thus the second try starts from new ones
        own = AUDIO_BITS;
        linux_audio_asked(&params, own);
        taken = kernel_ioctl(descriptor, LINUX_AUDIO_HW_PARAMS, &params) == 0;
    }
    if (taken && (kernel_ioctl(descriptor, LINUX_AUDIO_PREPARE, EMBED_NULL) == 0))
    {
        *bits = own;
        return descriptor;
    }
    (void)kernel_close(descriptor);
    return -1;
}

// The first output of the cards that takes the parameters, opened and prepared as in linux_audio_prepared. The answer
// is its descriptor, or -1 where no card takes them
static int linux_audio_opened(unsigned int *bits)
{
    char path[] = LINUX_AUDIO_PATH;
    for (unsigned int card = 0u; card < LINUX_AUDIO_CARDS; card += 1u)
    {
        // a card below LINUX_AUDIO_CARDS is one decimal digit
        path[LINUX_AUDIO_PATH_CARD] = (char)('0' + card);
        const int descriptor = linux_audio_prepared(path, bits);
        if (descriptor >= 0)
        {
            return descriptor;
        }
    }
    return -1;
}

// The `count` frames at `frames`, each of `frame` bytes, written to the output `descriptor`. Each write waits for room.
// A write after the buffer ran out prepares the output again. The answer is the frames written, or -1 where the output
// fails
static long linux_audio_written(int descriptor, const embed_u8 *frames, unsigned long count, embed_u32 frame)
{
    unsigned long done = 0u;
    while (done < count)
    {
        LinuxAudioTransfer transfer = {0, frames + (done * frame), count - done};
        if (kernel_ioctl(descriptor, LINUX_AUDIO_WRITE, &transfer) == 0)
        {
            // the kernel writes no more frames than the count, which a period bounds
            done += (unsigned long)transfer.written;
            continue;
        }
        const int error = kernel_error_last();
        const int again = (error == KERNEL_EINTR) || (error == KERNEL_EAGAIN);
        if (!again && ((error != KERNEL_EPIPE) || (kernel_ioctl(descriptor, LINUX_AUDIO_PREPARE, EMBED_NULL) != 0)))
        {
            return -1;
        }
    }
    // the frames of one write are LINUX_AUDIO_PERIOD at most
    return (long)done;
}

// The frames that the stream `server` asks for, period after period, up to the word of `device` or the end of the
// stream
static void linux_audio_served(AudioDevice *device, SoundServer *server)
{
    // the widest samples, which are words
    embed_u32 frames[LINUX_AUDIO_PERIOD * AUDIO_CHANNELS];
    const embed_u32 frame = AUDIO_CHANNELS * device->bits / 8u;
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->playing, 1u);
    int going = 1;
    while (going && (EMBED_ATOMIC_LOAD(&device->stopped) == 0u))
    {
        const embed_u32 wanted = server->wanted / frame;
        const embed_u32 count = (wanted < LINUX_AUDIO_PERIOD) ? wanted : LINUX_AUDIO_PERIOD;
        if (count == 0u)
        {
            const embed_u32 empty = server->empty;
            going = sound_server_waited(server);
            (void)EMBED_ATOMIC_ADD_32(&device->empty, server->empty - empty);
            continue;
        }
        audio_device_mixed(device, frames, count);
        going = sound_server_written(server, frames, count * frame);
        (void)EMBED_ATOMIC_ADD_32(&device->given, going ? count : 0u);
    }
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->playing, 0u);
    sound_server_closed(server);
}

// The thread of the device: the output opened, then fed from the mixer or the source. The word or a write that fails
// stops it. An id that is a path is a device of the kernel, and each other one is an output of the server
static void linux_audio_run(void *context)
{
    AudioDevice *const device = (AudioDevice *)context;
    const int path = device->id[0] == '/';
    device->bits = (device->source != EMBED_NULL) ? AUDIO_WIDE_BITS : AUDIO_BITS;
    int descriptor = path ? linux_audio_prepared(device->id, &device->bits) : -1;
    SoundServer server;
    const unsigned int room = (device->frames != 0u) ? device->frames : LINUX_AUDIO_BUFFER_FRAMES;
    if ((descriptor < 0) && sound_server_opened(&server, path ? "" : device->id, room, device->bits, &device->stopped))
    {
        linux_audio_served(device, &server);
        return;
    }
    // A stop ends the talk with the server too, and that is no reason for a card. The server has the card for some
    // seconds after its last sound, and the open would wait for it
    const int stopped = EMBED_ATOMIC_LOAD(&device->stopped) != 0u;
    descriptor = ((descriptor < 0) && !stopped) ? linux_audio_opened(&device->bits) : descriptor;
    if (descriptor < 0)
    {
        return;
    }
    embed_u32 frames[LINUX_AUDIO_PERIOD * AUDIO_CHANNELS];
    const embed_u32 frame = AUDIO_CHANNELS * device->bits / 8u;
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->playing, 1u);
    long written = 0;
    while ((written >= 0) && (EMBED_ATOMIC_LOAD(&device->stopped) == 0u))
    {
        audio_device_mixed(device, frames, LINUX_AUDIO_PERIOD);
        written = linux_audio_written(descriptor, (const embed_u8 *)frames, LINUX_AUDIO_PERIOD, frame);
        // the frames of one write are LINUX_AUDIO_PERIOD at most
        (void)EMBED_ATOMIC_ADD_32(&device->given, (written > 0) ? (unsigned int)written : 0u);
    }
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->playing, 0u);
    (void)kernel_close(descriptor);
}

unsigned int audio_device_opened(const AudioDeviceCfg *args)
{
    AudioDevice *const device = args->device;
    audio_device_named(args);
    device->output = EMBED_NULL;
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->stopped, 0u);
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->given, 0u);
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->playing, 0u);
    device->open = platform_worker_started(&device->worker, linux_audio_run, device) ? 1u : 0u;
    return (device->open != 0u) ? AUDIO_READ : AUDIO_NO_DEVICE;
}

// The outputs of the card `card` after the first `count` of `outputs`. The control `control` of the card tells them.
// The name of an output is that of its card, then that of the device. The answer is the new count
static unsigned int linux_audio_card_listed(int control, unsigned int card, AudioOutput *outputs, unsigned int count)
{
    LinuxAudioCard told = {0};
    int device = -1;
    unsigned int listed = count;
    if (kernel_ioctl(control, LINUX_AUDIO_CARD_INFO, &told) != 0)
    {
        return count;
    }
    while ((listed < AUDIO_OUTPUTS) && (kernel_ioctl(control, LINUX_AUDIO_NEXT_DEVICE, &device) == 0) && (device >= 0))
    {
        // a device from the kernel is not negative here
        LinuxAudioInfo info = {.device = (unsigned int)device};
        if (kernel_ioctl(control, LINUX_AUDIO_DEVICE_INFO, &info) != 0)
        {
            // the device records, and has no output
            continue;
        }
        VerbaLinea id = mmgr_line_over(outputs[listed].id, AUDIO_OUTPUT_BYTES);
        mmgr_line_put(&id, "/dev/snd/pcmC");
        mmgr_line_decimal(&id, card, 1u);
        mmgr_line_ch(&id, 'D');
        mmgr_line_decimal(&id, info.device, 1u);
        mmgr_line_ch(&id, 'p');
        // each text ends inside its bytes, and the two names fit an output
        told.name[EMBED_SIZEOF(told.name) - 1u] = '\0';
        info.name[EMBED_SIZEOF(info.name) - 1u] = '\0';
        VerbaLinea name = mmgr_line_over(outputs[listed].name, AUDIO_OUTPUT_BYTES);
        mmgr_line_put(&name, told.name);
        mmgr_line_put(&name, ", ");
        mmgr_line_put(&name, info.name);
        const int whole = (mmgr_line_finish(&id) != 0u) && (mmgr_line_finish(&name) != 0u);
        listed += whole ? 1u : 0u;
    }
    return listed;
}

unsigned int audio_device_listed(const AudioDeviceCfg *args)
{
    // the outputs of a server are those of the kernel too, and a program plays through the server
    unsigned int count = sound_server_listed(args->outputs_out);
    if (count != 0u)
    {
        return count;
    }
    char path[] = LINUX_AUDIO_CONTROL;
    for (unsigned int card = 0u; card < LINUX_AUDIO_CARDS; card += 1u)
    {
        // a card below LINUX_AUDIO_CARDS is one decimal digit
        path[LINUX_AUDIO_CONTROL_CARD] = (char)('0' + card);
        const int control = kernel_open(path, KERNEL_O_RDONLY | KERNEL_O_CLOEXEC, 0);
        if (control >= 0)
        {
            count = linux_audio_card_listed(control, card, args->outputs_out, count);
            (void)kernel_close(control);
        }
    }
    return count;
}

// A nice value is a share of the processors, and a busy program still keeps a thread of ours from its turn. A
// real-time thread goes ahead of each thread with a nice value. Threads of one level take turns, and thus no thread
// that waits on a ring keeps the one that it waits for from its turn. The level is a low one, as PipeWire asks for 88,
// and a sound server has to go ahead of its clients
static int linux_audio_raised(long thread)
{
    const int level = LINUX_AUDIO_LEVEL;
    // Explicit cast gives the kernel the address of its parameters
    return linux_call3(LINUX_CALL_SCHED_SETSCHEDULER, thread, LINUX_AUDIO_TURNS, (long)&level) == 0L;
}

// the thread of the entry `name` raised. One that ended since has no level to raise
static void linux_audio_thread(void *context, const char *name, int folder)
{
    (void)context;
    (void)folder;
    unsigned long long end = 0ULL;
    const unsigned long long thread =
        EMBED_CALL(text_at_size.number, TextAtSizeCfg, .text = name, .at = 0ULL,

                   .size = cellul.len(&(CatenaFinitaCfg){.src = name, .cap = NAME_MAX_LEN}), .end = &end);
    if (end != 0ULL)
    {
        // an id of a thread is an int in the kernel
        (void)linux_audio_raised((long)thread);
    }
}

unsigned int audio_device_raised(void)
{
    // The thread that calls goes first. Where the system refuses it, each thread stays at the normal level. The thread
    // that sorts the pool is there before the first line of a program
    return (linux_audio_raised(0L) && platform_folder_listed(LINUX_AUDIO_THREADS, linux_audio_thread, EMBED_NULL)) ? 1u
                                                                                                                   : 0u;
}

void audio_device_closed(const AudioDeviceCfg *args)
{
    AudioDevice *const device = args->device;
    if (device->open == 0u)
    {
        return;
    }
    (void)EMBED_ATOMIC_EXCHANGE_32(&device->stopped, 1u);
    platform_worker_joined(&device->worker);
    device->open = 0u;
}
#endif
