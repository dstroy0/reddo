// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_internal.h: what the sources of the world share. That is the kind of an event, and the test of the parents of
// an object. Then it is the read and the write of a variable, the start and the end of an instance, and the runs of
// the rules. The sources of the world alone include this (world.c, world_variable.c, world_rule.c, world_step.c,
// world_ragdoll.c, world_tree.c)
#ifndef REDDO2D_WORLD_INTERNAL_H
#define REDDO2D_WORLD_INTERNAL_H
#include "codecs/blake3/blake3.h"
#include "world.h"

// The kind of the event `event` of an object, with the alarm `detail`, among the REDDO2D_WORLD_KINDS runs of an object.
// The event must be an event of an object other than a collision
EMBED_INLINE unsigned int world_kind(unsigned int event, unsigned int detail)
{
    return (event < REDDO2D_EVENT_ALARM) ? event
           : (event == REDDO2D_EVENT_ALARM)
               ? (REDDO2D_EVENT_ALARM + detail)
               : (event - REDDO2D_EVENT_ANIMATION_END + REDDO2D_EVENT_ALARM + REDDO2D_ALARMS);
}

// whether the object `object` is the object `parent`, or descends from it
EMBED_INLINE int world_kin(const Reddo2dWorld *world, unsigned int object, unsigned int parent)
{
    return (world->kin[object][parent / 32u] >> (parent % 32u)) & 1u;
}

// `value` kept inside 32 bits
EMBED_INLINE embed_i32 world_kept(embed_i64 value)
{
    return reddo2d_transform_kept(value);
}

// Whether the solid tiles of the room stop the row, whose mask has the box `box`. A mask with no area stops
// at none
EMBED_INLINE int world_stopped(const Reddo2dWorld *world, unsigned int row, const PhysicsBox *box)
{
    return (world->tiles != EMBED_NULL) && ((world->flags[row] & REDDO2D_SOLID) != 0u) && (box->right > box->left) &&
           (box->bottom > box->top);
}

// The first rule of the event `event`, the object `object`, the other object `other` and the detail `detail`, or the
// rule after the last of them where `after` is 1. A binary search of the sorted rules finds it
unsigned int world_rules_bound(const Reddo2dGame *game, unsigned int event, unsigned int object, unsigned int other,
                               unsigned int detail, int after);
// The value of the variable `variable` of the row `row`, in 16.16, and the write of one (world_variable.c). The write
// of a sprite or a mask takes the place of a sprite in the table of sprites
embed_i32 world_variable(const Reddo2dWorld *world, unsigned int row, unsigned int variable);
void world_variable_put(Reddo2dWorld *world, unsigned int row, unsigned int variable, embed_i32 value);
// The turn `value` of the row `row` in degrees in 16.16, with the cosines and the sines of its turn and of its turn
// plus its skew (world_variable.c)
void world_angle_put(Reddo2dWorld *world, unsigned int row, embed_i32 value);
// The inverses of the mass and of the inertia of the row back at 0, as they come from its mask. The next read then
// takes them from the mask that the row has. A row with a ragdoll keeps them, as they come from its bones
// (world_variable.c)
void world_unweighed(Reddo2dWorld *world, unsigned int row);
// Each row with a parent joined with it. A row that changed gets its local values, and then a row whose parent changed
// gets its values of the room. Where `jumps` is 1, a row that goes with its parent has no way between its two places. A
// game with no parent runs nothing (world_tree.c)
void world_tree_followed(Reddo2dWorld *world, unsigned int jumps);
// The tables of the parents of the new row `row`, which has no parent (world_tree.c)
void world_tree_made(Reddo2dWorld *world, unsigned int row);
// The row `row` put into the parent `up`, with the values that it has as its local values. The pass comes first where a
// row above it changed, and `jumps` is that of the pass (world_tree.c)
void world_tree_placed(Reddo2dWorld *world, unsigned int row, unsigned int up, unsigned int jumps);
// The row `row` put into the parent `up`, or into none for REDDO2D_NONE. It keeps its place in the room, or its local
// values where `local` is 1. A row that is not in the world, and a parent that would close a ring, change nothing
// (world_tree.c)
void world_tree_parented(Reddo2dWorld *world, unsigned int row, unsigned int up, int local);
// The value `value` of the row `row` inside its parent, in the order of a Transform, and its write. A row with no
// parent reads and writes its value of the room (world_tree.c)
embed_i32 world_tree_local(const Reddo2dWorld *world, unsigned int row, unsigned int value);
void world_tree_local_put(Reddo2dWorld *world, unsigned int row, unsigned int value, embed_i32 number);
// the row at the top of the tree of the row `row`, itself where it has no parent (world_tree.c)
unsigned int world_tree_top(const Reddo2dWorld *world, unsigned int row);
// The rows that went taken out of the tables of the parents, with the new row of each parent. The pass comes before
// the flags lose the rows that went (world_tree.c)
void world_tree_compacted(Reddo2dWorld *world);
// the tables of the parents into `hash`, where the game can give an instance a parent (world_tree.c)
void world_tree_digest(Reddo2dWorld *world, Blake3 *hash);
// The rows of the table `rows` whose instance is in the world, moved to its start in their order. The answer is their
// count (world.c)
unsigned int world_column_kept(embed_u32 *rows, const embed_u32 *flags, unsigned int count);
// The row of a new instance of `object` at `x` and `y`, with the values of its object, and no event. The answer is
// REDDO2D_NONE where the table is full (world.c)
unsigned int world_made(Reddo2dWorld *world, unsigned int object, embed_i32 x, embed_i32 y);
// The row `row` put at the place `z` into the scene, with no way from the place before it (world.c)
void world_deep_put(Reddo2dWorld *world, unsigned int row, embed_i32 z);
// The create event of the new row `row`. The event of a row that is not active waits until it is active (world_tree.c)
void world_created_run(Reddo2dWorld *world, unsigned int row);
// The `active_self` of the row `row` itself written, 1 or 0. Then the row and each row below it follow, as
// world_active_followed does (world_tree.c)
void world_active_put(Reddo2dWorld *world, unsigned int row, int active);
// Whether the row `row` and each row below it are active, worked out from the `active_self` of each row above them. The
// counts of their objects follow. Then the create event of each row runs where it waited for this (world_tree.c)
void world_active_followed(Reddo2dWorld *world, unsigned int row);
// The row `row` gone from the world, with its destroy event. Then each row below it goes in the same way. A row that
// already went stays gone (world.c)
void world_gone(Reddo2dWorld *world, unsigned int row);
// The rows that went taken out of the tables, with the order of the rows kept (world.c)
void world_compacted(Reddo2dWorld *world);
// the place of the sprite of the terminated `name` among the sprites, REDDO2D_NONE where none has it (world.c)
unsigned int world_sprite_found(const Reddo2dWorld *world, const char *name);
// The first active row of `world` whose object is `object` or descends from it, REDDO2D_NONE where none (world_rule.c)
unsigned int world_first(const Reddo2dWorld *world, unsigned int object);
// Whether an instance that the action of the rule `rule` walks with the row `self` still follows an order
// (world_rule.c)
int world_rule_walks(const Reddo2dWorld *world, unsigned int rule, unsigned int self);
// the screen as it is at the start of a game, with each change at its end (world_screen.c)
void world_screen_begun(Reddo2dScreen *screen);
// the change of the action `action` begun on `screen` (world_screen.c)
void world_screen_put(Reddo2dScreen *screen, const Reddo2dAction *action);
// no picture over the room of `world` (world_picture.c)
void world_pictures_begun(Reddo2dWorld *world);
// The action of a picture of the rule `rule` done. `place` is the place that it names, across and down
// (world_picture.c)
void world_picture_put(Reddo2dWorld *world, unsigned int rule, const embed_i32 *place);
// each change of the pictures taken on by one step (world_picture.c)
void world_pictures_stepped(Reddo2dWorld *world);
// each change of `screen` taken on by one step (world_screen.c)
void world_screen_stepped(Reddo2dScreen *screen);
// The walk of the new row `row`, which has no side and no order (world_walk.c)
void world_walk_made(Reddo2dWorld *world, unsigned int row);
// The sprite `sprite` for the side of the row `row`: that of the same name with the end of the side. A sprite with
// no such end, and a row with no side, keep the sprite (world_walk.c)
unsigned int world_walk_sprite(const Reddo2dWorld *world, unsigned int row, unsigned int sprite);
// the row `row` turned to the side `facing`, where it does not keep its side (world_walk.c)
void world_walk_faced(Reddo2dWorld *world, unsigned int row, unsigned int facing);
// Whether a walk brings the row `row` to its place, or brought it there. Its cells then stop it, and not its mask,
// which can be larger than a cell (world_walk.c)
int world_walk_placed(const Reddo2dWorld *world, unsigned int row);
// whether the row `row` still follows an order (world_walk.c)
int world_walk_busy(const Reddo2dWorld *world, unsigned int row);
// The order `action` given to the row `row`. A walker with an order takes no other one, and it can turn
// (world_walk.c)
void world_walk_ordered(Reddo2dWorld *world, unsigned int row, const Reddo2dAction *action);
// the first `count` rows taken one step on along their orders (world_walk.c)
void world_walks_stepped(Reddo2dWorld *world, unsigned int count);
// The meetings of the first `count` rows that the walks of the step brought, with their rules (world_walk.c)
void world_walks_met(Reddo2dWorld *world, unsigned int count);
// The row `row` put down where it is, as a rule gave it a new place. Its walk begins its next cell there (world_walk.c)
void world_walk_put(Reddo2dWorld *world, unsigned int row);
// the next number of chance of the world, from 0 to below `most` (world_rule.c)
embed_u64 world_random(Reddo2dWorld *world, embed_u64 most);
// whether the frames of the row `row` stand still, as it is a walker that stands (world_walk.c)
int world_walk_still(const Reddo2dWorld *world, unsigned int row);
// the flags of `map` that close a side of a cell (world_walk.c)
void world_walk_flags(Reddo2dWorld *world, const Reddo2dMap *map);
// The value of the action or the condition `action` into `value`, from its source for the rows `self` and `other`. A
// number is its first value, or its wide one for a global variable. The value is in 47.16. The answer is 1, or 0 where
// the source names no instance (world_rule.c)
int world_sourced(const Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self, unsigned int other,
                  embed_i64 *value);
// the arrays of the game of `world` at their elements of the start (world_array.c)
void world_arrays_begun(Reddo2dWorld *world);
// The place of the element `element` among the items of the world. REDDO2D_NONE is for an index past its array, and for
// a pointer with no struct (world_array.c)
unsigned int world_element_found(const Reddo2dWorld *world, const Reddo2dElement *element);
// The order of two numbers, as reddo2d_number_compared gives it. Two texts go by their bytes (world_array.c)
int world_compared(const Reddo2dWorld *world, Reddo2dNumber one, Reddo2dNumber other);
// The value of the reference of the source `source` at the place `place`, with its element `element`, into `number`.
// The answer is 1, or 0 for an element that is not there (world_rule.c)
int world_referenced(const Reddo2dWorld *world, unsigned int source, unsigned int place, const Reddo2dElement *element,
                     Reddo2dNumber *number);
// whether the array of the place `array` has the number `number` (world_array.c)
int world_array_contains(const Reddo2dWorld *world, unsigned int array, Reddo2dNumber number);
// The action `action` on its array, with the number `number`. A push past REDDO2D_ITEMS changes nothing, and `refused`
// counts it (world_array.c)
void world_array_put(Reddo2dWorld *world, const Reddo2dAction *action, Reddo2dNumber number);
// The same as the number of a global variable, which has each of its digits (world_rule.c)
int world_number(const Reddo2dWorld *world, const Reddo2dAction *action, unsigned int self, unsigned int other,
                 Reddo2dNumber *number);
// The rules of the kind `kind` of the object of the row `row`, run with `row` as `self` (world_rule.c)
void world_kind_run(Reddo2dWorld *world, unsigned int row, unsigned int kind);
// whether each condition of the rule `rule` holds for the row `self`, REDDO2D_NONE for none (world_rule.c)
int world_rule_held(const Reddo2dWorld *world, unsigned int rule, unsigned int self);
// The rule `rule` of a step of a cutscene run for the row `self`. A step of a cutscene of no object runs as a rule of
// an event of the game (world_rule.c)
void world_rule_run(Reddo2dWorld *world, unsigned int rule, unsigned int self);
// A run of the cutscene `cutscene` with the row `self`, REDDO2D_NONE for none. A cutscene that runs for that row
// already does not start again (world_cutscene.c)
void world_cutscene_started(Reddo2dWorld *world, unsigned int cutscene, unsigned int self);
// each run that began with the cutscene `cutscene` ended (world_cutscene.c)
void world_cutscene_stopped(Reddo2dWorld *world, unsigned int cutscene);
// the count of the runs that began with the cutscene `cutscene` (world_cutscene.c)
unsigned int world_cutscene_number(const Reddo2dWorld *world, unsigned int cutscene);
// the dialog taken on by one step, and then each run of a cutscene, to its next wait or to its end (world_cutscene.c)
void world_cutscenes_run(Reddo2dWorld *world, const Reddo2dPads *pads);
// the names of the keys that a dialog takes, in the order of their bytes (world_dialog.c)
// whether a cutscene of `game` can open a dialog (world_dialog.c)
int world_dialog_has(const Reddo2dGame *game);
// The dialog of the step `rule` opened: 1, or 0 where another dialog is open. `kept` is 1 for a step that goes into the
// open one, and `follows` is 1 for a text whose next step does so (world_dialog.c)
int world_dialog_opened(Reddo2dWorld *world, unsigned int rule, int kept, int follows);
// the dialog closed, whatever it has (world_dialog.c)
void world_dialog_closed(Reddo2dWorld *world);
// the step of the cutscene that the answer of the menu of the rule `rule` goes to (world_dialog.c)
unsigned int world_dialog_branch(const Reddo2dWorld *world, unsigned int rule);
// the dialog taken on by one step with its keys and with `pads` (world_dialog.c)
void world_dialog_run(Reddo2dWorld *world, const Reddo2dPads *pads);
// The rules of the event `event` of the row `row` with the row `other`, with `row` as `self`. The answer is whether the
// conditions of one of them hold (world_rule.c)
int world_pair_run(Reddo2dWorld *world, unsigned int event, unsigned int row, unsigned int other);
// The rules of the event `event` of the game, with the pads `pads` for an event of a pad (world_rule.c)
void world_game_run(Reddo2dWorld *world, unsigned int event, const Reddo2dPads *pads);
// The tile rules of the object of the row `row` whose flags are among the words that it touches, with
// `row` as `self` (world_rule.c)
void world_tile_run(Reddo2dWorld *world, unsigned int row);
// Whether each map of `game` fits a room, and each type of each object names an object. The answer is REDDO2D_READ or
// one of two refusals. REDDO2D_NAME_UNKNOWN is for a type of no object, with the line of the object in `line_out`.
// REDDO2D_RANGE is for a map too large, or for an object that stands past 16.16, with its line (world_room.c)
unsigned int world_rooms_checked(const Reddo2dGame *game, const Reddo2dMap *const *maps, unsigned int *line_out);
// The room `room` entered: its size, its tiles, the flags of the tile rules, and its objects with their create
// events. Then the end of each instance of the room before it, with no destroy event (world_room.c)
void world_room_entered(Reddo2dWorld *world, unsigned int room);
void world_room_left(Reddo2dWorld *world);
// The ragdolls of `world` laid in `cell`, none of them in use. The world has its game and its sprites. The answer is 1,
// or 0 for a game with a ragdoll and no cell. Then the ragdolls in use into the digest `hash` (world_ragdoll.c)
int world_ragdolls_laid(Reddo2dWorld *world, void *cell);
void world_ragdolls_digest(const Reddo2dWorld *world, Blake3 *hash);
// A ragdoll for a new instance of `object`, where the object has one. The answer is its place, or REDDO2D_NONE where
// the object has none. The world has a ragdoll for each instance. The ragdoll of each row that went goes back. Each
// ragdoll moves one step toward the pose of its row (world_ragdoll.c)
unsigned int world_ragdoll_taken(Reddo2dWorld *world, unsigned int object);
void world_ragdolls_given(Reddo2dWorld *world);
void world_ragdolls_stepped(Reddo2dWorld *world, unsigned int count);
// Each ragdoll starts at the pose of its row, at rest, with the limits of its joints. Nothing steps (world_ragdoll.c)
void world_ragdolls_posed(Reddo2dWorld *world);
// The ragdoll of the row `row`, its targets and its planted feet moved by `x`, `y` in 16.16. Each point keeps its speed
// (world_ragdoll.c)
void world_ragdoll_carried(Reddo2dWorld *world, unsigned int row, embed_i64 x, embed_i64 y);
// The place across and down of the plant of the reach `reach` of the ragdoll `at`
static inline embed_i32 *world_plant(Reddo2dWorld *world, unsigned int at, unsigned int reach)
{
    return &world->plant_place[(((embed_word)at * world->ragdoll_reaches) + reach) * 2u];
}
// whether the reach `reach` of the ragdoll `at` has the mark `mark`, a REDDO2D_REACH_* bit
static inline int world_reach_marked(const Reddo2dWorld *world, unsigned int at, unsigned int reach, unsigned int mark)
{
    return (world->reach_marks[((embed_word)at * world->ragdoll_reaches) + reach] & mark) != 0u;
}
// the mark `mark` of the reach `reach` of the ragdoll `at` put where `on` is 1, else taken off
static inline void world_reach_mark_put(Reddo2dWorld *world, unsigned int at, unsigned int reach, unsigned int mark,
                                        int on)
{
    unsigned char *const marks = &world->reach_marks[((embed_word)at * world->ragdoll_reaches) + reach];
    // the marks of a reach fit a byte
    *marks = (unsigned char)((*marks & ~mark) | (on ? mark : 0u));
}
// The reaches of the rig of `live` on the targets of `ragdoll`, the ragdoll `at` of the row `row`, for one step. A
// limp row plants no foot (world_reach.c)
void world_ragdoll_reached(Reddo2dWorld *world, unsigned int row, unsigned int at, const Reddo2dLive *live,
                           PhysicsRagdoll *ragdoll, int limp);
// The impulse `x`, `y` in 16.16 on the row `row`, at the place of the row `other`, REDDO2D_NONE for the center of its
// mass. The impulse goes to the side that `other` faces, else to the side that `row` faces, and then it takes the turn
// of that row. The speed takes the impulse over the mass, and the spin takes its turn about the center over the
// inertia. The points of a ragdoll near the place take the speed once more (world_ragdoll.c)
void world_ragdoll_pushed(Reddo2dWorld *world, unsigned int row, unsigned int other, embed_i32 x, embed_i32 y);
// The ragdoll of the row `row` moved across by `x` in 16.16 with its row, where the ragdoll is limp. A limp row follows
// the root of its ragdoll, and thus a move of the row alone does not last. The move is the part of a push `asked` that
// the tiles let it make. The push is a contact. It stops the speed of each point against the push, also where the tiles
// let it make no move. Each point keeps the rest of its speed (world_ragdoll.c)
void world_ragdoll_moved(Reddo2dWorld *world, unsigned int row, embed_i32 x, embed_i32 asked);
// The part of the move across by `x` in 16.16 that each point of the limp ragdoll of the row `row` can make. A solid
// tile stops a point. A row with no limp ragdoll, or a room with no tiles, takes the whole move (world_ragdoll.c)
embed_i32 world_ragdoll_room(const Reddo2dWorld *world, unsigned int row, embed_i32 x);
// The place `x`, `y` of the room in 16.16 for one step of the target bone `bone` of an ik of the ragdoll of the row
// `row`. A row with no ragdoll, or a bone that is the target of no reach of its rig, takes nothing (world_reach.c)
void world_ragdoll_reach_set(Reddo2dWorld *world, unsigned int row, const char *bone, embed_i32 x, embed_i32 y);
// The place in the room in 16.16 into `place` of the end of the limb of the ik of the row `row` whose target is `bone`.
// The answer is 1, or 0 where the row has no ragdoll or no such reach (world_reach.c)
int world_ragdoll_end(const Reddo2dWorld *world, unsigned int row, const char *bone, embed_i32 *place);
// The box of the mask of the row `row` at the place `x`, `y` in 16.16. The mask takes the scale of the row and then its
// turn, and the box goes along the axes and holds each turned corner. A row with a scale of 0 has a box of no area. A
// row with no mask has a box of no size at its place (world_step.c)
PhysicsBox world_box(const Reddo2dWorld *world, unsigned int row, embed_i32 x, embed_i32 y);
// The box of the mask of the row `row` at its place, with its scale and no turn. The mass of a body comes from it, as a
// turn does not change a mass (world_step.c)
PhysicsBox world_box_still(const Reddo2dWorld *world, unsigned int row);
// The way `x`, `y` in 16.16 turned as the row `row` turns, into the two numbers at `out`, each kept inside 32 bits
// (world_step.c)
void world_turned(const Reddo2dWorld *world, unsigned int row, embed_i32 x, embed_i32 y, embed_i32 *out);
// The way `x`, `y` in 16.16 by the scale of the row `row` and then by its turn, into the two numbers at `out`, each
// kept inside 32 bits (world_step.c)
void world_way(const Reddo2dWorld *world, unsigned int row, embed_i32 x, embed_i32 y, embed_i32 *out);

#endif
