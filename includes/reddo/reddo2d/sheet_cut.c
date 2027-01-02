// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sheet_cut.c: the layers of a character sheet on the bones of a body (sheet_cut.h). Each bone is a line in a view,
// from its origin to its end. A limb is the two bones of a chain and the bones at its end.
//
// A layer lies along a limb where most of its pixels are near to the lines of that limb. Each pixel then goes to the
// nearest line. The pixels round a joint go to the two bones that meet there, and thus a bend opens no gap. A part that
// is too small for an image of its own stays with the larger one
#include "sheet_cut_internal.h"

#include "ascii_persona_bitorum/ascii_persona_bitorum.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "dopesheet_internal.h"
#include "edit_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "merge_internal.h"

// how near to the line of a limb its pixels are, as a part of the length of its first bone
#define CUT_NEAR 0.28f
// the part of the pixels of a layer that lie along its limb at least
#define CUT_ALONG 0.75f
// the part of the pixels of a layer that an image of its own has at least
#define CUT_PART 0.2f
// the yaw of each view. The side of a sheet looks to the left
static const double s_cut_yaw[REDDO2D_SHEET_VIEWS] = {0.0, 270.0, 180.0, 315.0, 225.0, 45.0, 135.0};
static const char *const s_cut_view[REDDO2D_SHEET_VIEWS] = {"front",     "side",        "back",      "front_left",
                                                            "back_left", "front_right", "back_right"};

// the square of the distance of the place `x`, `y` from the line `line`
static float cut_away(const CutLine *line, float x, float y)
{
    const float way[2] = {line->to[0] - line->from[0], line->to[1] - line->from[1]};
    const float from[2] = {x - line->from[0], y - line->from[1]};
    const float size = (way[0] * way[0]) + (way[1] * way[1]);
    const float along = (size > 0.0f) ? (((from[0] * way[0]) + (from[1] * way[1])) / size) : 0.0f;
    const float share = arith_clamp_f32(along, 0.0f, 1.0f);
    const float off[2] = {from[0] - (way[0] * share), from[1] - (way[1] * share)};
    return (off[0] * off[0]) + (off[1] * off[1]);
}

// 1 where the layer at work has a pixel at `x`, `y` of the sheet
static int cut_painted(const Cut *cut, int x, int y)
{
    // the box lies inside the raster, and its places are 0 or more
    return (cut->layer->pixels[((embed_word)y * cut->layer->width) + (embed_word)x] >> 24u) != 0u;
}

// the box of the pixels of the layer at work. 1, or 0 for an empty layer
static int cut_boxed(Cut *cut)
{
    const int width = (int)cut->layer->width;
    const int height = (int)cut->layer->height;
    int least[2] = {width, height};
    int most[2] = {-1, -1};
    for (int y = 0; y < height; y += 1)
    {
        for (int x = 0; x < width; x += 1)
        {
            if (cut_painted(cut, x, y))
            {
                least[0] = (x < least[0]) ? x : least[0];
                least[1] = (y < least[1]) ? y : least[1];
                most[0] = (x > most[0]) ? x : most[0];
                most[1] = (y > most[1]) ? y : most[1];
            }
        }
    }
    cut->box = (Rect){least[0], least[1], (most[0] - least[0]) + 1, (most[1] - least[1]) + 1};
    return most[0] >= 0;
}

// the place of the pixel `x`, `y` of the sheet against the ground under the character, into `place`
static void cut_placed(const Cut *cut, unsigned int view, int x, int y, float *place)
{
    // the side of a sheet is far inside a float
    place[0] = (((float)x + 0.5f) - cut->args->places_read[view][0]) * cut->unit;
    place[1] = (((float)y + 0.5f) - cut->args->places_read[view][1]) * cut->unit;
}

// The animation of the pose of the sheet in the view `view`. It is the count of the animations for none
static unsigned int cut_pose_found(const Reddo2dSheetCutCfg *args, unsigned int view)
{
    char name[REDDO2D_CHAIN_BYTES];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    mmgr_line_put(&line, (args->pose != EMBED_NULL) ? args->pose : "");
    mmgr_line_ch(&line, '_');
    mmgr_line_put(&line, s_cut_view[view]);
    const int named = (mmgr_line_finish(&line) != 0u) && (args->pose != EMBED_NULL);
    return named ? merge_found(args->skeleton_read, name) : args->skeleton_read->count.animations;
}

// the bones of the view `view` in its room: their places and their lines
static unsigned int cut_view_read(Cut *cut, unsigned int view)
{
    const Reddo2dSkeleton *const skeleton = cut->args->skeleton_read;
    CutRoom *const room = cut->room;
    const unsigned int posed = cut_pose_found(cut->args, view);
    const int poses = posed < skeleton->count.animations;
    const char *const name = poses ? skeleton->animations[posed].name : EMBED_NULL;
    const unsigned int answer = EMBED_CALL(reddo2d_turn.viewed, Reddo2dTurnCfg, .skeleton_read = skeleton,
                                           .names_read = &name, .names = poses ? 1u : 0u, .yaws_read = &s_cut_yaw[view],
                                           .yaws = 1u, .places_out = room->place, .owner = cut->args->owner);
    for (unsigned int bone = 0u; (answer == REDDO2D_READ) && (bone < skeleton->count.bones); bone += 1u)
    {
        const Reddo2dTurnPlace *const own = &room->place[bone];
        // the length of a bone is far inside a float
        const float length = (float)skeleton->bones[bone].value[REDDO2D_BONE_LENGTH];
        room->line[bone] = (CutLine){{own->x, own->y}, {own->x + (own->a * length), own->y + (own->c * length)}};
    }
    return answer;
}

// The chain of each bone. A bone under the second one of a chain is a part of it
static void cut_limbs_found(CutRoom *room, const Reddo2dSkeleton *skeleton)
{
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        const unsigned int parent = skeleton->bones[bone].parent;
        room->limb[bone] = ((parent != REDDO2D_NONE) && (parent < bone)) ? room->limb[parent] : REDDO2D_NONE;
        for (unsigned int at = 0u; at < room->ids.reaches; at += 1u)
        {
            room->limb[bone] = (room->ids.reach[at].bone[0] == bone) ? at : room->limb[bone];
        }
    }
}

// The bone of the limb `limb` whose line is the nearest to the place `place`, with the square of its distance
static unsigned int cut_nearest(const Cut *cut, unsigned int limb, const float *place, float *away)
{
    const CutRoom *const room = cut->room;
    const Reddo2dSkeleton *const skeleton = cut->args->skeleton_read;
    unsigned int nearest = room->ids.reach[limb].bone[0];
    *away = cut_away(&room->line[nearest], place[0], place[1]);
    for (unsigned int bone = nearest + 1u; bone < skeleton->count.bones; bone += 1u)
    {
        const float own = (room->limb[bone] == limb) ? cut_away(&room->line[bone], place[0], place[1]) : *away;
        nearest = (own < *away) ? bone : nearest;
        *away = arith_min_f32(own, *away);
    }
    return nearest;
}

// how far from the line of the limb `limb` its pixels go, as a square
static float cut_reach(const Cut *cut, unsigned int limb)
{
    const unsigned int first = cut->room->ids.reach[limb].bone[0];
    const float length = (float)cut->args->skeleton_read->bones[first].value[REDDO2D_BONE_LENGTH] * CUT_NEAR;
    return length * length;
}

// The layers of the view of the layer `layer` with its name into `count`: itself, and the ones after it into `later`
static void cut_named_counted(const Reddo2dSheetCutCfg *args, unsigned int layer, unsigned int *count,
                              unsigned int *later)
{
    const Reddo2dSheetLayer *const own = &args->layers_read[layer];
    *count = 0u;
    *later = 0u;
    for (unsigned int at = 0u; at < args->layers; at += 1u)
    {
        const int same = (args->layers_read[at].view == own->view) &&
                         EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->layers_read[at].name, .other = own->name,
                                    .cap = REDDO2D_SHEET_NAME);
        *count += same ? 1u : 0u;
        *later += (same && (at > layer)) ? 1u : 0u;
    }
}

// The limb that the layer `layer`, which is at work, lies along. REDDO2D_NONE is for none. Two limbs that the side
// shows one behind the other are at the same place. The sheet draws the farther one first, and thus a layer with
// another one of its name after it goes there. Two layers of one name go to the two limbs, as the shoes do. `way` is
// the way of the layer on the front, and its limb then has the level of that one
static unsigned int cut_limb_found(const Cut *cut, unsigned int layer, const CutWay *way)
{
    const unsigned int view = cut->args->layers_read[layer].view;
    unsigned int count = 0u;
    unsigned int later = 0u;
    cut_named_counted(cut->args, layer, &count, &later);
    const int far = later != 0u;
    // a part is from 0 to 1, and thus each limb is in reach for one layer of two
    const float alike = (count == 2u) ? 2.0f : 0.1f;
    const CutRoom *const room = cut->room;
    unsigned int found = REDDO2D_NONE;
    // a limb that the front found holds the layer whatever its share is
    const float least = (way->went != 0u) ? -1.0f : CUT_ALONG;
    float most = least;
    float depth = 0.0f;
    for (unsigned int limb = 0u; limb < room->ids.reaches; limb += 1u)
    {
        const float reach = cut_reach(cut, limb);
        unsigned int along = 0u;
        unsigned int whole = 0u;
        for (int y = cut->box.y; y < (cut->box.y + cut->box.height); y += 1)
        {
            for (int x = cut->box.x; x < (cut->box.x + cut->box.width); x += 1)
            {
                if (!cut_painted(cut, x, y))
                {
                    continue;
                }
                float place[2];
                float away = 0.0f;
                cut_placed(cut, view, x, y, place);
                (void)cut_nearest(cut, limb, place, &away);
                along += (away <= reach) ? 1u : 0u;
                whole += 1u;
            }
        }
        // the pixels of a sheet are far inside a float
        const float part = (float)along / (float)whole;
        const float near = room->place[room->ids.reach[limb].bone[0]].near;
        // two limbs in one place have parts that are nearly the same, and the depth tells them apart
        const int same = (found != REDDO2D_NONE) && (arith_abs_f32(part - most) < alike) &&
                         (view != REDDO2D_SHEET_FRONT) && (view != REDDO2D_SHEET_BACK);
        const int takes = same ? (far ? (near < depth) : (near > depth)) : (part > most);
        const int level = (way->went == 0u) || (room->ids.reach[limb].level == way->level);
        if (takes && level && (part > least))
        {
            found = limb;
            most = part;
            depth = near;
        }
    }
    return found;
}

// The way of the first layer of the front with the name of the layer `layer`. A layer of the front has no such way
static CutWay cut_way_found(const Cut *cut, unsigned int layer)
{
    const Reddo2dSheetLayer *const own = &cut->args->layers_read[layer];
    CutWay way = {0u, REDDO2D_NONE, 0u, 0u};
    for (unsigned int at = 0u; (own->view != REDDO2D_SHEET_FRONT) && (way.went == 0u) && (at < cut->args->layers);
         at += 1u)
    {
        const Reddo2dSheetLayer *const other = &cut->args->layers_read[at];
        const int same =
            (other->view == REDDO2D_SHEET_FRONT) &&
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = other->name, .other = own->name, .cap = REDDO2D_SHEET_NAME);
        way = same ? cut->room->way[at] : way;
    }
    return way;
}

// the bone of the trunk or of the head, whichever is nearer to the middle of the layer at work
static unsigned int cut_body_found(const Cut *cut, unsigned int view)
{
    const CutRoom *const room = cut->room;
    const unsigned int trunk = room->ids.turn[REDDO2D_TURN_BODY];
    const unsigned int head = room->ids.turn[REDDO2D_TURN_HEAD];
    float place[2];
    cut_placed(cut, view, cut->box.x + (cut->box.width / 2), cut->box.y + (cut->box.height / 2), place);
    const int over = (head != REDDO2D_NONE) && (cut_away(&room->line[head], place[0], place[1]) <
                                                cut_away(&room->line[trunk], place[0], place[1]));
    return over ? head : trunk;
}

// The name `name` with its letters and its digits onto `line`. A name of a file and of a chain takes those, and each
// other byte is a line
static void cut_plain_put(VerbaLinea *line, const char *name)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_SHEET_NAME);
    for (embed_word at = 0u; at < length; at += 1u)
    {
        const int plain = EMBED_CALL(ascii.in, AsciiCfg, .type = MMGR_ASCII_ALNUM, .byte = (embed_u8)name[at]) != 0;
        mmgr_line_ch(line, plain ? name[at] : '_');
    }
}

// The name of the image of the layer `layer` on the bone `bone` into `name`: its view, its number and its layer. The
// first bone of a limb adds `upper` where a joint cuts the layer, and the next ones `lower`
static void cut_image_named(const Cut *cut, unsigned int layer, unsigned int part, char *name)
{
    static const char *const s_part[] = {"", "_upper", "_lower"};
    const Reddo2dSheetLayer *const own = &cut->args->layers_read[layer];
    VerbaLinea line = mmgr_line_over(name, REDDO2D_SHEET_NAME);
    const char *const called = (own->skin != EMBED_NULL) ? own->skin : own->name;
    mmgr_line_put(&line, s_cut_view[own->view]);
    mmgr_line_ch(&line, '_');
    mmgr_line_decimal(&line, cut->room->images, 3u);
    mmgr_line_ch(&line, '_');
    cut_plain_put(&line, called);
    mmgr_line_put(&line, s_part[part]);
    (void)mmgr_line_finish(&line);
}

// The place of an image on its bone that puts it upright at the place `middle` of the view
static void cut_image_placed(const Cut *cut, CutImage *image, const float *middle)
{
    const Reddo2dTurnPlace *const own = &cut->room->place[image->bone];
    const float size = (own->a * own->d) - (own->b * own->c);
    const float x = middle[0] - own->x;
    const float y = middle[1] - own->y;
    image->x = ((x * own->d) - (y * own->b)) / size;
    image->y = ((y * own->a) - (x * own->c)) / size;
    // the way of the image across in the units of the bone, and its way down
    const float across[2] = {own->d / size, -own->c / size};
    const float down[2] = {-own->b / size, own->a / size};
    const float side = (((across[0] * down[1]) - (across[1] * down[0])) < 0.0f) ? -1.0f : 1.0f;
    image->rotation = arith_atan2_f32(across[1], across[0]) * (float)(180.0 / ARITH_PI);
    image->scale_x = arith_hypot_f32(across[0], across[1]) * cut->unit;
    image->scale_y = arith_hypot_f32(down[0], down[1]) * side * cut->unit;
}

// 1 where the pixel `x`, `y` of the layer at work goes to the bone `bone` of the limb `limb`. `limb` is REDDO2D_NONE
// for a bone that takes the whole layer. `takes` has the bone that takes the pixels next to each bone
static int cut_goes(const Cut *cut, unsigned int view, unsigned int limb, unsigned int bone, const unsigned int *takes,
                    int x, int y)
{
    if (!cut_painted(cut, x, y))
    {
        return 0;
    }
    if (limb == REDDO2D_NONE)
    {
        return 1;
    }
    float place[2];
    float away = 0.0f;
    cut_placed(cut, view, x, y, place);
    const unsigned int nearest = cut_nearest(cut, limb, place, &away);
    const CutRoom *const room = cut->room;
    const Reddo2dSkeleton *const skeleton = cut->args->skeleton_read;
    // the joint between the nearest bone and this one
    const int under = skeleton->bones[nearest].parent == bone;
    const int over = skeleton->bones[bone].parent == nearest;
    const float *const joint = room->line[under ? nearest : bone].from;
    const float off[2] = {place[0] - joint[0], place[1] - joint[1]};
    const int round = (under || over) && (((off[0] * off[0]) + (off[1] * off[1])) <= (cut_reach(cut, limb) * 0.6f));
    return (takes[nearest] == bone) || round;
}

int sheet_cut_has(const Cut *cut, unsigned int view)
{
    int has = 0;
    for (unsigned int layer = 0u; !has && (layer < cut->args->layers); layer += 1u)
    {
        has = cut->args->layers_read[layer].view == view;
    }
    return has;
}

void sheet_cut_trimmed(Color *pixels, unsigned int width, Rect own)
{
    // the part lies inside the image, and its places are 0 or more
    for (int y = 0; y < own.height; y += 1)
    {
        EMBED_CALL(memor.move_down, MemoriaCfg, .dst = &pixels[(embed_word)y * (embed_word)own.width],
                   .src = &pixels[((embed_word)(own.y + y) * width) + (embed_word)own.x],
                   .bytes = (embed_word)own.width * EMBED_SIZEOF(Color));
    }
}

// 1 for an image that goes into a drawing of its bone alone, as the parts of a view between two others do
static int cut_image_joins(const CutImage *image)
{
    return (image->view > REDDO2D_SHEET_BACK) && (image->given == 0u);
}

// the image of the layer `layer` on the bone `bone`, put and kept. `part` is the place of its bone in the limb
static unsigned int cut_image_put(Cut *cut, unsigned int layer, unsigned int limb, unsigned int bone, unsigned int part,
                                  const unsigned int *takes)
{
    const Reddo2dSheetCutCfg *const args = cut->args;
    CutRoom *const room = cut->room;
    const unsigned int view = args->layers_read[layer].view;
    if (room->images == CUT_IMAGES)
    {
        return REDDO2D_TABLE_FULL;
    }
    // the sides of a box are above 0
    const unsigned int width = (unsigned int)cut->box.width;
    const unsigned int height = (unsigned int)cut->box.height;
    const embed_word bytes = (embed_word)width * height * EMBED_SIZEOF(Color);
    Color *const pixels = g_platform_guard->temporary_buf_alloc(bytes, args->owner);
    if (pixels == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    Rect own = {(int)width, (int)height, 0, 0};
    for (int y = 0; y < cut->box.height; y += 1)
    {
        for (int x = 0; x < cut->box.width; x += 1)
        {
            const int goes = cut_goes(cut, view, limb, bone, takes, cut->box.x + x, cut->box.y + y);
            pixels[((embed_word)y * width) + (embed_word)x] =
                goes ? cut->layer
                           ->pixels[((embed_word)(cut->box.y + y) * cut->layer->width) + (embed_word)(cut->box.x + x)]
                     : 0u;
            own.x = (goes && (x < own.x)) ? x : own.x;
            own.y = (goes && (y < own.y)) ? y : own.y;
            own.width = (goes && (x >= own.width)) ? (x + 1) : own.width;
            own.height = (goes && (y >= own.height)) ? (y + 1) : own.height;
        }
    }
    // the sides were the last places, and the image begins at its first pixel
    own.width -= own.x;
    own.height -= own.y;
    sheet_cut_trimmed(pixels, width, own);
    CutImage *const image = &room->image[room->images];
    *image = (CutImage){.bone = bone,
                        .view = view,
                        .layer = layer,
                        .pixels = pixels,
                        .width = (unsigned int)own.width,
                        .height = (unsigned int)own.height,
                        .given = (args->layers_read[layer].skin != EMBED_NULL) ? 1u : 0u};
    cut_image_named(cut, layer, part, image->name);
    const float middle[2] = {
        (((float)(cut->box.x + own.x) + (0.5f * (float)own.width)) - args->places_read[view][0]) * cut->unit,
        (((float)(cut->box.y + own.y) + (0.5f * (float)own.height)) - args->places_read[view][1]) * cut->unit};
    cut_image_placed(cut, image, middle);
    const Raster raster = {.width = image->width, .height = image->height, .pixels = pixels};
    const unsigned int answer =
        cut_image_joins(image) ? REDDO2D_READ : args->image_put(args->context, image->name, &raster);
    // the cell of a put image stays for the drawings between the views
    room->images += (answer == REDDO2D_READ) ? 1u : 0u;
    if (answer != REDDO2D_READ)
    {
        g_platform_guard->buf_release(pixels, args->owner);
    }
    return answer;
}

// The layer at work along the limb `limb`, cut at the joints inside it
static unsigned int cut_limb_put(Cut *cut, unsigned int layer, unsigned int limb)
{
    const Reddo2dSkeleton *const skeleton = cut->args->skeleton_read;
    const unsigned int view = cut->args->layers_read[layer].view;
    unsigned int count[REDDO2D_BONES] = {0u};
    unsigned int whole = 0u;
    for (int y = cut->box.y; y < (cut->box.y + cut->box.height); y += 1)
    {
        for (int x = cut->box.x; x < (cut->box.x + cut->box.width); x += 1)
        {
            if (cut_painted(cut, x, y))
            {
                float place[2];
                float away = 0.0f;
                cut_placed(cut, view, x, y, place);
                count[cut_nearest(cut, limb, place, &away)] += 1u;
                whole += 1u;
            }
        }
    }
    // A bone whose part is too small gives its pixels to the bone before it in the limb. A first bone gives them to the
    // next one
    unsigned int takes[REDDO2D_BONES];
    unsigned int parts = 0u;
    unsigned int before = REDDO2D_NONE;
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        // the pixels of a layer are far inside a float
        const int fits = (cut->room->limb[bone] == limb) && ((float)count[bone] >= ((float)whole * CUT_PART));
        before = fits ? bone : before;
        takes[bone] = before;
        parts += fits ? 1u : 0u;
    }
    unsigned int after = REDDO2D_NONE;
    for (unsigned int bone = skeleton->count.bones; bone > 0u; bone -= 1u)
    {
        after = (takes[bone - 1u] == (bone - 1u)) ? (bone - 1u) : after;
        takes[bone - 1u] = (takes[bone - 1u] == REDDO2D_NONE) ? after : takes[bone - 1u];
    }
    unsigned int answer = REDDO2D_READ;
    unsigned int part = 0u;
    for (unsigned int bone = 0u; (answer == REDDO2D_READ) && (bone < skeleton->count.bones); bone += 1u)
    {
        if ((cut->room->limb[bone] != limb) || (takes[bone] != bone))
        {
            continue;
        }
        part += 1u;
        answer = cut_image_put(cut, layer, (parts == 1u) ? REDDO2D_NONE : limb, bone,
                               (parts == 1u) ? 0u : ((part > 2u) ? 2u : part), takes);
    }
    return answer;
}

// the bone with the name `name`, REDDO2D_NONE for none
static unsigned int cut_bone_named(const Reddo2dSkeleton *skeleton, const char *name)
{
    const unsigned int place =
        EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = skeleton, .name = name);
    const int is = (place != REDDO2D_NONE) && (REDDO2D_SKELETON_KIND(place) == REDDO2D_SKELETON_BONE);
    return is ? REDDO2D_SKELETON_INDEX(place) : REDDO2D_NONE;
}

// the bone that the layer `own` names, the nearer one of two. REDDO2D_NONE is for a name that the body does not have
static unsigned int cut_given_found(const Cut *cut, const Reddo2dSheetLayer *own)
{
    const unsigned int one = cut_bone_named(cut->args->skeleton_read, own->bone);
    const unsigned int two = (own->other != EMBED_NULL) ? cut_bone_named(cut->args->skeleton_read, own->other) : one;
    if ((one == REDDO2D_NONE) || (two == REDDO2D_NONE))
    {
        return REDDO2D_NONE;
    }
    float place[2];
    cut_placed(cut, own->view, cut->box.x + (cut->box.width / 2), cut->box.y + (cut->box.height / 2), place);
    const CutLine *const line = cut->room->line;
    return (cut_away(&line[two], place[0], place[1]) < cut_away(&line[one], place[0], place[1])) ? two : one;
}

// 1 for an image on a limb of the lowest level, as a leg is
static int cut_image_low(const CutRoom *room, const CutImage *image)
{
    const unsigned int limb = room->limb[image->bone];
    return (limb != REDDO2D_NONE) && (room->ids.reach[limb].level == 0u);
}

// The layer `layer`, whose first image is at `first`, marked where it hangs behind the legs. The front tells it by the
// order of its layers, and the other views by the way `way` of the front
static unsigned int cut_behind_marked(const Cut *cut, unsigned int layer, unsigned int first, const CutWay *way,
                                      unsigned int limb)
{
    CutRoom *const room = cut->room;
    int behind = limb == REDDO2D_NONE;
    if (cut->args->layers_read[layer].view == REDDO2D_SHEET_FRONT)
    {
        for (unsigned int at = 0u; behind && (at < first); at += 1u)
        {
            behind = !cut_image_low(room, &room->image[at]);
        }
    }
    else
    {
        behind = behind && (way->behind != 0u);
    }
    for (unsigned int at = first; at < room->images; at += 1u)
    {
        room->image[at].behind = behind ? 1u : 0u;
    }
    return behind ? 1u : 0u;
}

// 1 where the two names are one, or where both are EMBED_NULL
static int cut_name_same(const char *one, const char *two)
{
    const int named = (one != EMBED_NULL) && (two != EMBED_NULL);
    return named ? (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = two, .cap = REDDO2D_CHAIN_BYTES) != 0)
                 : (one == two);
}

// 1 where the two layers go into one image: they have one bone, one skin of its own and one view
static int cut_layers_beside(const Reddo2dSheetLayer *one, const Reddo2dSheetLayer *two)
{
    const int whole = (one->bone != EMBED_NULL) && (two->bone != EMBED_NULL) && (one->other == EMBED_NULL) &&
                      (two->other == EMBED_NULL) && (one->skin != EMBED_NULL) && (one->view == two->view);
    return whole && cut_name_same(one->bone, two->bone) && cut_name_same(one->skin, two->skin);
}

// The layer of the view of the layer `layer` that comes next to it, after it with 1 for `after` and before it with 0.
// The answer is the count of the layers for none
static unsigned int cut_layer_next(const Reddo2dSheetCutCfg *args, unsigned int layer, int after)
{
    unsigned int at = layer;
    do
    {
        // one before the first layer is past the last one too
        at = after ? (at + 1u) : (at - 1u);
    } while ((at < args->layers) && (args->layers_read[at].view != args->layers_read[layer].view));
    return (at < args->layers) ? at : args->layers;
}

// the color `over` on the color `under`
static Color cut_color_over(Color over, Color under)
{
    const unsigned int cover = over >> 24u;
    const unsigned int left = ((under >> 24u) * (255u - cover)) / 255u;
    const unsigned int whole = cover + left;
    Color made = whole << 24u;
    for (unsigned int part = 0u; (whole != 0u) && (part < 24u); part += 8u)
    {
        const unsigned int sum = (((over >> part) & 255u) * cover) + (((under >> part) & 255u) * left);
        made |= ((sum + (whole / 2u)) / whole) << part;
    }
    return made;
}

// The layers that go with the layer `layer` joined in the cell of `joined`, which the call takes. They come one after
// the other in the view, as a layer of another part between two of them goes between two images. The answer is
// REDDO2D_READ, or a refusal with no cell
static unsigned int cut_joined(const Cut *cut, unsigned int layer, Raster *joined)
{
    const Reddo2dSheetCutCfg *const args = cut->args;
    *joined = (Raster){.pixels = EMBED_NULL};
    for (unsigned int at = layer; at < args->layers; at = cut_layer_next(args, at, 1))
    {
        if ((at != layer) && !cut_layers_beside(&args->layers_read[layer], &args->layers_read[at]))
        {
            break;
        }
        const Raster *const own = args->layer_read(args->context, at);
        if ((own != EMBED_NULL) && (joined->pixels == EMBED_NULL))
        {
            const embed_word bytes = (embed_word)own->width * own->height * EMBED_SIZEOF(Color);
            *joined = (Raster){.width = own->width,
                               .height = own->height,
                               .pixels = g_platform_guard->temporary_buf_alloc(bytes, args->owner)};
            if (joined->pixels == EMBED_NULL)
            {
                return REDDO2D_NO_CELL;
            }
            EMBED_CALL(memor.set, MemoriaCfg, .dst = joined->pixels, .val = 0u, .bytes = bytes);
        }
        if (own == EMBED_NULL)
        {
            if (joined->pixels != EMBED_NULL)
            {
                g_platform_guard->buf_release(joined->pixels, args->owner);
            }
            return REDDO2D_UNREAD;
        }
        for (embed_word pixel = 0u; pixel < ((embed_word)own->width * own->height); pixel += 1u)
        {
            joined->pixels[pixel] = cut_color_over(own->pixels[pixel], joined->pixels[pixel]);
        }
    }
    return REDDO2D_READ;
}

// The layer `layer` of a bone of its own, with the layers that go with it, on that bone. A layer that the one before it
// has in its image gives nothing
static unsigned int cut_given_put(Cut *cut, unsigned int layer)
{
    const Reddo2dSheetCutCfg *const args = cut->args;
    const unsigned int before = cut_layer_next(args, layer, 0);
    if ((before < args->layers) && cut_layers_beside(&args->layers_read[before], &args->layers_read[layer]))
    {
        return REDDO2D_READ;
    }
    Raster joined;
    unsigned int answer = cut_joined(cut, layer, &joined);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    cut->layer = &joined;
    if (cut_boxed(cut))
    {
        const unsigned int bone = cut_given_found(cut, &args->layers_read[layer]);
        answer = (bone != REDDO2D_NONE) ? cut_image_put(cut, layer, REDDO2D_NONE, bone, 0u, EMBED_NULL)
                                        : REDDO2D_NAME_UNKNOWN;
    }
    cut->layer = EMBED_NULL;
    g_platform_guard->buf_release(joined.pixels, args->owner);
    return answer;
}

// each layer of the view `view` on its bone
static unsigned int cut_layers_put(Cut *cut, unsigned int view)
{
    const Reddo2dSheetCutCfg *const args = cut->args;
    unsigned int answer = cut_view_read(cut, view);
    for (unsigned int layer = 0u; (answer == REDDO2D_READ) && (layer < args->layers); layer += 1u)
    {
        const Reddo2dSheetLayer *const own = &args->layers_read[layer];
        if (own->view != view)
        {
            continue;
        }
        if (own->bone != EMBED_NULL)
        {
            answer = cut_given_put(cut, layer);
            continue;
        }
        cut->layer = args->layer_read(args->context, layer);
        if (cut->layer == EMBED_NULL)
        {
            return REDDO2D_UNREAD;
        }
        if (!cut_boxed(cut))
        {
            continue;
        }
        CutWay way = cut_way_found(cut, layer);
        const int whole = (way.went != 0u) && (way.bone != REDDO2D_NONE);
        const unsigned int limb = whole ? REDDO2D_NONE : cut_limb_found(cut, layer, &way);
        const unsigned int bone = whole ? way.bone : cut_body_found(cut, view);
        const unsigned int first = cut->room->images;
        answer = (limb != REDDO2D_NONE) ? cut_limb_put(cut, layer, limb)
                                        : cut_image_put(cut, layer, REDDO2D_NONE, bone, 0u, EMBED_NULL);
        cut->room->way[layer] = (CutWay){1u, (limb != REDDO2D_NONE) ? REDDO2D_NONE : bone,
                                         (limb != REDDO2D_NONE) ? cut->room->ids.reach[limb].level : 0u,
                                         cut_behind_marked(cut, layer, first, &way, limb)};
    }
    return answer;
}

// The bone of the limb `to` that is at the place of `bone` in its limb `from`
static unsigned int cut_bone_across(const CutRoom *room, const Reddo2dSkeleton *skeleton, unsigned int bone,
                                    unsigned int to)
{
    const unsigned int from = room->limb[bone];
    unsigned int step = 0u;
    for (unsigned int at = 0u; at < bone; at += 1u)
    {
        step += (room->limb[at] == from) ? 1u : 0u;
    }
    unsigned int found = room->ids.reach[to].bone[0];
    for (unsigned int at = 0u; at < skeleton->count.bones; at += 1u)
    {
        if (room->limb[at] != to)
        {
            continue;
        }
        found = (step == 0u) ? at : found;
        step = (step == 0u) ? REDDO2D_NONE : (step - 1u);
    }
    return found;
}

// The images of a limb that the side hides: those of the other limb of its level, on its own bones
static unsigned int cut_hidden_put(Cut *cut)
{
    CutRoom *const room = cut->room;
    const unsigned int images = room->images;
    for (unsigned int limb = 0u; limb < room->ids.reaches; limb += 1u)
    {
        int shows = 0;
        for (unsigned int at = 0u; !shows && (at < images); at += 1u)
        {
            shows = (room->image[at].view == REDDO2D_SHEET_SIDE) && (room->image[at].given == 0u) &&
                    (room->limb[room->image[at].bone] == limb);
        }
        for (unsigned int at = 0u; !shows && (at < images); at += 1u)
        {
            const CutImage *const read = &room->image[at];
            const unsigned int other = room->limb[read->bone];
            if ((read->view != REDDO2D_SHEET_SIDE) || (read->given != 0u) || (other == REDDO2D_NONE) ||
                (room->ids.reach[other].level != room->ids.reach[limb].level))
            {
                continue;
            }
            if (room->images == CUT_IMAGES)
            {
                return REDDO2D_TABLE_FULL;
            }
            CutImage *const made = &room->image[room->images];
            *made = *read;
            made->bone = cut_bone_across(room, cut->args->skeleton_read, read->bone, limb);
            made->far = 1u;
            room->images += 1u;
        }
    }
    // a part with two bones, as the plates of a shoulder, goes on the one that the side hides too
    for (unsigned int at = 0u; at < images; at += 1u)
    {
        const CutImage *const read = &room->image[at];
        const Reddo2dSheetLayer *const own = &cut->args->layers_read[read->layer];
        if ((read->view != REDDO2D_SHEET_SIDE) || (own->bone == EMBED_NULL) || (own->other == EMBED_NULL))
        {
            continue;
        }
        const unsigned int one = cut_bone_named(cut->args->skeleton_read, own->bone);
        const unsigned int two = cut_bone_named(cut->args->skeleton_read, own->other);
        const unsigned int bone = (read->bone == one) ? two : one;
        int shows = 0;
        for (unsigned int other = 0u; !shows && (other < images); other += 1u)
        {
            shows = (room->image[other].view == REDDO2D_SHEET_SIDE) && (room->image[other].bone == bone) &&
                    cut_name_same(cut->args->layers_read[room->image[other].layer].name, own->name);
        }
        if (!shows && (room->images == CUT_IMAGES))
        {
            return REDDO2D_TABLE_FULL;
        }
        if (!shows)
        {
            CutImage *const made = &room->image[room->images];
            *made = *read;
            made->bone = bone;
            made->far = CUT_FAR_PART;
            room->images += 1u;
        }
    }
    return REDDO2D_READ;
}

// the name of the slot of `image` onto the new text
static void cut_slot_named(const Cut *cut, VerbaLinea *out, const CutImage *image)
{
    mmgr_line_put(out, cut->args->skeleton_read->bones[image->bone].name);
    mmgr_line_ch(out, '.');
    mmgr_line_put(out, image->name);
}

// the `slot` of `image` onto the new text
static void cut_slot_put(const Cut *cut, VerbaLinea *out, const CutImage *image)
{
    skeleton_statement_put(out, SKELETON_RULES_SLOT);
    cut_slot_named(cut, out, image);
    if (image->view == REDDO2D_SHEET_FRONT)
    {
        skeleton_key_word_put(out, SKELETON_RULES_SLOT, STATEMENT_NAME, 0u);
        mmgr_line_put(out, "art_front");
    }
    mmgr_line_ch(out, '\n');
}

// the name of the `slot` of the drawing `round` between two views onto the new text
static void cut_round_named(const Cut *cut, VerbaLinea *out, const CutImage *round)
{
    mmgr_line_put(out, cut->args->skeleton_read->bones[round->bone].name);
    mmgr_line_put(out, ".round_");
    mmgr_line_put(out, s_cut_view[round->view]);
    mmgr_line_put(out, (round->behind != 0u) ? "_behind" : "");
}

// The place of the image whose `slot` comes before that of the drawing `round`: the last one of its bone in its view.
// The trunk goes after the legs and before the next arm of the sheet, as a part of it can lie over the arms
static unsigned int cut_round_place(const Cut *cut, const CutImage *round)
{
    const CutRoom *const room = cut->room;
    const int trunk = (round->bone == room->ids.turn[REDDO2D_TURN_BODY]) && (round->behind == 0u);
    unsigned int place = REDDO2D_NONE;
    unsigned int last = 0u;
    unsigned int legs = 0u;
    for (unsigned int at = 0u; at < room->images; at += 1u)
    {
        const CutImage *const image = &room->image[at];
        legs = ((image->view == round->view) && (image->far == 0u) && cut_image_low(room, image)) ? at : legs;
    }
    int arms = 0;
    for (unsigned int at = 0u; at < room->images; at += 1u)
    {
        const CutImage *const image = &room->image[at];
        const unsigned int limb = room->limb[image->bone];
        const int here = (image->view == round->view) && (image->far == 0u);
        const int own =
            here && (image->bone == round->bone) && (image->given == 0u) && (image->behind == round->behind);
        arms = arms || (here && (at > legs) && (image->given == 0u) && (limb != REDDO2D_NONE) &&
                        (room->ids.reach[limb].level != 0u));
        last = here ? at : last;
        place = (own && (!trunk || !arms || (place == REDDO2D_NONE) || (place < legs))) ? at : place;
    }
    // a part that the sheet draws between two views alone comes after each other one
    return (place != REDDO2D_NONE) ? place : last;
}

// the `slot` of each bone with a drawing between two views whose place is after the image `at`, onto the new text
static void cut_rounds_slots_put(const Cut *cut, VerbaLinea *out, unsigned int at)
{
    const CutRoom *const room = cut->room;
    for (unsigned int round = 0u; round < room->rounds; round += 1u)
    {
        const CutImage *const own = &room->round[round];
        int first = cut_round_place(cut, own) == at;
        for (unsigned int before = 0u; first && (before < round); before += 1u)
        {
            const CutImage *const other = &room->round[before];
            first = (other->bone != own->bone) || (other->view != own->view) || (other->behind != own->behind);
        }
        if (first)
        {
            skeleton_statement_put(out, SKELETON_RULES_SLOT);
            cut_round_named(cut, out, own);
            mmgr_line_ch(out, '\n');
        }
    }
}

// 1 where the image `at` is a thing in a hand that the sheet draws under the legs in a view between the back and a
// side. The body is then before it, and its `slot` comes before each other one
static int cut_image_under(const CutRoom *room, unsigned int at)
{
    const CutImage *const image = &room->image[at];
    int under =
        (image->given != 0u) && ((image->view == REDDO2D_SHEET_BACK_LEFT) || (image->view == REDDO2D_SHEET_BACK_RIGHT));
    for (unsigned int before = 0u; under && (before < at); before += 1u)
    {
        under = (room->image[before].view != image->view) || !cut_image_low(room, &room->image[before]);
    }
    return under;
}

// The `slot` of each image, those of the hidden limbs first. From the side, an image that hangs behind the legs comes
// after the last one of a leg
static void cut_slots_put(const Cut *cut, VerbaLinea *out)
{
    // the hidden limbs, then what the sheet shows, and last the hidden parts that go over a limb
    static const unsigned int s_order[3] = {1u, 0u, CUT_FAR_PART};
    const CutRoom *const room = cut->room;
    unsigned int last = REDDO2D_NONE;
    for (unsigned int at = 0u; at < room->images; at += 1u)
    {
        const CutImage *const image = &room->image[at];
        const int leg = (image->view == REDDO2D_SHEET_SIDE) && (image->far == 0u) && cut_image_low(room, image);
        last = leg ? at : last;
    }
    for (unsigned int at = 0u; at < room->images; at += 1u)
    {
        if (cut_image_under(room, at))
        {
            cut_slot_put(cut, out, &room->image[at]);
        }
    }
    for (unsigned int step = 0u; step < 3u; step += 1u)
    {
        for (unsigned int at = 0u; at < cut->room->images; at += 1u)
        {
            const CutImage *const image = &cut->room->image[at];
            const int waits = (last != REDDO2D_NONE) && (image->view == REDDO2D_SHEET_SIDE) && (image->behind != 0u);
            if ((image->far != s_order[step]) || waits || cut_image_joins(image) || cut_image_under(room, at))
            {
                continue;
            }
            cut_slot_put(cut, out, image);
            if (image->far == 0u)
            {
                cut_rounds_slots_put(cut, out, at);
            }
            for (unsigned int other = 0u; (at == last) && (other < room->images); other += 1u)
            {
                if ((room->image[other].view == REDDO2D_SHEET_SIDE) && (room->image[other].behind != 0u))
                {
                    cut_slot_put(cut, out, &room->image[other]);
                }
            }
        }
    }
}

// the number `value` of the key at the place `place` of a region onto the new text
static void cut_number_put(VerbaLinea *out, unsigned int place, float value, double round)
{
    skeleton_key_word_put(out, SKELETON_RULES_REGION, STATEMENT_NUMBER, place);
    dopesheet_number_put(out, arith_round((double)value * round) / round);
}

// The rest of the attachment of `image` after its name onto the new text: its kind, its path, its place and its size
static void cut_region_put(const Cut *cut, VerbaLinea *out, const CutImage *image)
{
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, skeleton_words()[SKELETON_WORDS_TYPE].words[REDDO2D_ATTACHMENT_REGION]);
    mmgr_line_put(out, " path ");
    mmgr_line_put(out, cut->args->folder);
    mmgr_line_ch(out, '/');
    mmgr_line_put(out, image->name);
    cut_number_put(out, REDDO2D_ATTACHMENT_X, image->x, 100.0);
    cut_number_put(out, REDDO2D_ATTACHMENT_Y, image->y, 100.0);
    cut_number_put(out, REDDO2D_ATTACHMENT_ROTATION, image->rotation, 100.0);
    cut_number_put(out, REDDO2D_ATTACHMENT_SCALE_X, image->scale_x, 1000.0);
    cut_number_put(out, REDDO2D_ATTACHMENT_SCALE_Y, image->scale_y, 1000.0);
    // the sides of an image are far inside a float
    cut_number_put(out, REDDO2D_ATTACHMENT_WIDTH, (float)image->width, 1.0);
    cut_number_put(out, REDDO2D_ATTACHMENT_HEIGHT, (float)image->height, 1.0);
    mmgr_line_ch(out, '\n');
}

// The skin of the image `image`, EMBED_NULL for the skin `default`
static const char *cut_skin_of(const Cut *cut, const CutImage *image)
{
    return cut->args->layers_read[image->layer].skin;
}

// an attachment of the `slot` of `image` for the yaw `yaw`, onto the new text
static void cut_yaw_attached(const Cut *cut, VerbaLinea *out, const CutImage *image, unsigned int yaw)
{
    skeleton_statement_put(out, SKELETON_RULES_ATTACHMENT);
    cut_slot_named(cut, out, image);
    mmgr_line_put(out, ".art_");
    mmgr_line_decimal(out, yaw, 1u);
    cut_region_put(cut, out, image);
}

// The attachments of the image `image` onto the new text. A thing that a hand holds shows in the views between two
// others too. Where the sheet does not draw it from the right, it shows its drawing from the left. It does not turn
// round, as it points away from that hand. Where the sheet has none of both, it shows its front or its back
static void cut_image_attached(const Cut *cut, VerbaLinea *out, const CutImage *image)
{
    const unsigned int view = image->view;
    const int front =
        (view == REDDO2D_SHEET_FRONT) || (view == REDDO2D_SHEET_FRONT_LEFT) || (view == REDDO2D_SHEET_FRONT_RIGHT);
    const unsigned int left = front ? REDDO2D_SHEET_FRONT_LEFT : REDDO2D_SHEET_BACK_LEFT;
    const unsigned int right = front ? REDDO2D_SHEET_FRONT_RIGHT : REDDO2D_SHEET_BACK_RIGHT;
    const int whole = view <= REDDO2D_SHEET_BACK;
    if (whole)
    {
        skeleton_statement_put(out, SKELETON_RULES_ATTACHMENT);
        cut_slot_named(cut, out, image);
        mmgr_line_put(out, ".art_");
        mmgr_line_put(out, s_cut_view[view]);
        cut_region_put(cut, out, image);
    }
    const int alone = whole && (view != REDDO2D_SHEET_SIDE) && (image->given != 0u) && (cut->room->rounds != 0u) &&
                      !sheet_cut_has(cut, left);
    if (alone || (view == left))
    {
        cut_yaw_attached(cut, out, image, front ? 315u : 225u);
    }
    if ((view == right) || ((alone || (view == left)) && !sheet_cut_has(cut, right)))
    {
        cut_yaw_attached(cut, out, image, front ? 45u : 135u);
    }
}

// The skin `skin` with the attachment of each of its images. The skin `default` has the drawings between the views too
static void cut_skin_put(const Cut *cut, VerbaLinea *out, const char *skin)
{
    const CutRoom *const room = cut->room;
    skeleton_statement_put(out, SKELETON_RULES_SKIN);
    mmgr_line_put(out, (skin != EMBED_NULL) ? skin : "default");
    mmgr_line_ch(out, '\n');
    for (unsigned int at = 0u; at < room->images; at += 1u)
    {
        if (!cut_image_joins(&room->image[at]) && cut_name_same(cut_skin_of(cut, &room->image[at]), skin))
        {
            cut_image_attached(cut, out, &room->image[at]);
        }
    }
    for (unsigned int at = 0u; (skin == EMBED_NULL) && (at < room->rounds); at += 1u)
    {
        skeleton_statement_put(out, SKELETON_RULES_ATTACHMENT);
        cut_round_named(cut, out, &room->round[at]);
        mmgr_line_put(out, ".art_");
        mmgr_line_decimal(out, room->round[at].yaw, 1u);
        cut_region_put(cut, out, &room->round[at]);
    }
    skeleton_end_put(out);
}

// the skin `default`, and then each other skin of the images once
static void cut_skins_put(const Cut *cut, VerbaLinea *out)
{
    const CutRoom *const room = cut->room;
    cut_skin_put(cut, out, EMBED_NULL);
    for (unsigned int at = 0u; at < room->images; at += 1u)
    {
        const char *const skin = cut_skin_of(cut, &room->image[at]);
        int first = skin != EMBED_NULL;
        for (unsigned int before = 0u; first && (before < at); before += 1u)
        {
            first = !cut_name_same(cut_skin_of(cut, &room->image[before]), skin);
        }
        if (first)
        {
            cut_skin_put(cut, out, skin);
        }
    }
}

// the lines of the text from the walk to the line `line`, or to the end for 0
static void cut_lines_put(MergeWalk *walk, VerbaLinea *out, unsigned int line)
{
    const unsigned int from = walk->at;
    merge_walked(walk, (line != 0u) ? line : 0xffffffffu);
    (void)mmgr_line_put_n(out, walk->text.text + from, walk->at - from);
    if ((walk->at > from) && (walk->text.text[walk->at - 1u] != '\n'))
    {
        mmgr_line_ch(out, '\n');
    }
}

// The animations of the body onto the new text. With a pose, they are those of that pose alone
static void cut_animations_put(const Cut *cut, MergeWalk *walk, VerbaLinea *out)
{
    const Reddo2dSkeleton *const skeleton = cut->args->skeleton_read;
    if ((cut->args->pose == EMBED_NULL) || (skeleton->count.animations == 0u))
    {
        cut_lines_put(walk, out, 0u);
        return;
    }
    const embed_word length =
        EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = cut->args->pose, .cap = REDDO2D_CHAIN_BYTES);
    cut_lines_put(walk, out, skeleton->animations[0].line);
    for (unsigned int at = 0u; at < skeleton->count.animations; at += 1u)
    {
        const unsigned int line =
            ((at + 1u) < skeleton->count.animations) ? skeleton->animations[at + 1u].line : 0xffffffffu;
        // the name of the pose, a line, and the rest of the name
        const char *const name = skeleton->animations[at].name;
        const int own = EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = name, .other = cut->args->pose,
                                   .other_len = length, .cap = REDDO2D_CHAIN_BYTES) &&
                        (name[length] == '_');
        if (own)
        {
            cut_lines_put(walk, out, line);
        }
        merge_walked(walk, line);
    }
}

unsigned int reddo2d_sheet_cut_made(const Reddo2dSheetCutCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    Cut cut = {.args = args, .unit = (args->scale > 0.0f) ? (1.0f / args->scale) : 1.0f};
    cut.room = g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(CutRoom), args->owner);
    if (cut.room == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = cut.room, .val = 0u, .bytes = EMBED_SIZEOF(CutRoom));
    const unsigned int chains =
        EMBED_CALL(reddo2d_bone_id.found, Reddo2dBoneIdCfg, .skeleton_read = skeleton, .ids_out = &cut.room->ids);
    const int fits = args->layers <= REDDO2D_SHEET_LAYERS;
    const int body = (chains != 0u) && (cut.room->ids.turn[REDDO2D_TURN_BODY] != REDDO2D_NONE);
    unsigned int answer = body ? (fits ? REDDO2D_READ : REDDO2D_TABLE_FULL) : REDDO2D_RANGE;
    unsigned int poses = 0u;
    for (unsigned int view = 0u; view < REDDO2D_SHEET_VIEWS; view += 1u)
    {
        poses += (cut_pose_found(args, view) < skeleton->count.animations) ? 1u : 0u;
    }
    const int known = (args->pose == EMBED_NULL) || (poses != 0u);
    answer = ((answer == REDDO2D_READ) && !known) ? REDDO2D_NAME_UNKNOWN : answer;
    cut_limbs_found(cut.room, skeleton);
    for (unsigned int view = 0u; (answer == REDDO2D_READ) && (view < REDDO2D_SHEET_VIEWS); view += 1u)
    {
        answer = cut_layers_put(&cut, view);
    }
    answer = (answer == REDDO2D_READ) ? cut_hidden_put(&cut) : answer;
    answer = (answer == REDDO2D_READ) ? sheet_rounds_put(&cut) : answer;
    for (unsigned int at = cut.room->images; at > 0u; at -= 1u)
    {
        // an image of a hidden limb has the cell of another one
        if (cut.room->image[at - 1u].far == 0u)
        {
            g_platform_guard->buf_release(cut.room->image[at - 1u].pixels, args->owner);
        }
    }
    if (answer == REDDO2D_READ)
    {
        VerbaLinea *const out = &args->text_out->line;
        MergeWalk walk = {.text = {args->text, args->length}, .at = 0u, .line = 1u};
        cut_lines_put(&walk, out, edit_slot_line(skeleton));
        cut_slots_put(&cut, out);
        cut_lines_put(&walk, out, edit_skin_line(skeleton));
        cut_skins_put(&cut, out);
        cut_animations_put(&cut, &walk, out);
        answer = mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_NO_CELL;
    }
    g_platform_guard->buf_release(cut.room, args->owner);
    return answer;
}
