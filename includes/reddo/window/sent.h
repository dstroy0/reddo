// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sent.h: the pixels of a window that changed, sent to the system. Each pixel sent goes through the server and the
// compositor of the desktop, and a part with no change costs them nothing. Each program with a window of its own calls
// it
#ifndef REDDO_WINDOW_SENT_H
#define REDDO_WINDOW_SENT_H
#include "graphics/raster/raster.h"
#include "window/system.h"

// The pixels of the window as the last frame sent them, with their sides. Then come the pixels that the memory has the
// room for
typedef struct
{
    Color *pixels;
    unsigned long long room;
    unsigned int width;
    unsigned int height;
} ReddoKept;

// The window, its raster and the part of it that a frame drew. `kept` holds the window as the last frame sent it. Then
// come the colors of the border with the focus and with no focus, on a system where the program draws it
typedef struct
{
    System *system;
    const Raster *raster;
    ReddoKept *kept;
    Rect part;
    Color border_active;
    Color border_inactive;
} ReddoSentCfg;

// The pixels of the part that the window does not show yet, sent to it. The first frame of a window and a frame of a
// new size send each pixel
void reddo_raster_sent(const ReddoSentCfg *args);
// The window of `kept` shows no picture, as after each size that the system gives. The next frame sends each pixel. A
// window of Wayland takes no picture before its first size, and it drops what went to it before that
void reddo_kept_lost(ReddoKept *kept);
// the memory of `kept` given back
void reddo_kept_released(ReddoKept *kept);

#endif
