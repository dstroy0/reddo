// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_event.h: the events of a map of RPG Maker MV or MZ as lines of a `.game`. Each event is an object `m1.e3`,
// for the event 3 of the map 1. Its pages are rules of that object, and the commands of a page are a cutscene.
//
// The ruleset rpgmaker_event.rrs gives each command its lines. What it has no line for goes into a note, and never away
// with no word.
//
// The lines name global variables, sounds and images. The names that they used come back to the caller, as a `.game`
// has a line for each of them
#ifndef REDDO2D_RPGMAKER_EVENT_H
#define REDDO2D_RPGMAKER_EVENT_H
#include "embed_dispatch_layout.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dRpgmakerEventCfg Reddo2dRpgmakerEventCfg;

// The switches and the variables of a project at most, as its editor bounds them. Then the events of a map at most, the
// self switches of one, and the assets that the lines of a project can name
#define REDDO2D_RPGMAKER_NUMBERS 5001u
#define REDDO2D_RPGMAKER_EVENTS 1000u
#define REDDO2D_RPGMAKER_SELVES 4u
#define REDDO2D_RPGMAKER_ASSETS 2048u
#define REDDO2D_RPGMAKER_WORDS(count_) (((count_) + 31u) / 32u)

// the kinds of an asset: the four kinds of a sound, the characters, the faces and the pictures
#define REDDO2D_RPGMAKER_BGM 0u
#define REDDO2D_RPGMAKER_BGS 1u
#define REDDO2D_RPGMAKER_ME 2u
#define REDDO2D_RPGMAKER_SE 3u
#define REDDO2D_RPGMAKER_CHARS 4u
#define REDDO2D_RPGMAKER_FACES 5u
#define REDDO2D_RPGMAKER_PICTURES 6u
// an image from a tile, with the name `<tileset>_<tile>`
#define REDDO2D_RPGMAKER_TILES 7u
// one past the greatest number of an actor or of a class
#define REDDO2D_RPGMAKER_ACTORS 1000u
// the places where an actor wears a thing, for a project whose count the caller does not give
#define REDDO2D_RPGMAKER_SLOTS 5u
// the files of the things of a project: the items, the weapons, the armors and the states
#define REDDO2D_RPGMAKER_FILES 4u
// the end of the name of the count that the party has of a thing, as `items[7].held`
#define REDDO2D_RPGMAKER_HELD "].held"

// an asset that a line names: its kind, and its name as the project has it
typedef struct
{
    unsigned int kind;
    char name[REDDO2D_CHAIN_BYTES];
} Reddo2dRpgmakerAsset;

// What the lines of a project name. `files` has a bit for each of reddo2d_rpgmaker_files that a
// line asks for. `heads` has a bit for each group of keys that has its array, and `keys` the next place in each group.
// `gold`, `timer` and `party` are 1 where a line has them. It has a bit for each switch and each variable, and one for
// each self switch of the events of the map.
//
// `actors` is 1 where a line changes or asks for an actor. `classes` is one past the greatest
// number of a class of the project. `marks` are the lines that the ruleset gave, and `errs` the things that it has no
// line for
typedef struct
{
    embed_u32 switches[REDDO2D_RPGMAKER_WORDS(REDDO2D_RPGMAKER_NUMBERS)];
    embed_u32 variables[REDDO2D_RPGMAKER_WORDS(REDDO2D_RPGMAKER_NUMBERS)];
    embed_u32 selves[REDDO2D_RPGMAKER_WORDS(REDDO2D_RPGMAKER_EVENTS * REDDO2D_RPGMAKER_SELVES)];
    unsigned int files;
    unsigned int heads;
    unsigned int keys[REDDO2D_RPGMAKER_FILES];
    unsigned int gold;
    unsigned int timer;
    unsigned int party;
    unsigned int actors;
    unsigned int classes;
    Reddo2dRpgmakerAsset assets[REDDO2D_RPGMAKER_ASSETS];
    unsigned int assets_count;
    unsigned int marks;
    unsigned int errs;
} Reddo2dRpgmakerUsed;

// The events of the map `map`, whose text of reddo is the `length` bytes at `text`, as lines onto `text_out`. `side` is
// the side of a cell in pixels. Each thing with no line goes onto `notes_out`, and each name into `used`. The format of
// an author goes onto `supp_out`, where a script is not in the format of MZ. The answer is REDDO2D_READ,
// REDDO2D_NO_CELL, REDDO2D_TOO_LARGE, REDDO2D_TABLE_FULL past a bound above, or a refusal of the read of the text at
// the line in `line_out`
unsigned int reddo2d_rpgmaker_events_converted(const Reddo2dRpgmakerEventCfg *args);
// The common events of a project in the same way, from the text of `CommonEvents.json`. Each is a cutscene `common1`
unsigned int reddo2d_rpgmaker_commons_converted(const Reddo2dRpgmakerEventCfg *args);
// The classes of a project from the text of `Classes.json`, and then its actors from that of `Actors.json`. They are
// the arrays of the game, with the cutscenes that change an actor. A game needs them where `used->actors` is 1. The
// first call gives `used->classes` to the second (rpgmaker_actor.c)
unsigned int reddo2d_rpgmaker_classes_converted(const Reddo2dRpgmakerEventCfg *args);
unsigned int reddo2d_rpgmaker_actors_converted(const Reddo2dRpgmakerEventCfg *args);
// The things of one file of a project, `name`, from its text. It is one of reddo2d_rpgmaker_files, as `weapons` from
// `Weapons.json`. A game needs each file whose bit is in `used->files`. That is so after the calls of the events, of
// the classes and of the actors (rpgmaker_actor.c)
unsigned int reddo2d_rpgmaker_things_converted(const Reddo2dRpgmakerEventCfg *args);
// the names of those files, in the order of their bits (rpgmaker_rule.c)
extern const char *const reddo2d_rpgmaker_files[REDDO2D_RPGMAKER_FILES];
// `slots` is the count of the places where an actor wears a thing, or 0 where the caller does not know it. A project
// has one less than its `equipTypes`.
//
// `currency` is the word of the money of the project, its `currencyUnit`, or EMBED_NULL for one that the caller does
// not know. `party` is the numbers of the actors of the party at the start, its `partyMembers`, with a blank between
// two of them.
//
// A `global` line for each name in `used` of the map `map` onto `text_out`, and a `sound` line for each sound. The self
// switches are those of the map alone
void reddo2d_rpgmaker_globals_put(const Reddo2dRpgmakerEventCfg *args);

struct Reddo2dRpgmakerEventCfg
{
    const char *text;
    unsigned int length;
    unsigned int map;
    unsigned int side;
    const char *currency;
    const char *party;
    const char *name;
    unsigned int slots;
    Reddo2dShadow *text_out;
    Reddo2dShadow *notes_out;
    Reddo2dShadow *supp_out;
    Reddo2dRpgmakerUsed *used;
    const CellOwner *owner;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*converted)(const Reddo2dRpgmakerEventCfg *args);
    unsigned int (*commons)(const Reddo2dRpgmakerEventCfg *args);
    unsigned int (*classes)(const Reddo2dRpgmakerEventCfg *args);
    unsigned int (*actors)(const Reddo2dRpgmakerEventCfg *args);
    unsigned int (*things)(const Reddo2dRpgmakerEventCfg *args);
    void (*globals_put)(const Reddo2dRpgmakerEventCfg *args);
} Reddo2dRpgmakerEventNs;
EMBED_TABLE_LAYOUT(Reddo2dRpgmakerEventNs, converted, commons, classes, actors, things, globals_put);
EMBED_TABLE_STORAGE Reddo2dRpgmakerEventNs reddo2d_rpgmaker_event EMBED_UNUSED = {
    .converted = reddo2d_rpgmaker_events_converted,
    .commons = reddo2d_rpgmaker_commons_converted,
    .classes = reddo2d_rpgmaker_classes_converted,
    .actors = reddo2d_rpgmaker_actors_converted,
    .things = reddo2d_rpgmaker_things_converted,
    .globals_put = reddo2d_rpgmaker_globals_put,
};

#endif
