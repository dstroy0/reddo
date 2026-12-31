// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_macro.h: the macro that records and the macro that plays (pixel_macro_commands.c)
#ifndef REDDO_PIXEL_MACRO_H
#define REDDO_PIXEL_MACRO_H
#include "pixel_command.h"
#include "window/input_lines.h"
#include "window/pointer_words.h"

// the most bytes of a macro that records, as those of tab
#define PIXEL_MACRO_BYTES 8192u

// A line of a macro. A key and a text have their bytes in `text` and `size`. A line of INPUT_LINE_NONE is the command
// `text` with its words
typedef struct
{
    unsigned int type;
    const char *text;
    unsigned long long size;
    const char *const *words;
    unsigned int count;
} PixelMacroLine;

int pixel_macro_records(void);
// the line `put` after those of the macro that records. It does nothing where none records
void pixel_macro_recorded(Studio *studio, const PixelMacroLine *put);

int pixel_macro_plays(void);
// The next line of the macro that plays: 1, or 0 at its end. A line that does not read ends the macro and refuses
int pixel_macro_next(Studio *studio, PixelMacroLine *line);
// the number of the line that ran last, from 1
unsigned int pixel_macro_line(void);
void pixel_macro_ended(void);

// the setting `key` of the folder of the program into the `room` bytes at `value`: 1, or 0 where it has none
int pixel_setting_read(const char *key, char *value, embed_word room);

#endif
