// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_device.c: the MIDI ports of a system with no body (midi_device.h). The list is empty and no device opens
#include "midi_device.h"

#if !defined(__linux__) && !defined(_WIN32) && !defined(__APPLE__)
embed_u32 midi_device_listed(MidiPort *ports)
{
    (void)ports;
    return 0u;
}

int midi_device_opened(MidiDevice *device)
{
    device->open = 0u;
    return 0;
}

int midi_device_joined(MidiDevice *device, const char *id, int gives)
{
    (void)device;
    (void)id;
    (void)gives;
    return 0;
}

int midi_device_followed(MidiDevice *device, const char *id)
{
    (void)device;
    (void)id;
    return 0;
}

void midi_device_watched(MidiDevice *device)
{
    (void)device;
}

int midi_device_taken(MidiDevice *device, MidiMessage *message)
{
    (void)device;
    (void)message;
    return 0;
}

int midi_device_given(MidiDevice *device, const MidiMessage *message)
{
    (void)device;
    (void)message;
    return 0;
}

void midi_device_closed(MidiDevice *device)
{
    device->open = 0u;
}
#endif
