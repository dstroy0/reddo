// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// check.h: the checks of reddo. Each check prints `ok` or `FAIL` and what it checks. The count and the failures come
// last, as the harness reads them, `N checks, M failed` (check.c)
#ifndef CHECK_H
#define CHECK_H

#include "base/system_calls/command_line_base.h"
#include "window/block.h"
#include "window/glyphs.h"

// the pages of the system that the block of the window lays out in, and the faces that the glyphs of the window read
const BlockPages *window_block_pages(void);
const GlyphsFaces *window_glyph_faces(void);

// the largest monitor that a check reserves the block of the window for. Every raster that a check draws is a part of
// it
#define CHECK_MONITOR_WIDTH 3440u
#define CHECK_MONITOR_HEIGHT 1440u

// a check made: whether it passed, and what it checks
void check_that(int passed, const char *what);
// a check that `size` bytes of `text` are `required`. A failure prints the text that came too
void check_text(const char *text, unsigned long long size, const char *required, const char *what);
// the folder `name` of the folder of the run, removed whole and made new, its full path into `full`, PATH_MAX_LEN bytes
void check_folder(const char *name, char *full);
// the count of the checks and of their failures printed. The answer is the exit of the program, 1 where one failed
int check_ended(void);

#endif
