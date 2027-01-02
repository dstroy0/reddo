// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_js.h: the JavaScript of RPG Maker as lines of a `.game`, and those lines back as the same JavaScript. Both
// ways read the ruleset rpgmaker_plugin_js.rrs (rpgmaker_js.c).
//
// The ruleset has the calls in the format of the script of MZ, and the way back gives that format. An author can write
// other blanks, line ends and semicolons. Each such place is a code of a `.supp` file: the place, a token, and the
// length of its run. With the codes the script comes back byte for byte.
//
// A `.supp` has the format of an author, and the statements that are no call of the ruleset. Such a statement is
// `statement <line> "<text>"`, with the number of its line in the format. The `.game` has the actions alone. A script
// of calls in the format of MZ has no `.supp`
#ifndef REDDO2D_RPGMAKER_JS_H
#define REDDO2D_RPGMAKER_JS_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "rpgmaker_event.h"

typedef struct Reddo2dRpgmakerJsCfg Reddo2dRpgmakerJsCfg;

// The script of the `length` bytes at `text` as lines of a game onto `text_out`, with its codes onto `supp_out`. `asks`
// is 1 for the question of a branch, which is one `if`. `map` is the map of its events, and `side` the side of a cell.
//
// Each call of the ruleset is an action. Each other statement goes onto `supp_out`, line by line. With `quoted` at 1,
// the whole script goes there. A question that the ruleset does not have gives no line.
//
// The way back from the lines and the `.supp` gives the same bytes. The answer is REDDO2D_READ, or REDDO2D_UNKNOWN for
// a script with the byte of a quote, which a text of reddo has as an entity. It is another refusal for a pool with no
// room or a ruleset that does not read
unsigned int reddo2d_rpgmaker_js_there(const Reddo2dRpgmakerJsCfg *args);
// The lines of a game at `text` as the script that they came from, onto `text_out`. `supp` is the text of its codes, of
// `supp_length` bytes, or EMBED_NULL for none. The answer is REDDO2D_READ, or REDDO2D_UNKNOWN for a line that no call
// gives
unsigned int reddo2d_rpgmaker_js_back(const Reddo2dRpgmakerJsCfg *args);

struct Reddo2dRpgmakerJsCfg
{
    const char *text;
    unsigned int length;
    const char *supp;
    unsigned int supp_length;
    unsigned int asks;
    unsigned int quoted;
    unsigned int map;
    unsigned int side;
    Reddo2dShadow *text_out;
    Reddo2dShadow *supp_out;
    Reddo2dRpgmakerUsed *used;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*there)(const Reddo2dRpgmakerJsCfg *args);
    unsigned int (*back)(const Reddo2dRpgmakerJsCfg *args);
} Reddo2dRpgmakerJsNs;
EMBED_TABLE_LAYOUT(Reddo2dRpgmakerJsNs, there, back);
EMBED_TABLE_STORAGE Reddo2dRpgmakerJsNs reddo2d_rpgmaker_js EMBED_UNUSED = {
    .there = reddo2d_rpgmaker_js_there,
    .back = reddo2d_rpgmaker_js_back,
};

#endif
