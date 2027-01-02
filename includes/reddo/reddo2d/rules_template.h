// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rules_template.h: statements from the templates of a ruleset. A writer of a file has the numbers of its templates and
// of their values, and the ruleset has each word of them. Thus a new version of a file is a new ruleset.
//
// The ruleset has the table `words` with the names of its templates first, and then that with the names of the values.
// Each template is a record of that name with one block `begin`. A line of the block is a statement with its values as
// `{name}`, or as `{name|word}` with the word for no value. A statement with a body ends with `:`, and the lines after
// it lie in that body up to their `end`. The writer gives each line its blanks
#ifndef REDDO2D_RULES_TEMPLATE_H
#define REDDO2D_RULES_TEMPLATE_H
#include "platform/platform.h"
#include "rules.h"
#include "statement.h"
#include "verba_scribo/verba_linea.h"

// the kinds of a value: none, a number with 15 digits, a word as it is, and a text in quotes. The caller of a template
// has more of them from TEMPLATE_OWN on, and its call puts them out
#define TEMPLATE_AWAY 0u
#define TEMPLATE_NUMBER 1u
#define TEMPLATE_WORD 2u
#define TEMPLATE_TEXT 3u
#define TEMPLATE_OWN 4u

// A value of a template: the code of its name, its kind, and the number or the text. `thing` is for a kind of the
// caller
typedef struct
{
    unsigned int name;
    unsigned int kind;
    double number;
    StatementWord text;
    const void *thing;
} TemplateGiven;

// A part of a template: its bytes, and then the value with the code `name`, REDDO2D_NONE for none. `other` is the word
// for no value. `depth` is that of the line that begins with the part, REDDO2D_NONE inside a line
typedef struct
{
    StatementWord text;
    StatementWord other;
    unsigned int name;
    unsigned int depth;
    int ends;
} TemplatePart;

// The templates of a ruleset. `first` has the place of the first part of each of them, and one more for the end
typedef struct
{
    Reddo2dRules rules;
    void *cell;
    TemplatePart *parts;
    unsigned int *first;
    unsigned int count;
    const CellOwner *owner;
} RulesTemplates;

// what puts out a value of a kind of the caller
typedef void (*TemplateOwnPut)(const void *context, const TemplateGiven *given, VerbaLinea *out);

// A template on its way out: its code, the depth of its first line, its values with their count, and the output. `own`
// takes the kinds of the caller with `context`
typedef struct
{
    const RulesTemplates *templates;
    unsigned int which;
    unsigned int depth;
    const TemplateGiven *given;
    unsigned int count;
    VerbaLinea *out;
    TemplateOwnPut own;
    const void *context;
} TemplatePutCfg;

// The templates of the ruleset `name`, which must have `count` of them and `values` names of values. Each name of a
// template must be one of them. The answer is REDDO2D_READ, REDDO2D_UNKNOWN, or REDDO2D_NO_CELL. The caller ends them
// for each answer
unsigned int rules_templates_begun(RulesTemplates *templates, const char *name, unsigned int count, unsigned int values,
                                   const CellOwner *owner);
void rules_templates_ended(RulesTemplates *templates);

// the lines of a template
void rules_template_put(const TemplatePutCfg *args);

// the values: a number, a word, a text in quotes, and one that is there only where `is` is 1
TemplateGiven template_number(unsigned int name, double number);
TemplateGiven template_word(unsigned int name, const char *word);
TemplateGiven template_text(unsigned int name, StatementWord text);
TemplateGiven template_where(int is, TemplateGiven given);

#endif
