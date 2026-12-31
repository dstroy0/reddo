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

// The pixel of a stroke of the pointer with the button `button`, once for each pixel. A path longer than a line of the
// macro goes into a second line. Where its tool needs the whole path, it ends the record with a refusal
void pixel_macro_point(Studio *studio, unsigned int button, int across, int down);
// the stroke that ended as a line of `use-tool`
void pixel_macro_stroke(Studio *studio);
// the pixels that float now as a line of `transform`, which puts them where they are. None float, and it does nothing
void pixel_macro_float(Studio *studio);
// the stroke or the floating pixels that the user gives up taken out again
void pixel_macro_dropped(Studio *studio);

// A macro that plays step by step. A step is the comments of the macro with the commands after them. `note` is the text
// of the step `step`, from 1, as Markdown: the comments as a paragraph, and the commands as code
typedef struct
{
    unsigned int step;
    unsigned int steps;
    const char *note;
    embed_word length;
} PixelTutorial;

// whether a line of the macro is due. A tutorial that waits for its next step does not play
int pixel_macro_plays(void);
// the tutorial that is open, or EMBED_NULL
const PixelTutorial *pixel_macro_tutorial(void);
// the time from one line of the macro to the next one
unsigned long long pixel_macro_pace_ms(void);
// The line cut into its words, each with an end, in the cell of `put`. `words` holds REDDO2D_WORDS places, and the
// count of the words goes into `count`: 1, or 0 where the line does not read or does not fit
int pixel_words_cut(Studio *studio, StatementLine line, VerbaLinea *put, const char **words, unsigned int *count);
// The next line of the macro that plays: 1, or 0 at its end. A line that does not read ends the macro and refuses
int pixel_macro_next(Studio *studio, PixelMacroLine *line);
// the number of the line that ran last, from 1
unsigned int pixel_macro_line(void);
void pixel_macro_ended(void);

// the setting `key` of the folder of the program into the `room` bytes at `value`: 1, or 0 where it has none
int pixel_setting_read(const char *key, char *value, embed_word room);

#endif
