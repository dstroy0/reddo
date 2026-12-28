// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_title.h: the title text of an export of images or of video. It is a dark ground with a text on it, at the top
// of the frame in its middle. The text draws in the sans font of the system (export_title.c)
#ifndef REDDO2D_EXPORT_TITLE_H
#define REDDO2D_EXPORT_TITLE_H
#include "embed_dispatch_layout.h"
#include "graphics/font/font.h"
#include "graphics/raster/raster.h"
#include "locus_carcerum/locus_carcerum.h"
#include "reddo2d.h"

// the most bytes of a title with its end: a skin, a dash and an animation
#define REDDO2D_EXPORT_TITLE_BYTES ((2u * REDDO2D_CHAIN_BYTES) + 4u)

typedef struct Reddo2dExportTitleCfg Reddo2dExportTitleCfg;

// the font of the titles, and the cell that holds its file and its ranges, EMBED_NULL for none
typedef struct
{
    Font face;
    unsigned char *cell;
} Reddo2dExportTitle;

// The font of the system read into `title`, in one cell of `owner` on the temporary tier. The answer is REDDO2D_READ,
// REDDO2D_NO_CELL, or REDDO2D_UNREAD where the system has no sans font that reads
unsigned int reddo2d_export_title_begun(const Reddo2dExportTitleCfg *args);
// The text `text` drawn over the premultiplied pixels of `raster`. Its size goes with the height of the raster, and a
// long text is smaller, so that all of it fits across. A character that the font does not have draws as `?`. The answer
// is REDDO2D_READ, or a refusal of the paint
unsigned int reddo2d_export_title_drawn(const Reddo2dExportTitleCfg *args);
// the cell of `title` given back
void reddo2d_export_title_ended(const Reddo2dExportTitleCfg *args);

struct Reddo2dExportTitleCfg
{
    Reddo2dExportTitle *title;
    const char *text;
    Raster *raster;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*begun)(const Reddo2dExportTitleCfg *args);
    unsigned int (*drawn)(const Reddo2dExportTitleCfg *args);
    void (*ended)(const Reddo2dExportTitleCfg *args);
} Reddo2dExportTitleNs;
EMBED_TABLE_LAYOUT(Reddo2dExportTitleNs, begun, drawn, ended);
EMBED_TABLE_STORAGE Reddo2dExportTitleNs reddo2d_export_title EMBED_UNUSED = {
    .begun = reddo2d_export_title_begun,
    .drawn = reddo2d_export_title_drawn,
    .ended = reddo2d_export_title_ended,
};

#endif
