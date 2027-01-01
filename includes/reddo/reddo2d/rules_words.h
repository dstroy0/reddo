// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rules_words.h: the words of a format from a ruleset that comes with the program. The code of the format has the
// numbers of the words, and this gives it the words. It stands apart from rules.h, as a rule of a ruleset and a rule of
// a game have one name there
#ifndef REDDO2D_RULES_WORDS_H
#define REDDO2D_RULES_WORDS_H
#include "statement.h"

// the words that a statement has by their place at most
#define RULES_PLACED_MOST 4u

// A statement of a ruleset: the first word of its line, and its keys with their count. Then the default and the limits
// of each value by its place. Last are the names and the limits of the words that it has by their place
typedef struct
{
    const char *word;
    const StatementKey *keys;
    unsigned int count;
    const double *defaults;
    const StatementLimit *limits;
    const char *placed[RULES_PLACED_MOST];
    StatementLimit placed_limits[RULES_PLACED_MOST];
    unsigned int placed_count;
} RulesRecord;

// The `tables` tables of words of the ruleset `name`, in the order of the file. The table at each place must have the
// count of words at that place of `counts`. Each record that is no table of words goes into `records`, which takes
// `records_count` of them. All of it lasts as long as the program. The answer is EMBED_NULL where the ruleset does not
// read, or where a count differs (rules_words.c)
const StatementWords *rules_words_read(const char *name, const unsigned int *counts, unsigned int tables,
                                       RulesRecord *records, unsigned int records_count);

#endif
