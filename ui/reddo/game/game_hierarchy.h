// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_hierarchy.h: the Hierarchy of the game editor, its selection, and the sections of the inspector
#ifndef REDDO_GAME_HIERARCHY_H
#define REDDO_GAME_HIERARCHY_H
#include "game_editor.h"

// The sections of the inspector of the game editor, as the components of the Unity editor. Each
// statement of the selection is a section, and so is each layer of the map. A section has a head over its rows, with
// the first words of its statement or the name of its layer.
//
// A head opens and closes its rows. Its state goes with the kind of the statement and not with the selection. Thus a
// closed section of a light stays closed for each light. The inspector fills the sections (game_editor.c), and the
// view of the game draws their lines (game_editor.c)

typedef struct ReddoGameSectionsCfg ReddoGameSectionsCfg;

// The kinds of a section. A head statement of the game has the kind REDDO_GAME_SECTION_HEAD plus its REDDO2D_HEAD_*
// code. A layer has the kind REDDO_GAME_SECTION_LAYER plus its place in the map
#define REDDO_GAME_SECTION_INSTANCE 0u
#define REDDO_GAME_SECTION_OBJECT 1u
#define REDDO_GAME_SECTION_LIGHT 2u
#define REDDO_GAME_SECTION_POINT 3u
#define REDDO_GAME_SECTION_HEAD 4u
#define REDDO_GAME_SECTION_LAYER (REDDO_GAME_SECTION_HEAD + REDDO2D_HEAD_GAME)
#define REDDO_GAME_SECTION_KINDS (REDDO_GAME_SECTION_LAYER + REDDO2D_MAP_LAYERS)
// the kind of a row that stands alone, with no head over it
#define REDDO_GAME_SECTION_NONE 0xFFFFFFFFu

// the bytes of the text of a head: a statement, a gap and a name, with the 0 at the end
#define REDDO_GAME_SECTION_BYTES (REDDO2D_CHAIN_BYTES + 32u)

// A line of the inspector. `head` is 1 for the head of a section, and 0 for a row. `index` is the place of the section
// or of the row. A head has its text and its bytes, and `closed` is 1 where its rows do not show. `stepped` is 1 for a
// row under a head
typedef struct
{
    unsigned int head;
    unsigned int index;
    const char *text;
    unsigned int length;
    unsigned int closed;
    unsigned int stepped;
} ReddoGameSectionLine;

// each section taken out, before the inspector reads its rows again
void reddo_game_sections_cleared(const ReddoGameSectionsCfg *args);
// A section of the kind `kind` from the row `row` to the row before that of the next section. Its head has the `length`
// bytes at `text`, cut at REDDO_GAME_SECTION_BYTES
void reddo_game_sections_added(const ReddoGameSectionsCfg *args);
// the end of the last section: `row` is the count of the rows of the inspector
void reddo_game_sections_ended(const ReddoGameSectionsCfg *args);
// the count of the lines on show: each head, and each row whose section is open
unsigned int reddo_game_sections_lines(const ReddoGameSectionsCfg *args);
// the line at the place `at` of those on show into `line_out`. 1, or 0 past them
int reddo_game_sections_line(const ReddoGameSectionsCfg *args);
// The section at the place `index` closed or opened, the other of its two states. With `every`, each section takes the
// same state
void reddo_game_sections_turned(const ReddoGameSectionsCfg *args);
// 1 where the row `row` is on show, else 0
int reddo_game_sections_shows(const ReddoGameSectionsCfg *args);

struct ReddoGameSectionsCfg
{
    unsigned int kind;
    unsigned int row;
    const char *text;
    unsigned int length;
    unsigned int at;
    unsigned int index;
    int every;
    ReddoGameSectionLine *line_out;
};

typedef struct
{
    void (*cleared)(const ReddoGameSectionsCfg *args);
    void (*added)(const ReddoGameSectionsCfg *args);
    void (*ended)(const ReddoGameSectionsCfg *args);
    unsigned int (*lines)(const ReddoGameSectionsCfg *args);
    int (*line)(const ReddoGameSectionsCfg *args);
    void (*turned)(const ReddoGameSectionsCfg *args);
    int (*shows)(const ReddoGameSectionsCfg *args);
} ReddoGameSectionsNs;
EMBED_TABLE_LAYOUT(ReddoGameSectionsNs, cleared, added, ended, lines, line, turned, shows);
EMBED_TABLE_STORAGE ReddoGameSectionsNs reddo_game_sections EMBED_UNUSED = {
    .cleared = reddo_game_sections_cleared,
    .added = reddo_game_sections_added,
    .ended = reddo_game_sections_ended,
    .lines = reddo_game_sections_lines,
    .line = reddo_game_sections_line,
    .turned = reddo_game_sections_turned,
    .shows = reddo_game_sections_shows,
};

// The Hierarchy of the game editor, as the Hierarchy of the Unity editor shows a scene. The game editor
// alone fills it (game_editor.c), and the view of the game draws it.
//
// The room stands at the top. Under it stand the layers of its map, then the lights that no object carries, then the
// instances. Under an instance stands the light that its object carries. A row with rows under it opens and closes.
//
// The tree holds the active row of the selection of the editor. The room is the selection where nothing else is
// (game_editor.c). The selection can have more than one instance, and the active row is one of them (game_editor.h).
//
// It also holds the hand of each row, as the Hierarchy of the Unity editor does. A press in the Scene selects no row
// whose hand is off.
//
// Then it holds the eye of each row. The Scene draws no row whose eye is off, and the game keeps it. An isolation of
// the selection turns each other eye off until it ends. Each eye then has the state from before it
//
// One instance at most is the default parent. A new instance of the editor goes below it

typedef struct ReddoGameTreeCfg ReddoGameTreeCfg;

// the kinds of a row
#define REDDO_GAME_TREE_ROOM 0u
#define REDDO_GAME_TREE_LAYER 1u
#define REDDO_GAME_TREE_LIGHT 2u
#define REDDO_GAME_TREE_INSTANCE 3u
// the light that the object of the instance over it carries
#define REDDO_GAME_TREE_CARRIED 4u

// A row: its kind and its name. `index` is the place of what the row names in the table of its kind. For a carried
// light, it is the place of the instance. `line` is the line of the statement in the game, from 1, and 0 for a layer.
//
// `depth` counts the rows over it. `parent` is 1 where rows stand under it, and `closed` is 1 where they do not show.
// `lit` is 1 for the active row, and `chosen` is 1 for each selected instance. `off` is 1 where its hand is off, and
// `mixed` is 1 where a row under it has the other state.
//
// `hidden` is 1 where its eye is off, and `hidden_mixed` is 1 where a row under it has the other state of that.
// `before` is the state of its eye from before an isolation. `id` is the identity that keeps each state over a read.
//
// `dim` is 1 for an instance that is not active, and for the light that it carries. `over` is the place of the row over
// it among all rows, REDDO2D_NONE for the room. `adopts` is 1 for the default parent, and `followed` is 1 for an
// instance that the camera of the Scene follows
typedef struct
{
    char name[REDDO2D_CHAIN_BYTES];
    unsigned int kind;
    unsigned int index;
    unsigned int line;
    unsigned int over;
    unsigned int dim;
    unsigned int depth;
    unsigned int parent;
    unsigned int closed;
    unsigned int lit;
    unsigned int off;
    unsigned int mixed;
    unsigned int hidden;
    unsigned int hidden_mixed;
    unsigned int before;
    unsigned int adopts;
    unsigned int chosen;
    unsigned int followed;
    unsigned long long id;
} ReddoGameTreeRow;

// The rows of the room `room` of `play_read` read, after each read of the game. A row keeps the states of its arrow and
// its hand. Each row keeps them by its name, but an instance can keep them by the place of its line. That place counts
// where the count of the instances stays, each place keeps its object, and no name has another place.
//
// The selection stays on its statement:
// - an instance that keeps its states by its line stays the selection.
// - else, where the count of the rows of its kind stays, it stays at its place among them. An edit can change its name.
// - else it goes to the row with its name, and the room is the selection where no row has that name.
// A selection of more than one instance keeps each of them that stays, where the active row is an instance
void reddo_game_tree_read(const ReddoGameTreeCfg *args);
// A write of the editor gives each instance a new place among the instances. The next read keeps the states of the rows
// by those places. The instance `at` goes to the place `places[at]` of the `count` instances of the new text. A place
// of REDDO2D_NONE is an instance that the new text does not have.
//
// The selection goes with its instances. Where `picks` is not EMBED_NULL, it has a byte for each instance of the new
// text, 1 for one in the selection
void reddo_game_tree_moved(const ReddoGameTreeCfg *args);
// The cell of the rows put on the temporary tier, before the runner of the editor takes its block again. A persistent
// cell over that block would hold the pool apart, and a larger block would find no room. `placed` puts the cell back in
// the same call of the editor. A pool with no temporary cell leaves the rows where they are
void reddo_game_tree_lifted(const ReddoGameTreeCfg *args);
// The lifted cell put back on the persistent tier. A pool with no cell for it leaves the tree with no rows
void reddo_game_tree_placed(const ReddoGameTreeCfg *args);
// The rows off show, as a refusal of the game leaves them. The states of each row stay for the next read
void reddo_game_tree_hidden(const ReddoGameTreeCfg *args);
// the rows and the selection gone and their cell given back, as a close of the editor leaves them
void reddo_game_tree_cleared(const ReddoGameTreeCfg *args);
// the count of the rows on show
unsigned int reddo_game_tree_seen(const ReddoGameTreeCfg *args);
// The row at the place `at` of those on show into `row_out`. 1, or 0 past them
int reddo_game_tree_row(const ReddoGameTreeCfg *args);
// The row at the place `at` of those on show closed or opened, the other of its two states. With `every`, each row
// under it takes the same state, as Alt does in Unity
void reddo_game_tree_turned(const ReddoGameTreeCfg *args);
// The hand of the row at the place `at` of those on show turned off or on, the other of its two states. A place of
// REDDO2D_NONE is the selection. With `every`, each row under it takes the same state
void reddo_game_tree_handed(const ReddoGameTreeCfg *args);
// 1 where the hand of the instance `index` is off, or 0. An instance that has no row gives 0
int reddo_game_tree_barred(const ReddoGameTreeCfg *args);
// The eye of the row at the place `at` turned off or on, as the hand is with `handed`
void reddo_game_tree_eyed(const ReddoGameTreeCfg *args);
// 1 where the Scene does not show the instance `index`, or 0
int reddo_game_tree_unseen(const ReddoGameTreeCfg *args);
// The rows that the Scene does not show into `hidden_out`, whose tables stay until the next call of the tree. 1, or 0
// where it shows each row
int reddo_game_tree_hides(const ReddoGameTreeCfg *args);
// An isolation of the selection and the rows under it, or the end of one. With the room as the selection, none begins.
// 1 where the states changed, or 0
int reddo_game_tree_isolated(const ReddoGameTreeCfg *args);
// The eyes of all rows switched off or on together. While they are off, the Scene shows each row, and each eye keeps
// its state
void reddo_game_tree_opened(const ReddoGameTreeCfg *args);
// the state of the eyes into `eyes_out`
void reddo_game_tree_eyes(const ReddoGameTreeCfg *args);
// the count of the rows, those of a closed arrow among them
unsigned int reddo_game_tree_states(const ReddoGameTreeCfg *args);
// The states of the row `at` of all rows into `state_out`. While an isolation runs, the eye has its state from before
// it. 1, or 0 past the last row
int reddo_game_tree_state(const ReddoGameTreeCfg *args);
// The `count` states at `states` put on the rows with their identities. Each other row has none of the states. The call
// sorts the states in place, and it ends an isolation
void reddo_game_tree_stated(const ReddoGameTreeCfg *args);
// the instance `index` made the default parent in place of any other. An index of REDDO2D_NONE leaves none
void reddo_game_tree_adopted(const ReddoGameTreeCfg *args);
// the instance that is the default parent, or REDDO2D_NONE
unsigned int reddo_game_tree_adopter(const ReddoGameTreeCfg *args);
// The row of the kind `kind` and the index `index` selected alone, and each closed row over it opened. The room
// becomes the selection where the tree has no such row
void reddo_game_tree_chosen(const ReddoGameTreeCfg *args);
// the row of the selection into `row_out`, on show or not. With no rows, it is a room with no name
void reddo_game_tree_picked(const ReddoGameTreeCfg *args);

// The state of the eyes: 1 in `isolating` while an isolation runs, and 1 in `opened` while the switch shows each row.
// `hidden` counts the rows whose eye is off
typedef struct
{
    unsigned int isolating;
    unsigned int opened;
    unsigned int hidden;
} ReddoGameTreeEyes;

// The states of a row as bits: a closed arrow, a hand that is off, an eye that is off, and the default parent
#define REDDO_GAME_TREE_STATE_CLOSED 1u
#define REDDO_GAME_TREE_STATE_OFF 2u
#define REDDO_GAME_TREE_STATE_HIDDEN 4u
#define REDDO_GAME_TREE_STATE_ADOPTS 8u
#define REDDO_GAME_TREE_STATE_BITS 15u

// the identity of a row and its states, the bits REDDO_GAME_TREE_STATE_*
typedef struct
{
    unsigned long long id;
    unsigned int bits;
} ReddoGameTreeState;

struct ReddoGameTreeCfg
{
    const Reddo2dPlay *play_read;
    unsigned int room;
    unsigned int at;
    int every;
    unsigned int kind;
    unsigned int index;
    ReddoGameTreeRow *row_out;
    Reddo2dSceneHidden *hidden_out;
    ReddoGameTreeEyes *eyes_out;
    ReddoGameTreeState *state_out;
    ReddoGameTreeState *states;
    const unsigned int *places;
    const unsigned char *picks;
    unsigned int count;
};

typedef struct
{
    void (*read)(const ReddoGameTreeCfg *args);
    void (*moved)(const ReddoGameTreeCfg *args);
    void (*lifted)(const ReddoGameTreeCfg *args);
    void (*placed)(const ReddoGameTreeCfg *args);
    void (*hidden)(const ReddoGameTreeCfg *args);
    void (*cleared)(const ReddoGameTreeCfg *args);
    unsigned int (*seen)(const ReddoGameTreeCfg *args);
    int (*row)(const ReddoGameTreeCfg *args);
    void (*turned)(const ReddoGameTreeCfg *args);
    void (*handed)(const ReddoGameTreeCfg *args);
    int (*barred)(const ReddoGameTreeCfg *args);
    void (*chosen)(const ReddoGameTreeCfg *args);
    void (*picked)(const ReddoGameTreeCfg *args);
    void (*eyed)(const ReddoGameTreeCfg *args);
    int (*unseen)(const ReddoGameTreeCfg *args);
    int (*hides)(const ReddoGameTreeCfg *args);
    int (*isolated)(const ReddoGameTreeCfg *args);
    void (*opened)(const ReddoGameTreeCfg *args);
    void (*eyes)(const ReddoGameTreeCfg *args);
    unsigned int (*states)(const ReddoGameTreeCfg *args);
    int (*state)(const ReddoGameTreeCfg *args);
    void (*stated)(const ReddoGameTreeCfg *args);
    void (*adopted)(const ReddoGameTreeCfg *args);
    unsigned int (*adopter)(const ReddoGameTreeCfg *args);
} ReddoGameTreeNs;
EMBED_TABLE_LAYOUT(ReddoGameTreeNs, read, moved, lifted, placed, hidden, cleared, seen, row, turned, handed, barred,
                   chosen, picked, eyed, unseen, hides, isolated, opened, eyes, states, state, stated, adopted,
                   adopter);
EMBED_TABLE_STORAGE ReddoGameTreeNs reddo_game_tree EMBED_UNUSED = {
    .read = reddo_game_tree_read,
    .moved = reddo_game_tree_moved,
    .lifted = reddo_game_tree_lifted,
    .placed = reddo_game_tree_placed,
    .hidden = reddo_game_tree_hidden,
    .cleared = reddo_game_tree_cleared,
    .seen = reddo_game_tree_seen,
    .row = reddo_game_tree_row,
    .turned = reddo_game_tree_turned,
    .handed = reddo_game_tree_handed,
    .barred = reddo_game_tree_barred,
    .chosen = reddo_game_tree_chosen,
    .picked = reddo_game_tree_picked,
    .eyed = reddo_game_tree_eyed,
    .unseen = reddo_game_tree_unseen,
    .hides = reddo_game_tree_hides,
    .isolated = reddo_game_tree_isolated,
    .opened = reddo_game_tree_opened,
    .eyes = reddo_game_tree_eyes,
    .states = reddo_game_tree_states,
    .state = reddo_game_tree_state,
    .stated = reddo_game_tree_stated,
    .adopted = reddo_game_tree_adopted,
    .adopter = reddo_game_tree_adopter,
};

// The selection of more than one instance in the Hierarchy (game_editor.h), as the Unity editor has it. One
// selected instance is the active one, and that is the selected row of the tree. A command that needs one instance
// takes it.
//
// The room, a layer and a light are a selection of one row alone (game_editor.c)

typedef struct ReddoGamePicksCfg ReddoGamePicksCfg;

// How a press on a row changes the selection:
// - the row is the selection alone.
// - the row goes in, or it goes out where it is part of the selection. A row that goes in is the active one.
// - each instance on show from the active row to that row is the selection. The active row stays active.
// - a row that is part of the selection changes nothing, and each other row is the selection alone. A drag or a menu
//   can follow this press.
// - the row goes in where it is not part of the selection, and it is the active one.
#define REDDO_GAME_PICK_ALONE 0u
#define REDDO_GAME_PICK_TURNED 1u
#define REDDO_GAME_PICK_THROUGH 2u
#define REDDO_GAME_PICK_KEPT 3u
#define REDDO_GAME_PICK_ADDED 4u

// The row at the place `at` of those on show joined to the selection by `how`, a REDDO_GAME_PICK_* way. Where that row
// or the active row is no instance, the row is the selection alone. 1, or 0 where the tree has no such row
int reddo_game_picks_joined(const ReddoGamePicksCfg *args);
// The instance `index` joined to the selection by `how`, on show in the Hierarchy or not. Each closed arrow over the
// active one opens. 1, or 0 where the tree has no such instance
int reddo_game_picks_pressed(const ReddoGamePicksCfg *args);
// The marks of the `count` instances into `tops_out`: 1 for a selected one, 2 for one below a selected one, else 0
void reddo_game_picks_marked(const ReddoGamePicksCfg *args);
// The instances whose byte in `marks` is not 0, of `count` instances, as the new selection. The active one stays active
// while the selection has it. Else the first selected one is active, or the room where there is none. 1 where that
// changed the selection, else 0
int reddo_game_picks_given(const ReddoGamePicksCfg *args);
// The count of the selected instances. Where `tops` is 1, an instance below another selected one does not count
unsigned int reddo_game_picks_count(const ReddoGamePicksCfg *args);
// 1 where the instance `index` is in the selection, or 0
int reddo_game_picks_has(const ReddoGamePicksCfg *args);
// The instances that a write for the instance `index` takes, into `tops_out`: a byte for each of the `count` instances
// of the game, 1 for one that it takes. Where `index` is one of the selection, those are the selected instances with no
// selected one over them. Else it is that instance alone.
//
// Where `heads` is 1, the instance `index` is the head of the others: it takes no part, and the ones below it do
void reddo_game_picks_tops(const ReddoGamePicksCfg *args);
// The instance `index` made the active one, and each closed arrow over it opened. The selection stays. 1, or 0 where
// the instance is not part of the selection
int reddo_game_picks_activated(const ReddoGamePicksCfg *args);
// 1 where `name` is a command of the selection in the menu Edit, whether it has a use now or not. Else 0
int reddo_game_picks_named(const ReddoGamePicksCfg *args);
// 1 where the command `name` has a use now. Deselect All needs a selection past the room, and Select Children needs a
// selected instance. The two others need a game with an instance
int reddo_game_picks_offered(const ReddoGamePicksCfg *args);
// The command `name` run. Select All and Invert Selection take each instance, on show or not. Select Children adds each
// instance below a selected one. The active instance stays active while the selection has it. Else the first selected
// one is active, or the room where there is none. 1, or 0 where the command has no use
int reddo_game_picks_commanded(const ReddoGamePicksCfg *args);

struct ReddoGamePicksCfg
{
    unsigned int at;
    unsigned int how;
    unsigned int index;
    int tops;
    int heads;
    const char *name;
    unsigned int count;
    unsigned char *tops_out;
    const unsigned char *marks;
};

typedef struct
{
    int (*joined)(const ReddoGamePicksCfg *args);
    int (*pressed)(const ReddoGamePicksCfg *args);
    void (*marked)(const ReddoGamePicksCfg *args);
    int (*given)(const ReddoGamePicksCfg *args);
    unsigned int (*count)(const ReddoGamePicksCfg *args);
    int (*has)(const ReddoGamePicksCfg *args);
    void (*tops)(const ReddoGamePicksCfg *args);
    int (*activated)(const ReddoGamePicksCfg *args);
    int (*named)(const ReddoGamePicksCfg *args);
    int (*offered)(const ReddoGamePicksCfg *args);
    int (*commanded)(const ReddoGamePicksCfg *args);
} ReddoGamePicksNs;
EMBED_TABLE_LAYOUT(ReddoGamePicksNs, joined, pressed, marked, given, count, has, tops, activated, named, offered,
                   commanded);
EMBED_TABLE_STORAGE ReddoGamePicksNs reddo_game_picks EMBED_UNUSED = {
    .joined = reddo_game_picks_joined,
    .pressed = reddo_game_picks_pressed,
    .marked = reddo_game_picks_marked,
    .given = reddo_game_picks_given,
    .count = reddo_game_picks_count,
    .has = reddo_game_picks_has,
    .tops = reddo_game_picks_tops,
    .activated = reddo_game_picks_activated,
    .named = reddo_game_picks_named,
    .offered = reddo_game_picks_offered,
    .commanded = reddo_game_picks_commanded,
};

#endif
