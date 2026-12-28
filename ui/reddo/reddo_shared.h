// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_shared.h: the arguments that each export and each pack of reddo has, as SPINE_ARGS of Spine 4.3
// (reddo_shared.c)
#ifndef REDDO_SHARED_H
#define REDDO_SHARED_H

// the variable of the environment that holds the arguments
#define REDDO_SHARED_NAME "REDDO_ARGS"
// the bytes of its text at most with the zero at the end, and the words of a run with the shared ones among them
#define REDDO_SHARED_BYTES 4096u
#define REDDO_SHARED_WORDS 160u

typedef struct ReddoSharedCfg ReddoSharedCfg;

// The `count` words at `words` with the arguments of `text` after the first two, into `words_out`, which holds
// REDDO_SHARED_WORDS. Thus an option of the command line comes later, and it wins. Blanks part the arguments, and a
// part in double quotes keeps its blanks. Their bytes go into `bytes_out`, which holds REDDO_SHARED_BYTES.
//
// The answer is the count of the words, or 0 for a quote with no end and for too many words or bytes
int reddo_shared_joined(const ReddoSharedCfg *args);

struct ReddoSharedCfg
{
    const char *text;
    int count;
    char *const *words;
    char **words_out;
    char *bytes_out;
};

#endif
