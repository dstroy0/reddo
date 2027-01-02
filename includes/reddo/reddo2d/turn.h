// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// turn.h: an animation of a flat skeleton as the same motion from another side. Each joint takes a place in the room.
// The animation gives two numbers of it, in the plane that it shows. Its `yaw` tells which plane that is: 0 is
// the front of the character, and 90 is its side. The bones give the third number. `side` is how far a bone is from the
// middle of the body, and `front` is how far it is before the body.
//
// The character then turns to the new yaw, and the view looks down on it by the pitch. Each bone has the place and the
// length that the view shows. Thus a limb that points at the viewer is short, and two shoulders go apart or one behind
// the other. A bone with `bar` goes to the side of the body, and it turns with the shoulders. The limbs and the body
// get short, and each other bone, as a head or a hand, keeps its size.
//
// A bone on a bone with `bar`, as an arm on the bar of the shoulders, has its place along the bar as its `side`. The
// bar then keeps its middle and its way, and each such bone goes to its own place in the view.
//
// A bar goes two ways. Its own turn tilts it. A bar on that bar has no place of its own. Its turn is the turn round the
// body, as from above. Over 0, the left side goes to the front. The ends of the bar go in a circle, and with them goes
// each limb on the bar, or beside it on the same bone.
//
// A bar on a bone of a limb turns that bone out of the plane of the animation. Over 0, the bone comes to the viewer of
// that plane. Thus an arm of an animation of the front reaches ahead. Such a `layered` animation gives the draw
// order too, as an arm before the chest is behind the body in a view from the back.
//
// A bar on the head turns it on its neck. Over 0, the left side of the face goes to the front. The head then shows the
// drawing of the side that the viewer sees, apart from the body.
//
// A skeleton with one bone and a bar on it is a thing, as a sword. Its motions have three turns, and each view has its
// length and its drawing (turn_thing.c)
//
// A `slot` can have a drawing for each side: the attachment of the setup pose for the front, and those with its name
// and
// `_side` or `_back`. One whose name ends with `_front` shows from the front alone. The turn shows the nearest one. A
// drawing of the side shows the right side of the character, and the turn mirrors it for the left one.
//
// Attachments whose names end with `_45`, `_135`, `_225` and `_315` are the drawings between them, as the cut of a
// sheet makes (sheet_cut.h). Where a skeleton has one, the turn shows them for the yaws that are nearest (turn.c)
#ifndef REDDO2D_TURN_H
#define REDDO2D_TURN_H
#include "embed_dispatch_layout.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "skeleton.h"

typedef struct Reddo2dTurnCfg Reddo2dTurnCfg;

// A bone in a view: the matrix a, b, c and d that it has there, and its place. Last is how near to the viewer it is
typedef struct
{
    float a;
    float b;
    float c;
    float d;
    float x;
    float y;
    float near;
} Reddo2dTurnPlace;

// The text of a skeleton onto the empty text `text_out`. It has the lines of `text`, the text of `skeleton_read`,
// before its first animation. Then it has the `names` animations at `names_read` for each of the `yaws` yaws at
// `yaws_read`, each animation of a bone for 0 names. The name of a new one is the name of the animation, `_` and its
// yaw as a whole number from 0 to 359. `pitch` is from 0 for a view from before the character up to 90 for one from
// above.
//
// An animation with no `layered` gives each bone of the body its place for the yaw, and the slots their draw order. One
// with `layered` has keys for its own bones alone. A bone with a `front` is a face, and its slots do not show from
// behind.
//
// A limb that is far from the viewer goes behind the body. A `slot` of the front that comes before those of the legs
// hangs behind the body, as a cape does, and that limb goes over it. The same holds for a `slot` with drawings between
// the sides alone, as a sword that the body hides.
//
// The `holds` limbs at `holds_read` keep the place that they have in the pose `hold`, each by the name of its first
// bone. The animations `<hold>_front`, `<hold>_side` and `<hold>_back` have that pose, as a sheet does (sheet_cut.h).
// The one of the drawing that the view shows counts, and `<hold>_front_left` and so on are for the views between. Such
// a limb goes with its shoulder and does not swing, as an arm with a spear. It counts for an animation with no
// `layered` alone.
//
// The views of that pose are one pose in the room. The turn finds the way of each bone that is the nearest to all of
// them, and it shows that one way from each side.
//
// `sway` is the part of its own swing that such a limb keeps, from 0 to 1. The limb turns round its first joint by that
// part, and a sword thus moves with each step. The pose is the lowest place of that sway, as a point goes up from the
// floor.
//
// The body is the bone that the lowest chains hang on, and a skeleton with no chain is a refusal (bone_id.h). The cells
// come from `owner`. The answer is REDDO2D_READ, REDDO2D_NO_CELL, or REDDO2D_NAME_UNKNOWN for a name with no animation.
// REDDO2D_RANGE is for a skeleton with no body, and for a pitch or a sway out of its range. It is also for an animation
// that moves a slider, as a mix does. REDDO2D_NAME_UNKNOWN is also for a bone of `holds_read` that begins no limb
unsigned int reddo2d_turn_turned(const Reddo2dTurnCfg *args);
// The setup pose of `skeleton_read` from the yaw `yaws_read[0]`, down by `pitch`, with the place of each bone into
// `places_out`. The setup pose shows the front. With 1 for `names`, it is the first pose of the animation
// `names_read[0]`, whose own yaw tells its plane. The answer is REDDO2D_READ, REDDO2D_NO_CELL, or REDDO2D_RANGE for a
// skeleton with no body. REDDO2D_NAME_UNKNOWN is for a name with no animation
unsigned int reddo2d_turn_viewed(const Reddo2dTurnCfg *args);

struct Reddo2dTurnCfg
{
    const Reddo2dSkeleton *skeleton_read;
    const char *text;
    unsigned int length;
    const char *const *names_read;
    unsigned int names;
    const double *yaws_read;
    unsigned int yaws;
    double pitch;
    const char *hold;
    const char *const *holds_read;
    unsigned int holds;
    double sway;
    Reddo2dTurnPlace *places_out;
    PlatformText *text_out;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*turned)(const Reddo2dTurnCfg *args);
    unsigned int (*viewed)(const Reddo2dTurnCfg *args);
} Reddo2dTurnNs;
EMBED_TABLE_LAYOUT(Reddo2dTurnNs, turned, viewed);
EMBED_TABLE_STORAGE Reddo2dTurnNs reddo2d_turn EMBED_UNUSED = {
    .turned = reddo2d_turn_turned,
    .viewed = reddo2d_turn_viewed,
};

#endif
