// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_mark.h: the mark of reddo at the head of the bar, the prism of its icon in one color (reddo_mark.c)
#ifndef UI_REDDO_REDDO_MARK_H
#define UI_REDDO_REDDO_MARK_H
#include "embed_dispatch_layout.h"
#include "graphics/raster/raster.h"
#include "window/frame.h"

typedef struct ReddoMarkCfg ReddoMarkCfg;

// The prism drawn in `color` on the square of the mark in `frame` (bar_mark.h). An empty square draws nothing, and so
// does a side past REDDO_MARK_SIDE
void reddo_mark_draw(const ReddoMarkCfg *args);

// the most pixels of a side of the mark, that of a display at four times the size of the page
#define REDDO_MARK_SIDE 128u

struct ReddoMarkCfg
{
    const WindowFrame *frame;
    Raster *raster;
    Color color;
};

typedef struct
{
    void (*draw)(const ReddoMarkCfg *args);
} ReddoMarkNs;
EMBED_TABLE_LAYOUT(ReddoMarkNs, draw);
EMBED_TABLE_STORAGE ReddoMarkNs reddo_mark EMBED_UNUSED = {
    .draw = reddo_mark_draw,
};

#endif
