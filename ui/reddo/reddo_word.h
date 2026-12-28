// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_word.h: the last word of a text field, which each field of reddo takes out by one key (reddo_word.c)
#ifndef REDDO_WORD_H
#define REDDO_WORD_H

// the key that takes the last word out of a text field
#define REDDO_WORD_KEY "Mod+Backspace"

// the length of the `length` bytes at `text` with no last word, and with none of the bytes after it
unsigned int reddo_word_erased(const char *text, unsigned int length);

#endif
