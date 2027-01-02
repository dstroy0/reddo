// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// armature_convert_internal.h: what the parts of the conversion of an armature share (armature_convert.h). They are the
// read of the tree, the write of the JSON, the meshes, and the parts for the skins and the animations
#ifndef REDDO2D_ARMATURE_CONVERT_INTERNAL_H
#define REDDO2D_ARMATURE_CONVERT_INTERNAL_H
#include "armature_convert.h"
#include "json_text_internal.h"

// the types of a display, in the order of the runtime of DragonBones
#define ARMATURE_IMAGE 0u
#define ARMATURE_CHILD 1u
#define ARMATURE_MESH 2u
#define ARMATURE_BOX 3u
#define ARMATURE_PATH 4u
#define ARMATURE_TYPES 5u

// the bytes of the key of a display at most, with the number that tells it from another one of its name
#define ARMATURE_KEY_BYTES (REDDO2D_CHAIN_BYTES + 16u)

// How a bone goes to Spine. One of NONE has its own values, and so does one of PLAIN, which takes the scale of its
// parent. One of LEAN takes no scale from its parent, and its turn alone is another one.
//
// The last two are the bones of an IK of two bones. The IK of Spine moves only bones that take the scale of their
// parent. The second bone is one of WHOLE, with a local pose for that scale. The first one is one of FIRST. It keeps
// its own values under a helper bone, which has its place and takes the lean of the parent
#define ARMATURE_BENT_NONE 0u
#define ARMATURE_BENT_PLAIN 1u
#define ARMATURE_BENT_LEAN 2u
#define ARMATURE_BENT_WHOLE 3u
#define ARMATURE_BENT_FIRST 4u

// the end of the name of a helper bone
#define ARMATURE_HELPER_END "-ik-parent"

// A transform of DragonBones: its place, its turn and its skew in degrees, and its two scales. Its y is down
typedef struct
{
    double x;
    double y;
    double turn;
    double skew;
    double scale_x;
    double scale_y;
} ArmatureTransform;

// a matrix of DragonBones, as a list of the file gives it: a and b are its x axis, c and d its y axis
typedef struct
{
    double a;
    double b;
    double c;
    double d;
    double x;
    double y;
} ArmatureMatrix;

// an event of an animation: the place of the animation and the frame of the event, its number, its name and its string
typedef struct
{
    unsigned int animation;
    unsigned int number;
    double frame;
    StatementWord name;
    StatementWord text;
} ArmatureEvent;

// a slot of the armature with its place in the draw order
typedef struct
{
    double order;
    unsigned int node;
} ArmatureSlot;

// an IK: its node, its first bone, its second one, REDDO2D_NONE for an IK of one bone, and its target
typedef struct
{
    unsigned int node;
    unsigned int first;
    unsigned int tip;
    unsigned int goal;
} ArmatureIk;

// A conversion: its caller, its tree, the tree of its atlas, and its output with its notes. `atlas` is EMBED_NULL for
// none. `armature` and `skin` are the nodes of the armature and of its default skin. `comma` is 1 where the next value
// of the JSON needs a comma before it.
//
// `rate` is the count of the frames of a second. `length` is the count of the frames of the animation in work, and
// `end` is the last frame with a key of it. `loops` is 1 for an animation that goes on.
//
// Then come the bones: `bones` has the node of each in the order of the file, and `parents` the place of its parent.
// `placed` has the bones in the order of the output, a parent before its children, and `places` the place of each
// there. `rooted` is 1 where the output has one more bone before them, as the armature has more than one root.
//
// Then come the slots, and the events in the order of their animations and frames. `bent` is how a bone differs from
// Spine, one of ARMATURE_BENT_*, and `setups` has the setup pose of such a bone. `bases` has the setup pose of each
// bone in the file. `turns` and `scales` are 1 for a bone that takes the turn and the scale of its parent. `iks` has
// the IK of the armature. `motion` is that of the animation in work
typedef struct
{
    const Reddo2dArmatureConvertCfg *args;
    const JsonTree *tree;
    const JsonTree *atlas;
    VerbaLinea *out;
    Reddo2dShadow *notes;
    unsigned int armature;
    unsigned int skin;
    unsigned int comma;
    double rate;
    double length;
    double end;
    unsigned int loops;
    unsigned int bones_count;
    unsigned int rooted;
    unsigned int bones[REDDO2D_BONES];
    unsigned int parents[REDDO2D_BONES];
    unsigned int placed[REDDO2D_BONES];
    unsigned int places[REDDO2D_BONES];
    unsigned int slots_count;
    ArmatureSlot slots[REDDO2D_SLOTS];
    ArmatureEvent *events;
    unsigned int events_count;
    unsigned int bent[REDDO2D_BONES];
    ArmatureTransform bases[REDDO2D_BONES];
    unsigned int turns[REDDO2D_BONES];
    unsigned int scales[REDDO2D_BONES];
    unsigned int iks_count;
    ArmatureIk iks[REDDO2D_CONSTRAINTS];
    ArmatureTransform setups[REDDO2D_BONES];
    struct ArmatureMotion *motion;
} Armature;

// The numbers of a mesh. `points` has x and y of each vertex. `weights` has the count of the bones of each vertex, and
// then the place and the weight of each bone. `poses` has a bone and its matrix for each bone of the mesh.
//
// `own` is the matrix of the display, and `slot` that of the slot. `moved` is the count of the points of the output,
// one for each weight. The cell of the lists begins at `cell`
typedef struct
{
    double *cell;
    double *points;
    double *weights;
    double *poses;
    unsigned int points_count;
    unsigned int weights_count;
    unsigned int poses_count;
    unsigned int moved;
    ArmatureMatrix own;
    ArmatureMatrix slot;
} ArmatureMesh;

// The member `key` of the object at `at` of `tree`: its text, empty for none, its number, or its truth. The text
// `false` and the number 0 are not true. `other` is the answer for no member and for `null`
StatementWord armature_text(const JsonTree *tree, unsigned int at, const char *key);
double armature_number(const JsonTree *tree, unsigned int at, const char *key, double other);
int armature_truth(const JsonTree *tree, unsigned int at, const char *key, int other);
// 1 where the two words are the same
int armature_same(StatementWord one, StatementWord other);
// The first child of the list or the object `key` in the object at `at`, and the node after its last child into `end`.
// The two are the same for no such member
unsigned int armature_first(const JsonTree *tree, unsigned int at, const char *key, unsigned int *end);
// the item of the list `key` in the object at `at` whose name is `name`, REDDO2D_NONE for none
unsigned int armature_named(const JsonTree *tree, unsigned int at, const char *key, StatementWord name);
// The transform `key` of the object at `at`, one that moves nothing for none, and the matrix of a transform
ArmatureTransform armature_transform(const JsonTree *tree, unsigned int at, const char *key);
ArmatureMatrix armature_matrix(ArmatureTransform transform);
// the turn `turn` in degrees between -180 and 180
double armature_turn(double turn);

// A bracket `bracket` that begins the value of the key `key`, or an item with EMBED_NULL, and one that ends a value
void armature_open(Armature *armature, const char *key, char bracket);
void armature_close(Armature *armature, char bracket);
// the key `key` before a value of its own
void armature_key(Armature *armature, const char *key);
// The key `key` of a word of the tree, and such a word as a value. The bytes of an entity go out as the byte itself
void armature_word_key(Armature *armature, StatementWord key);
void armature_word_put(Armature *armature, StatementWord word);
// the name of the helper bone of the bone `name` as a value
void armature_helper_put(Armature *armature, StatementWord name);
// a number as an item, and a number and a word with their key
void armature_value_put(Armature *armature, double value);
void armature_number_put(Armature *armature, const char *key, double value);
void armature_text_put(Armature *armature, const char *key, const char *text);
// A color of `count` parts from 0 to 1, each as two hex digits, with the key `key`
void armature_color_put(Armature *armature, const char *key, const double *parts, unsigned int count);
// a note `<name>: <text>` onto the notes of the caller
void armature_noted(const Armature *armature, StatementWord name, const char *text);

// The display at the place `place` of the slot `slot` in the skin `skin`, REDDO2D_NONE for none
unsigned int armature_display(const Armature *armature, unsigned int skin, StatementWord slot, unsigned int place);
// The key of the display at the place `place` of the slot `slot` into `key` of ARMATURE_KEY_BYTES. It is the name of
// the display of the default skin, and else that of the first skin with one. The answer is 0 for a place with no
// display
unsigned int armature_display_key(const Armature *armature, StatementWord slot, unsigned int place, char *key);
// the type of the display at `at`, one of ARMATURE_*
unsigned int armature_display_type(const Armature *armature, unsigned int at);
// The key `key` as a word
StatementWord armature_key_word(const char *key);
// The color whose object is at `color` into the four parts at `light` and the three at `dark`. REDDO2D_NONE is white.
// The answer is 1 where the color has an offset, which the dark color holds
int armature_color(const JsonTree *tree, unsigned int color, double *light, double *dark);
// 1 where the slot `slot` or a frame of it has a color with an offset
int armature_slot_tinted(const Armature *armature, unsigned int slot);

// The lists of the mesh of the display at `at` into `mesh`. The answer is REDDO2D_READ, REDDO2D_NO_CELL, or
// REDDO2D_RANGE for lists that do not fit each other. A refusal leaves no cell
unsigned int armature_mesh_read(const Armature *armature, unsigned int at, ArmatureMesh *mesh);
void armature_mesh_ended(const Armature *armature, ArmatureMesh *mesh);
// The points at `points_read` moved onto the bones of the mesh. `out` gets x and y of each weight, with y up. With
// `change` they are changes of the points, and no place goes in
void armature_mesh_moved(const ArmatureMesh *mesh, const double *points_read, int change, double *out);

// the values of a key at most, but for those of a mesh
#define ARMATURE_VALUES 7u

// What a list of frames gives. The first ones have their members in the frame, and those of a pose have them in the
// transform of a frame of version 5.0. The pairs are the timelines of version 5.6, with x and y for each value
#define ARMATURE_TRANSLATE 0u
#define ARMATURE_ROTATE 1u
#define ARMATURE_SHEAR 2u
#define ARMATURE_SCALE 3u
#define ARMATURE_POSE_TRANSLATE 4u
#define ARMATURE_POSE_ROTATE 5u
#define ARMATURE_POSE_SHEAR 6u
#define ARMATURE_POSE_SCALE 7u
#define ARMATURE_PAIR_ROTATE 8u
#define ARMATURE_PAIR_SHEAR 9u
#define ARMATURE_LIGHT 10u
#define ARMATURE_TINT 11u
#define ARMATURE_MIX 12u
#define ARMATURE_DEFORM 13u

// The tween of a frame: none, a line, a bezier from the file, or one of the three eases of the runtime
#define ARMATURE_TWEEN_NONE 0u
#define ARMATURE_TWEEN_LINE 1u
#define ARMATURE_TWEEN_CURVE 2u
#define ARMATURE_TWEEN_IN 3u
#define ARMATURE_TWEEN_OUT 4u
#define ARMATURE_TWEEN_IN_OUT 5u

// A list of frames as it goes out: its kind, the count of its values, and the mesh of a deform. `alpha` is the
// alpha of the slot of a color. `turn` is the turn of the frame before, and `rounds` the count of turns that it gives.
// `begun` is 0 at the first frame
typedef struct
{
    unsigned int kind;
    unsigned int values;
    const ArmatureMesh *mesh;
    double *points;
    double alpha;
    double turn;
    double rounds;
    unsigned int begun;
} ArmatureLane;

// A step from one frame to the next one: the two frames, and the values at each
typedef struct
{
    double start;
    double stop;
    const double *from;
    const double *to;
} ArmatureStep;

// A part of the curve of a step, with its two ends and its two handles. Each is a part of the time and of the way
typedef struct
{
    double x0;
    double y0;
    double x1;
    double y1;
    double x2;
    double y2;
    double x3;
    double y3;
} ArmatureBezier;

// the values of the frame at `frame` in the axes of Spine into `out`
void armature_values_read(const Armature *armature, ArmatureLane *lane, unsigned int frame, double *out);
// The tween of the frame at `frame`, one of ARMATURE_TWEEN_*, with the strength of an ease into `ease`
unsigned int armature_tween(const JsonTree *tree, unsigned int frame, double *ease);
// the next point of the curve `text` from the place `at` on into the two numbers at `out`
void armature_point_next(StatementWord text, unsigned int *at, double *out);
// the frame after the one at `frame` that begins at `start`, as the runtime of DragonBones takes one frame at least
double armature_frame_stop(const JsonTree *tree, unsigned int frame, double start);
// The key of the lane at the start of the part `part` of the step, with the curve of that part. With EMBED_NULL for
// `part` the key is at the start of the step. It goes to the next one in a line, or it holds with `holds`
void armature_key_put(Armature *armature, const ArmatureLane *lane, const ArmatureStep *step,
                      const ArmatureBezier *part, int holds);
// the keys of the step from the frame at `frame`, one for each bezier of its curve
void armature_step_put(Armature *armature, const ArmatureLane *lane, const ArmatureStep *step, unsigned int frame);
// The frames of the list `list` of the object at `at` as the timeline `name`. The caller put the key where that is
// EMBED_NULL. `rows` has room for the values of three frames. A list with no frame gives nothing
// (armature_convert_lane.c)
void armature_lane_put(Armature *armature, const char *name, unsigned int at, const char *list, ArmatureLane *lane,
                       double *rows);

// Where the frames of a lane of a bone are. `at` is the object that has the list, REDDO2D_NONE for none. Then come the
// name of the list, and what it gives
typedef struct
{
    unsigned int at;
    const char *list;
    unsigned int kind;
} ArmatureSource;
// the lane `which`, one of ARMATURE_TRANSLATE to ARMATURE_SCALE, of the bone `name` in the animation at `animation`
ArmatureSource armature_bone_source(const JsonTree *tree, unsigned int animation, StatementWord name,
                                    unsigned int which);

// The bones whose local pose in Spine is another one than in DragonBones, over each animation, into `bent`. The setup
// pose, the inherit and the IK of each bone go into their tables before that. Their setup
// pose goes into `setups`. The answer is REDDO2D_READ or REDDO2D_NO_CELL
unsigned int armature_bent_found(Armature *armature);
// The motion of the animation at `animation` for the bent bones, for the calls after it. The caller ends it. The answer
// is REDDO2D_READ or REDDO2D_NO_CELL
unsigned int armature_motion_begun(Armature *armature, unsigned int animation);
void armature_motion_ended(Armature *armature);
// 1 where the bone at the place `at` of the file is the first one of an IK whose target has no place yet
unsigned int armature_bone_waits(const Armature *armature, unsigned int at);
// The timelines `rotate`, `shear` and `scale` of the bent bone at the place `at` of the file, where it has them. A bone
// that leans has the first one alone (armature_convert_motion.c)
void armature_bent_put(Armature *armature, unsigned int at);

// The skins of the armature onto the JSON. The answer is REDDO2D_READ, or a refusal (armature_convert_skin.c)
unsigned int armature_skins_put(Armature *armature);
// The events of the animations into the table of the armature, whose cell the caller gives back. The answer is
// REDDO2D_READ, or REDDO2D_NO_CELL (armature_convert_event.c)
unsigned int armature_events_read(Armature *armature);
// The events of the skeleton, and then those of the animation `animation`, onto the JSON
void armature_events_put(Armature *armature);
void armature_animation_events_put(Armature *armature, unsigned int animation);
// The animations of the armature onto the JSON. The answer is REDDO2D_READ, or a refusal (armature_convert_animation.c)
unsigned int armature_animations_put(Armature *armature);

#endif
