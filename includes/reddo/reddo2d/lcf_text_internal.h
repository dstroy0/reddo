// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// lcf_text_internal.h: what the import and the export of a text of RPG Maker 2000 share (lcf_text.h)
#ifndef REDDO2D_LCF_TEXT_INTERNAL_H
#define REDDO2D_LCF_TEXT_INTERNAL_H
#include "cellularum_laboro/cellularum_laboro.h"
#include "lcf_text.h"
#include "memoria_operor/memoria_operor.h"
#include "rules.h"
#include "statement.h"

// the bodies inside each other at most, and the bytes of a number at most
#define LCF_DEPTH 32u
#define LCF_NUMBER 5u
// the bytes of 0 at the end of the commands of an event
#define LCF_COMMANDS_END 4u

#define LCF_FORMAT "format"
#define LCF_NAME "lcf"
// the types of a record at the root (rulesets/lcf.rrs)
#define LCF_OPEN "open"
#define LCF_SEQUENCE "sequence"
// the record of the moves, and the words of its codes
#define LCF_MOVES "MoveCommand"
#define LCF_MOVE_NUMBER "number"
#define LCF_MOVE_GRAPHIC "graphic"
#define LCF_MOVE_SOUND "sound"

// The statements of a text that are no member. LCF_RAW is a part that stays as its bytes, with its number. LCF_NONE is
// the value of a member with no byte. LCF_MORE has more numbers of the command before it
#define LCF_BODY ":"
#define LCF_END "end"
#define LCF_RAW "raw"
#define LCF_NONE "none"
#define LCF_COMMAND "command"
#define LCF_MOVE "move"
#define LCF_MORE "more"

// the field of the record `record` with the number `number`, EMBED_NULL for none
const Reddo2dRule *lcf_field(const Reddo2dRules *rules, const Reddo2dRuleRecord *record, unsigned int number);
// the field with the count of the bytes of the member `rule`, EMBED_NULL for a member with none
const Reddo2dRule *lcf_size_field(const Reddo2dRules *rules, const Reddo2dRuleRecord *record, const Reddo2dRule *rule);
// the record of the name `name`, EMBED_NULL for none
const Reddo2dRuleRecord *lcf_record(const Reddo2dRules *rules, const char *name);
// The count of the numbers after the move `move`, and 1 into `text` for one with a text before them
unsigned int lcf_move_numbers(const Reddo2dRules *rules, unsigned int move, int *text);
// the number `number` as its bytes into `bytes` of LCF_NUMBER, and their count
unsigned int lcf_number_bytes(unsigned int number, char *bytes);

#endif
