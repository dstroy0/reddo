// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// music_rules.h: the words of the files of the music studio, which its ruleset has (rulesets/music.rrs)
#ifndef REDDO_MUSIC_RULES_H
#define REDDO_MUSIC_RULES_H
#include "embed_types.h"

#include "../reddo2d/statement.h"

// the tables of the ruleset, in its order, and the count of them
#define MUSIC_WORDS_MIDI 0u
#define MUSIC_WORDS_SOUNDS 1u
#define MUSIC_WORDS_PATH 2u
#define MUSIC_WORDS_SFZ_MARK 3u
#define MUSIC_WORDS_SFZ_HEAD 4u
#define MUSIC_WORDS_SFZ 5u
#define MUSIC_WORDS_SFZ_LOOP 6u
#define MUSIC_WORDS_WAVE 7u
#define MUSIC_WORDS_PROJECT 8u
#define MUSIC_WORDS_REVERB 9u
#define MUSIC_WORDS_CHORUS 10u
#define MUSIC_WORDS_TABLES 11u

// the words of the table MUSIC_WORDS_MIDI
#define MUSIC_MIDI_HEAD 0u
#define MUSIC_MIDI_TRACK 1u

// the words of the table MUSIC_WORDS_WAVE
#define MUSIC_WAVE_FILE 0u
#define MUSIC_WAVE_FORM 1u
#define MUSIC_WAVE_FORMAT 2u
#define MUSIC_WAVE_DATA 3u

// The word `code` of the table `table`, a word of 4 bytes, as the number that a load of it with the high byte first
// gives. It is 0 where the ruleset has no such word
embed_u32 music_mark(unsigned int table, unsigned int code);
// the words of the table `table`, or EMBED_NULL where the program does not have the ruleset
const StatementWords *music_words(unsigned int table);

#endif
