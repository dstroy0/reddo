// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_sheet_internal.h: what the picture of a sprite sheet and its JSON share (pixel_sheet.c, pixel_sheet_data.c)
#ifndef REDDO_PIXEL_SHEET_INTERNAL_H
#define REDDO_PIXEL_SHEET_INTERNAL_H
#include "pixel.h"

// A picture of the sheet: its frame, its layer or PIXEL_NONE, the part that a trim keeps, and its place on the sheet.
// `check` is the checksum of its pixels, where the parts merge. `same` is the first part with the same pixels, and the
// part itself where none is
typedef struct
{
    unsigned int check;
    unsigned int frame;
    unsigned int layer;
    Rect kept;
    int x;
    int y;
    unsigned int same;
} SheetPart;

// The JSON of the sheet of `width` by `height` into the file that `sheet` names: 1, or 0 where it did not go
int pixel_sheet_data_written(const PixelSprite *sprite, const PixelSheet *sheet, const SheetPart *part,
                             unsigned int count, int width, int height);

#endif
