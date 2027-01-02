// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world.h: the world of a game, the instances of its objects as GameMaker runs them. The world keeps a table for each
// variable of an instance, at REDDO2D_INSTANCES rows, each number in 16.16.
//
// A step runs the systems in one order. The alarms come first, then the keys and the pads, and the step events. Then
// come the motion and the frames of the sprites, with their root motion. Then come the pushes of the pushboxes, the
// walls, the collisions, the tiles, and the events of the room and the view. Then the blend of each changed sprite
// starts, and each ragdoll moves toward its pose. Last, the step removes the instances that went, goes to the next
// room where a rule names one, and moves the view.
//
// A room is a map of the game, in the order of its `map` lines. Its size and its solid tiles are those of the map.
// Each object of its object layers whose type names an object comes as an instance. A move to another room ends
// each instance with no destroy event, as GameMaker ends the instances of a room that does not persist.
//
// The world reads the game and its maps, and it reads nothing else. The caller gives the sprites, the finished
// maps, the keys and the pads. The same inputs give the same steps, and the digest of a step shows it. The record of a
// world is the caller's, and the world takes no memory of its own (world.c, world_ragdoll.c)
#ifndef REDDO2D_WORLD_H
#define REDDO2D_WORLD_H
#include "../physics/physics.h"
#include "embed_dispatch_layout.h"
#include "game.h"
#include "live.h"
#include "map.h"
#include "pad.h"
#include "transform.h"

typedef struct Reddo2dWorldCfg Reddo2dWorldCfg;

// The keys that the events of a game can name, and the pairs of a collision in one step. Then the kinds of the
// events of an object. They are create, destroy, step and the eight alarms. Then they are the end of an animation,
// outside the room, outside the view, a tile, and the draw of the GUI
#define REDDO2D_KEYS 64u
#define REDDO2D_PAIRS 8192u
#define REDDO2D_WORLD_KINDS 16u
// the kind of the draw of the GUI among the runs of an object, the last of them
#define REDDO2D_WORLD_DRAW_GUI                                                                                         \
    (REDDO2D_EVENT_DRAW_GUI - REDDO2D_EVENT_ANIMATION_END + REDDO2D_EVENT_ALARM + REDDO2D_ALARMS)
_Static_assert(REDDO2D_WORLD_DRAW_GUI == (REDDO2D_WORLD_KINDS - 1u), "the draw of the GUI must be the last kind");

// the bytes of a digest of a world
#define REDDO2D_DIGEST_BYTES 32u

// The steps of the blend of the live limbs of an instance after a change of its sprite. The limbs go from the pose of
// the last sprite to the pose of the new sprite in these steps, 50 ms at 60 steps a second
#define REDDO2D_BLEND_TICKS 6

// The reach of an impulse from the place of `other`, in
// which a point takes the whole impulse. A point past it takes half
#define REDDO2D_IMPULSE_REACH REDDO2D_FIXED(12)
_Static_assert(REDDO2D_LIVE_POINTS <= PHYSICS_POINTS, "a ragdoll of the world must hold each point of a rig");
_Static_assert(REDDO2D_LIVE_REACHES <= PHYSICS_REACHES, "a ragdoll of the world must take each reach of a rig");

// The bits of a ragdoll at the last step: a strength of 0, a face back across, and a body upside down. Then those of a
// reach: an action set its place for the next step, and its foot stays at its plant
#define REDDO2D_RAGDOLL_LIMP 1u
#define REDDO2D_RAGDOLL_ACROSS 2u
#define REDDO2D_RAGDOLL_DOWN 4u
#define REDDO2D_REACH_SET 1u
#define REDDO2D_REACH_PLANTED 2u

// A ragdoll of a step: its row, its place among the ragdolls, and the live limbs of its sprite
typedef struct
{
    unsigned int row;
    unsigned int at;
    const Reddo2dLive *live;
} Reddo2dRagdollRow;

// The bits of the flags of an instance: it is in the world, it draws, and the solid tiles stop it
#define REDDO2D_ALIVE 1u
#define REDDO2D_VISIBLE 2u
#define REDDO2D_SOLID 4u
// the bit of an instance that the bottom of a solid tile stopped in its last step
#define REDDO2D_LANDED 8u
// The bits of an instance that is not active, as Unity has them. The first is on where its own `active_self` is false.
// The second is on where that bit is on in the instance or in one above it. The third is on while its create event
// waits for the first time that the instance is active. Such an instance stays in the world. It runs no event, it does
// not move, it touches nothing, and it does not draw
#define REDDO2D_INACTIVE_SELF 16u
#define REDDO2D_INACTIVE 32u
#define REDDO2D_UNCREATED 64u
// whether an instance with the flags `flags_` is in the world and active
#define REDDO2D_ACTIVE(flags_) (((flags_) & (REDDO2D_ALIVE | REDDO2D_INACTIVE)) == REDDO2D_ALIVE)

// A sprite of a game as the caller gives it: its name, `<atlas>.<region>`, and the count of its frames. Then the
// frames that one step moves at an image speed of 1, in 16.16. Then the box of its first frame from its origin, in
// 16.16, without its right and bottom edges. Last, the root motion: for each frame, the place across of its root and
// of the root of the next frame, in 16.16. It is EMBED_NULL where the sprite has none.
//
// Then come the live limbs of the sprite, EMBED_NULL for a sprite of pixels. Last is the place of each frame among the
// frames of its live limbs. The caller gives the sprites in the order of their names
typedef struct
{
    char name[REDDO2D_CHAIN_BYTES];
    unsigned int frames;
    embed_i32 speed;
    embed_i32 left;
    embed_i32 top;
    embed_i32 right;
    embed_i32 bottom;
    const embed_i32 (*root)[2];
    const Reddo2dLive *live;
    const unsigned int *live_frame;
} Reddo2dSprite;

// The first rule of a run of rules and the rule after its last, empty where both are the same
typedef struct
{
    unsigned short first;
    unsigned short end;
} Reddo2dRun;

_Static_assert(REDDO2D_RULES <= 65535u, "the place of a rule must fit a run");

// A place in a cutscene: the cutscene and the step that comes next
typedef struct
{
    unsigned int cutscene;
    unsigned int step;
} Reddo2dCutscenePlace;

// The values of the walk of an instance, each a table of the rows. They are the side that it looks to, its speed
// in 16.16, and what it does, a code of REDDO2D_WALK_GOES or REDDO2D_WALK_JUMPS. Then come the place that it goes to,
// the direction of its order, and the cells left of it. The object of the order follows, and whether a closed way ends
// it.
//
// Then come whether it keeps its side, and whether the frames go on while it walks and while it stands. Last are the
// steps left of a jump, the steps to its top, and the place into the scene that it began at. The meetings of the walker
// come after them, as marks: an order to interact, an arrival, and 1 more than the side of a closed way
#define REDDO2D_WALK_FACING 0u
#define REDDO2D_WALK_SPEED 1u
#define REDDO2D_WALK_MOVING 2u
#define REDDO2D_WALK_TO_X 3u
#define REDDO2D_WALK_TO_Y 4u
#define REDDO2D_WALK_WAY 5u
#define REDDO2D_WALK_LEFT 6u
#define REDDO2D_WALK_OBJECT 7u
#define REDDO2D_WALK_SKIPS 8u
#define REDDO2D_WALK_FIXED 9u
#define REDDO2D_WALK_ANIMATED 10u
#define REDDO2D_WALK_MARKS 11u
#define REDDO2D_WALK_COUNT 12u
#define REDDO2D_WALK_PEAK 13u
#define REDDO2D_WALK_GROUND 14u
#define REDDO2D_WALK_MEETS 15u
#define REDDO2D_WALK_VALUES 16u
#define REDDO2D_WALK_GOES 1
#define REDDO2D_WALK_JUMPS 2

// The whole screen: its brightness from 0 to 255 in 16.16, the end that it goes to, and the steps left. Then come the
// red, the green, the blue and the gray of its tint, with their ends and the steps left. Then come the color of a flash
// with no alpha, its alpha from 0 to 255 in 16.16, and its steps left.
//
// Last is the shake. That is the pixels that the picture goes to the right, in 16.16, now and a step before. Its power,
// its speed and its steps left follow, and 1 or -1 for the way that it swings. The weather comes after it: its kind,
// its power from 0 to 9 in 16.16, the end that the power goes to, and the steps left
typedef struct
{
    embed_i32 brightness;
    embed_i32 brightness_end;
    embed_i32 brightness_left;
    embed_i32 tone[4];
    embed_i32 tone_end[4];
    embed_i32 tone_left;
    embed_u32 flash_color;
    embed_i32 flash;
    embed_i32 flash_left;
    embed_i32 shake;
    embed_i32 shake_previous;
    embed_i32 shake_power;
    embed_i32 shake_speed;
    embed_i32 shake_left;
    embed_i32 shake_way;
    unsigned int weather;
    embed_i32 weather_power;
    embed_i32 weather_end;
    embed_i32 weather_left;
} Reddo2dScreen;

// A sound that a step of the world starts or changes: its kind, a code of REDDO2D_AUDIO_*, its deck, and the sound of a
// play. Then its volume, its pitch and its balance, in 16.16, and the steps of its fade
typedef struct
{
    unsigned int kind;
    unsigned int deck;
    unsigned int sound;
    embed_i32 volume;
    embed_i32 pitch;
    embed_i32 balance;
    embed_i32 steps;
} Reddo2dSoundOrder;

// The parts of a picture that change by themselves: its place, its scale, its opacity and its tint. Then come the
// places of their values. Those are the place and the scale across and down, the opacity, and the four parts of the
// tint
#define REDDO2D_PICTURE_PARTS 4u
#define REDDO2D_PICTURE_X 0u
#define REDDO2D_PICTURE_Y 1u
#define REDDO2D_PICTURE_XSCALE 2u
#define REDDO2D_PICTURE_YSCALE 3u
#define REDDO2D_PICTURE_ALPHA 4u
#define REDDO2D_PICTURE_TONE 5u
#define REDDO2D_PICTURE_VALUES 9u

// A picture over the room: the place of its sprite, REDDO2D_NONE for none, its blend and its origin. Then come its
// values, each in 16.16, with their starts and their ends. Each part has its steps, the steps that it took, and its
// ease. Last are its angle in degrees, and the degrees that each step adds to it
typedef struct
{
    unsigned int sprite;
    unsigned int blend;
    unsigned int origin;
    embed_i32 value[REDDO2D_PICTURE_VALUES];
    embed_i32 start[REDDO2D_PICTURE_VALUES];
    embed_i32 end[REDDO2D_PICTURE_VALUES];
    embed_i32 steps[REDDO2D_PICTURE_PARTS];
    embed_i32 done[REDDO2D_PICTURE_PARTS];
    unsigned int ease[REDDO2D_PICTURE_PARTS];
    embed_i32 angle;
    embed_i32 turn;
} Reddo2dPicture;

// The keys that a dialog takes
#define REDDO2D_DIALOG_KEYS 7u

// The dialog of a world. It holds the steps of the world that a wait inside its text still takes, in 47.16. Then come
// the rules of its text, its menu and its number, each REDDO2D_NONE where it has none.
//
// Then come the next byte of the text and the count of the marks that show. Then come the characters of one second and
// those due, in 16.16. `held` is 1 where the text waits for the player, `whole` where all of it shows, and `passes`
// where it does not wait at its end. `follows` is 1 where a menu or a number comes next.
//
// Then come the choices of the menu, whether it has a branch for no choice, and the choice or the digit that is on. A
// menu that the player left has the choice REDDO2D_NONE. Last are the digits as one number, the steps since it opened,
// and 1 where it has its answer
typedef struct
{
    embed_i64 hold;
    unsigned int text;
    unsigned int menu;
    unsigned int input;
    unsigned int at;
    unsigned int shown;
    embed_i32 rate;
    embed_i32 due;
    unsigned int held;
    unsigned int whole;
    unsigned int passes;
    unsigned int follows;
    unsigned int choices;
    unsigned int cancels;
    unsigned int chosen;
    embed_u32 value;
    unsigned int age;
    unsigned int done;
    unsigned int none;
} Reddo2dDialog;

// what a run of a cutscene has of the dialog: nothing, a dialog that it waits for, or one that its next step goes into
#define REDDO2D_RUN_FREE 0u
#define REDDO2D_RUN_WAITS 1u
#define REDDO2D_RUN_KEEPS 2u

// the elements of an array among the items of the world: the place of the first and their count
typedef struct
{
    unsigned int first;
    unsigned int count;
} Reddo2dArrayRun;

// A run of a cutscene. It holds the serial of the instance that is its `self`, REDDO2D_NONE for none. Then it holds the
// steps of the world that it still waits, in 47.16, and what it has of the dialog. `walk` is the rule of a
// walk that it waits for plus 1, 0 for none. Last are the places of the `depth`
// cutscenes that it is in, each called by the one before it
typedef struct
{
    unsigned int self;
    unsigned int depth;
    embed_i64 wait;
    unsigned int dialog;
    unsigned int walk;
    Reddo2dCutscenePlace place[REDDO2D_CUTSCENE_CALLS];
} Reddo2dCutsceneRun;

// A world. It holds its game, its sprites, its maps, and the tiles of its room, EMBED_NULL where none. Then its
// instances, a table for each variable, with the count of the instances and the serial of the next. An instance also
// keeps its place, its sprite and its image index before the step. The blend of its live limbs keeps the sprite and the
// image index that it starts from, and the steps left. An instance that the game places at its start keeps the place of
// its placement for an editor, and REDDO2D_NONE stands for each other instance.
//
// The turn of the sprite of an instance is in degrees in 16.16. Its cosine and its sine are in 16.16 too, and the
// write of the turn works out the two.
//
// The strength, the damping and the tone of the ragdoll of an instance come next. Then come its
// angle and its spin, and its inverse mass and inverse inertia, as includes/reddo/physics gives them. Last is the place
// of its ragdoll, REDDO2D_NONE for none.
//
// The ragdolls follow, in one cell of the caller that reddo2d_world_begun lays. `ragdolls_count` is their count, one
// for each instance that the world can have, or 0 for a game with none. Each has room for `ragdoll_points` points and
// `ragdoll_reaches` reaches, the most of the sprites. `ragdoll_used` is 1 for a ragdoll in use, and `ragdoll_marks`
// holds its REDDO2D_RAGDOLL_* bits at the last step. Then come the live limbs that each one has its points from, and
// the inertia of its pose at the last step. A ragdoll whose sprite has other live limbs starts again at the pose of its
// sprite.
//
// Each ragdoll then keeps the place of each reach that an action sets for the next step, and the place of each planted
// foot. Each is a place across and a place down. `reach_marks` holds the REDDO2D_REACH_* bits of each reach. Last are
// the rows of the ragdolls of a step.
//
// Then the view, with its place and its size before the step, the room and the step. The sounds that the step plays
// come next, in their order, REDDO2D_SOUNDS_PLAYED at most. Last are the keys, and what the world works out once from
// its game. That is the objects that each object descends from, and the rules of each kind of each object.
//
// `pictures` is the count of the pictures up to the last one that showed, and `pictures_changed` counts their changes.
// `walks` is 1 where an instance of the game can walk from cell to cell, and the digest then holds the walks. `turns`
// is 1 where the game can turn an instance, and the digest then holds the turns.
//
// Then come the parents of the instances. `nested` is 1 where the game can give an instance a parent. The pass over
// the parents then runs, and the digest holds these tables. `parent` is the row of the parent, REDDO2D_NONE for none,
// and `children` is the count of the rows whose parent a row is. The skew of a row follows, in degrees in 16.16. Then
// come the cosine and the sine of its turn plus its skew, the way of the image down.
//
// `local` is the Transform of a row inside its parent, and `passed` is that of each row in the room at the last pass
// (transform.h, world_tree.c). Last are the tables that one pass needs
typedef struct
{
    const Reddo2dGame *game;
    const Reddo2dSprite *sprites;
    unsigned int sprites_count;
    const Reddo2dMap *const *maps;
    const PhysicsTiles *tiles;
    unsigned int count;
    unsigned int serial;
    unsigned int refused;
    unsigned int object[REDDO2D_INSTANCES];
    unsigned int id[REDDO2D_INSTANCES];
    unsigned int placement[REDDO2D_INSTANCES];
    unsigned int flags[REDDO2D_INSTANCES];
    embed_i32 x[REDDO2D_INSTANCES];
    embed_i32 y[REDDO2D_INSTANCES];
    embed_i32 xprevious[REDDO2D_INSTANCES];
    embed_i32 yprevious[REDDO2D_INSTANCES];
    embed_i32 hspeed[REDDO2D_INSTANCES];
    embed_i32 vspeed[REDDO2D_INSTANCES];
    embed_i32 gravity[REDDO2D_INSTANCES];
    embed_i32 gravity_direction[REDDO2D_INSTANCES];
    embed_i32 gravity_x[REDDO2D_INSTANCES];
    embed_i32 gravity_y[REDDO2D_INSTANCES];
    embed_i32 friction[REDDO2D_INSTANCES];
    unsigned int sprite[REDDO2D_INSTANCES];
    unsigned int mask[REDDO2D_INSTANCES]; // NOSONAR
    embed_i32 image_index[REDDO2D_INSTANCES];
    unsigned int sprite_previous[REDDO2D_INSTANCES];
    embed_i32 image_index_previous[REDDO2D_INSTANCES];
    unsigned int blend_sprite[REDDO2D_INSTANCES];
    embed_i32 blend_index[REDDO2D_INSTANCES];
    embed_i32 blend_ticks[REDDO2D_INSTANCES];
    embed_i32 image_speed[REDDO2D_INSTANCES];
    embed_i32 image_xscale[REDDO2D_INSTANCES];
    embed_i32 image_yscale[REDDO2D_INSTANCES];
    embed_i32 image_angle[REDDO2D_INSTANCES];
    embed_i32 turn_cosine[REDDO2D_INSTANCES];
    embed_i32 turn_sine[REDDO2D_INSTANCES];
    embed_i32 image_alpha[REDDO2D_INSTANCES];
    embed_i32 depth[REDDO2D_INSTANCES];
    embed_i32 z[REDDO2D_INSTANCES];
    embed_i32 zprevious[REDDO2D_INSTANCES];
    embed_i32 zpassed[REDDO2D_INSTANCES];
    unsigned int deep;
    embed_i32 strength[REDDO2D_INSTANCES];
    embed_i32 damping[REDDO2D_INSTANCES];
    embed_i32 tone[REDDO2D_INSTANCES];
    embed_i32 phy_rotation[REDDO2D_INSTANCES];
    embed_i32 phy_angular_velocity[REDDO2D_INSTANCES];
    embed_i32 inverse_mass[REDDO2D_INSTANCES];
    embed_i32 inverse_inertia[REDDO2D_INSTANCES];
    unsigned int ragdoll[REDDO2D_INSTANCES];
    unsigned int ragdolls_count;
    unsigned int ragdoll_points;
    unsigned int ragdoll_reaches;
    PhysicsRagdoll *ragdolls;
    unsigned char *ragdoll_used;
    unsigned char *ragdoll_marks;
    const Reddo2dLive **ragdoll_live;
    embed_i64 *ragdoll_inertia;
    embed_i32 *reach_place;
    embed_i32 *plant_place;
    unsigned char *reach_marks;
    Reddo2dRagdollRow *ragdoll_rows;
    embed_i32 alarm[REDDO2D_ALARMS][REDDO2D_INSTANCES];
    embed_i32 variable[REDDO2D_VARIABLES][REDDO2D_INSTANCES];
    Reddo2dNumber global[REDDO2D_GLOBALS];
    Reddo2dArrayRun array[REDDO2D_ARRAYS];
    Reddo2dNumber item[REDDO2D_ITEMS];
    unsigned int items;
    embed_i32 walk[REDDO2D_WALK_VALUES][REDDO2D_INSTANCES];
    unsigned int walk_flag[REDDO2D_FACINGS];
    // the flag of a counter, which an interaction goes over
    unsigned int walk_counter;
    unsigned int walks;
    // whether a rule takes a number of chance
    unsigned int chances;
    embed_u32 random;
    Reddo2dScreen screen;
    Reddo2dPicture picture[REDDO2D_PICTURES];
    unsigned int pictures;
    embed_u32 pictures_changed;
    Reddo2dCutsceneRun cutscene[REDDO2D_CUTSCENE_RUNS];
    unsigned int cutscenes;
    Reddo2dDialog dialog;
    unsigned int dialog_key[REDDO2D_DIALOG_KEYS];
    embed_i32 view_x;
    embed_i32 view_y;
    embed_i32 view_xprevious;
    embed_i32 view_yprevious;
    embed_i32 view_width;
    embed_i32 view_height;
    embed_i32 view_wprevious;
    embed_i32 view_hprevious;
    embed_i32 layer_x[REDDO2D_MAP_LAYERS];
    embed_i32 layer_y[REDDO2D_MAP_LAYERS];
    embed_i32 layer_xprevious[REDDO2D_MAP_LAYERS];
    embed_i32 layer_yprevious[REDDO2D_MAP_LAYERS];
    embed_i32 layer_hspeed[REDDO2D_MAP_LAYERS];
    embed_i32 layer_vspeed[REDDO2D_MAP_LAYERS];
    unsigned int view_follow;
    embed_i32 room_width;
    embed_i32 room_height;
    unsigned int room;
    unsigned int room_next;
    unsigned int ended;
    unsigned long long step;
    unsigned int sounds_played;
    Reddo2dSoundOrder sound_played[REDDO2D_SOUNDS_PLAYED];
    unsigned int keys;
    char key[REDDO2D_KEYS][REDDO2D_CHAIN_BYTES];
    embed_u64 key_down;
    embed_u64 key_pressed;
    embed_u64 key_released;
    unsigned int number[REDDO2D_OBJECTS];
    embed_u32 kin[REDDO2D_OBJECTS][REDDO2D_OBJECTS / 32u];
    Reddo2dRun runs[REDDO2D_OBJECTS][REDDO2D_WORLD_KINDS];
    unsigned int object_sprite[REDDO2D_OBJECTS];
    unsigned int object_mask[REDDO2D_OBJECTS];
    unsigned int rule_sprite[REDDO2D_RULES];
    unsigned int rule_key[REDDO2D_RULES];
    unsigned int rule_flag[REDDO2D_RULES];
    unsigned int rule_layer[REDDO2D_RULES];
    embed_u32 touched[REDDO2D_INSTANCES][REDDO2D_MAP_FLAG_WORDS];
    PhysicsBox boxes[REDDO2D_INSTANCES];
    PhysicsBox boxes_spare[REDDO2D_INSTANCES];
    PhysicsPair pairs[REDDO2D_PAIRS];
    unsigned int turns;
    unsigned int nested;
    unsigned int parent[REDDO2D_INSTANCES];
    unsigned int children[REDDO2D_INSTANCES];
    embed_i32 image_shear[REDDO2D_INSTANCES];
    embed_i32 rise_cosine[REDDO2D_INSTANCES];
    embed_i32 rise_sine[REDDO2D_INSTANCES];
    embed_i32 local[REDDO2D_TRANSFORM_VALUES][REDDO2D_INSTANCES];
    embed_i32 passed[REDDO2D_TRANSFORM_VALUES][REDDO2D_INSTANCES];
    unsigned int tree_rows[REDDO2D_INSTANCES];
    unsigned char tree_done[REDDO2D_INSTANCES];
} Reddo2dWorld;

// The world `world` begun from `game` and its `sprites_count` sprites `sprites`. The world works out what it needs
// from the game once. Its first room is the first of `maps`, the finished maps of the game in its order, which the
// caller keeps while the world lasts. With no maps, the room has the tiles `tiles`, EMBED_NULL for none, and is
// `room_width` by `room_height` pixels. Both at 0 give the size of the view.
//
// Then each instance of the start comes with its create event, and then each object of the first room. Last, the
// create event of the game runs. The answer is REDDO2D_READ, or one of these refusals:
// - REDDO2D_TABLE_FULL for more keys than REDDO2D_KEYS.
// - REDDO2D_NAME_UNKNOWN for an object of a map whose type names no object.
// - REDDO2D_NO_CELL for a game with a ragdoll and no `ragdoll_cell` of reddo2d_world_ragdoll_bytes.
// - REDDO2D_RANGE for a map past 32767 pixels across or down, or an object of an isometric map that stands past 16.16.
//
// The line of the object of a refusal in its map goes into `line_out`, where it is not EMBED_NULL
unsigned int reddo2d_world_begun(const Reddo2dWorldCfg *args);
// The bytes of the cell of the ragdolls of a world of `game` with its `sprites_count` sprites `sprites`, or 0 for a
// game where no object has a ragdoll. The cell starts at a multiple of 8 and lasts as long as the world
unsigned long long reddo2d_world_ragdoll_bytes(const Reddo2dWorldCfg *args);
// The key `name` down where `down` is 1, else up. The next step sees the press or the release
void reddo2d_world_keyed(const Reddo2dWorldCfg *args);
// One step of `world`, with the pads `pads`, EMBED_NULL where none. The answer is 1 where the game ended, else 0
unsigned int reddo2d_world_stepped(const Reddo2dWorldCfg *args);
// An instance of `object` at `x` and `y` in 16.16, with its create event. The answer is its row, or REDDO2D_NONE
// where the table of instances is full, which `refused` counts
unsigned int reddo2d_world_created(const Reddo2dWorldCfg *args);
// The digest of `world_read`, from the instances, the view, the room, the ragdolls and the step, into `digest_out`. The
// turns of the instances join it where the game can turn an instance. The size of the view joins it where a rule
// changes that size
void reddo2d_world_digest(const Reddo2dWorldCfg *args);
// Whether each condition of the rule `rule` holds in `world_read` for the row `row` as `self`, REDDO2D_NONE for no
// instance. The answer is 1 where they hold, else 0. The call changes nothing, as the draw of the GUI reads it
unsigned int reddo2d_world_held(const Reddo2dWorldCfg *args);
// the value of the variable `variable` of the row `row` of `world_read`, in 16.16
embed_i32 reddo2d_world_value(const Reddo2dWorldCfg *args);
// The value of the action of the rule `rule` into `value_out`, from its source with the row `row` as `self`.
// The answer is 1, or 0 where its source names no instance in the world. The call changes nothing
unsigned int reddo2d_world_sourced(const Reddo2dWorldCfg *args);
// The value of the reference `source`, `place` and `element` of `world_read` into `value_out`. The answer is 1, or 0
// and the number 0 for an element that is not there
unsigned int reddo2d_world_referenced(const Reddo2dWorldCfg *args);
// The box of the mask of the row `row` of `world_read` at the place `x`, `y` in 16.16, into `box_out`, as the
// collisions take it. The mask takes its scale and then its turn, and the box holds each turned corner
void reddo2d_world_boxed(const Reddo2dWorldCfg *args);
// Each ragdoll of `world` at the pose of its instance, at rest, with the limits of its joints. The call steps nothing.
// Thus the editor of a game draws the bodies of a world that does not step
void reddo2d_world_posed(const Reddo2dWorldCfg *args);
// The value `value` in 16.16 put into the variable `variable` of the row `row`, as an editor of a game that plays does.
// A new place is a jump: the place before the step goes along, and no frame draws the way. The ragdoll of the row and
// its planted feet go along whole, and each point keeps its speed. A row past the instances changes nothing
void reddo2d_world_put(const Reddo2dWorldCfg *args);

struct Reddo2dWorldCfg
{
    Reddo2dWorld *world;
    const Reddo2dWorld *world_read;
    const Reddo2dGame *game;
    const Reddo2dSprite *sprites;
    unsigned int sprites_count;
    void *ragdoll_cell;
    const Reddo2dMap *const *maps;
    const PhysicsTiles *tiles;
    unsigned int room_width;
    unsigned int room_height;
    const char *name;
    unsigned int down;
    const Reddo2dPads *pads;
    unsigned int object;
    embed_i32 x;
    embed_i32 y;
    unsigned char *digest_out;
    unsigned int *line_out;
    unsigned int rule;
    unsigned int row;
    unsigned int variable;
    embed_i32 value;
    Reddo2dNumber *value_out;
    // a reference of a text: its source, its place and its element, as a mark has them
    unsigned int source;
    unsigned int place;
    const Reddo2dElement *element;
    PhysicsBox *box_out;
    // the start of the numbers of chance, and 0 takes the same one each time
    unsigned int chance;
};

typedef struct
{
    unsigned int (*begun)(const Reddo2dWorldCfg *args);
    unsigned long long (*ragdoll_bytes)(const Reddo2dWorldCfg *args);
    void (*keyed)(const Reddo2dWorldCfg *args);
    unsigned int (*stepped)(const Reddo2dWorldCfg *args);
    unsigned int (*created)(const Reddo2dWorldCfg *args);
    void (*digest)(const Reddo2dWorldCfg *args);
    unsigned int (*held)(const Reddo2dWorldCfg *args);
    embed_i32 (*value)(const Reddo2dWorldCfg *args);
    unsigned int (*sourced)(const Reddo2dWorldCfg *args);
    unsigned int (*referenced)(const Reddo2dWorldCfg *args);
    void (*boxed)(const Reddo2dWorldCfg *args);
    void (*posed)(const Reddo2dWorldCfg *args);
    void (*put)(const Reddo2dWorldCfg *args);
} Reddo2dWorldNs;
EMBED_TABLE_LAYOUT(Reddo2dWorldNs, begun, ragdoll_bytes, keyed, stepped, created, digest, held, value, sourced,
                   referenced, boxed, posed, put);
EMBED_TABLE_STORAGE Reddo2dWorldNs reddo2d_world EMBED_UNUSED = {
    .begun = reddo2d_world_begun,
    .ragdoll_bytes = reddo2d_world_ragdoll_bytes,
    .keyed = reddo2d_world_keyed,
    .stepped = reddo2d_world_stepped,
    .created = reddo2d_world_created,
    .digest = reddo2d_world_digest,
    .held = reddo2d_world_held,
    .value = reddo2d_world_value,
    .sourced = reddo2d_world_sourced,
    .referenced = reddo2d_world_referenced,
    .boxed = reddo2d_world_boxed,
    .posed = reddo2d_world_posed,
    .put = reddo2d_world_put,
};

#endif
