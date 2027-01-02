// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// shadow.h: the whole text of a file in a shadow file. An import and an export write their output through its line, and
// they read it where the system maps the file. Thus a file of any length takes one stage of memory.
//
// The shadows are those of file_paging, in a folder of their own, and the place of a shadow in memory gives its number.
// A text that fits the stage needs no file. The calls are those of a PlatformText (shadow.c)
#ifndef REDDO2D_SHADOW_H
#define REDDO2D_SHADOW_H
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"

// A text in a shadow file. `line` takes its bytes, and `stage` has those that the file does not have yet. `view` is
// where the system maps the file, with its bytes in `view_size`. `filed` is 1 from the first write of the file on. A
// shadow stays where its begin put it
typedef struct
{
    VerbaLinea line;
    char *stage;
    const unsigned char *view;
    unsigned long long view_size;
    const CellOwner *owner;
    int filed;
} Reddo2dShadow;

// the shadow `shadow` begun with no bytes, for the owner `owner`. Each one needs its end
void reddo2d_shadow_begun(Reddo2dShadow *shadow, const CellOwner *owner);
// the bytes of the text so far
unsigned long long reddo2d_shadow_size(const Reddo2dShadow *shadow);
// The bytes of the text with a 0 after them, up to the next write, cut, reset or end [BORROWS]. EMBED_NULL is for a
// text that the system did not take whole
const char *reddo2d_shadow_bytes(Reddo2dShadow *shadow);
// `count` bytes of the text from `offset` into `into`, and the same over them. 1, or 0 past the text
int reddo2d_shadow_read(const Reddo2dShadow *shadow, unsigned long long offset, void *into, unsigned long long count);
int reddo2d_shadow_rewritten(Reddo2dShadow *shadow, unsigned long long offset, const void *from,
                             unsigned long long count);
// the text cut to its first `size` bytes, where it has more, and the text with no bytes
void reddo2d_shadow_cut(Reddo2dShadow *shadow, unsigned long long size);
void reddo2d_shadow_reset(Reddo2dShadow *shadow);
// the stage given back and the file removed
void reddo2d_shadow_ended(Reddo2dShadow *shadow);
// the files that a process left as it stopped, removed
void reddo2d_shadows_swept(void);

#endif
