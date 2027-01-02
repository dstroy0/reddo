// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sheet_cut.c: the layers of a character sheet on the bones of a body (sheet_cut.h). Each bone is a line in a view,
// from its origin to its end. A limb is the two bones of a chain and the bones at its end.
//
// A layer lies along a limb where most of its pixels are near to the lines of that limb. Each pixel then goes to the
// nearest line. The pixels round a joint go to the two bones that meet there, and thus a bend opens no gap. A part that
// is too small for an image of its own stays with the larger one
#include "sheet_cut.h"

#include "ascii_persona_bitorum/ascii_persona_bitorum.h"
#include "base/arith/arith.h"
#include "bone_id.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "dopesheet_internal.h"
#include "edit_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "merge_internal.h"
#include "turn.h"

// how near to the line of a limb its pixels are, as a part of the length of its first bone
#define CUT_NEAR 0.28f
// the part of the pixels of a layer that lie along its limb at least
#define CUT_ALONG 0.75f
// the part of the pixels of a layer that an image of its own has at least
#define CUT_PART 0.2f
// the yaw of each view. The side of a sheet looks to the left
static const double s_cut_yaw[REDDO2D_SHEET_VIEWS] = {0.0, 270.0, 180.0};
static const char *const s_cut_view[REDDO2D_SHEET_VIEWS] = {"front", "side", "back"};

// A line of a bone in a view: its two ends
typedef struct
{
    float from[2];
    float to[2];
} CutLine;

// An image on a bone: the bone, its view, its name, and its place there. `far` is 1 for an image of the limb that the
// view hides
typedef struct
{
    unsigned int bone;
    unsigned int view;
    char name[REDDO2D_SHEET_NAME];
    float x;
    float y;
    float rotation;
    float scale_x;
    float scale_y;
    unsigned int width;
    unsigned int height;
    unsigned int far;
} CutImage;

// Where a layer went: on a bone of the body whole, or along a limb of the level `level`. `bone` is REDDO2D_NONE for a
// limb, and `went` is 0 for a layer that went nowhere
typedef struct
{
    unsigned int went;
    unsigned int bone;
    unsigned int level;
} CutWay;

// The room of a cut: the identities of the body, and the place and the line of each bone in the view at work. `limb`
// has the chain of each bone, REDDO2D_NONE for a bone of none, and `end` is 1 for a bone past the two of a chain. Last
// are the images with their count
typedef struct
{
    Reddo2dBoneIds ids;
    Reddo2dTurnPlace place[REDDO2D_BONES];
    CutLine line[REDDO2D_BONES];
    unsigned int limb[REDDO2D_BONES];
    CutImage image[REDDO2D_SLOTS];
    unsigned int images;
    CutWay way[REDDO2D_SHEET_LAYERS];
} CutRoom;

// The cut: its values, the units of the body for a pixel of the sheet, and its room. Last is the layer at work with the
// box of its pixels
typedef struct
{
    const Reddo2dSheetCutCfg *args;
    float unit;
    CutRoom *room;
    const Raster *layer;
    Rect box;
} Cut;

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

// the bones of the view `view` in its room: their places and their lines
static unsigned int cut_view_read(Cut *cut, unsigned int view)
{
    const Reddo2dSkeleton *const skeleton = cut->args->skeleton_read;
    CutRoom *const room = cut->room;
    const unsigned int answer =
        EMBED_CALL(reddo2d_turn.viewed, Reddo2dTurnCfg, .skeleton_read = skeleton, .yaws_read = &s_cut_yaw[view],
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

// The limb that the layer at work lies along in the view `view`, REDDO2D_NONE for none. Two limbs that the side shows
// one behind the other are at the same place, and `far` picks the one that is farther from the viewer. `way` is the way
// of the layer on the front, and its limb then has the level of that one
static unsigned int cut_limb_found(const Cut *cut, unsigned int view, int far, const CutWay *way)
{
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
        const int same = (found != REDDO2D_NONE) && (arith_abs_f32(part - most) < 0.1f) && (view == REDDO2D_SHEET_SIDE);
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
    CutWay way = {0u, REDDO2D_NONE, 0u};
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

// 1 where a layer of the view of the layer `layer` with its name comes after it. The sheet draws the farther one first
static int cut_named_later(const Reddo2dSheetCutCfg *args, unsigned int layer)
{
    const Reddo2dSheetLayer *const own = &args->layers_read[layer];
    int later = 0;
    for (unsigned int at = layer + 1u; !later && (at < args->layers); at += 1u)
    {
        later = (args->layers_read[at].view == own->view) &&
                EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->layers_read[at].name, .other = own->name,
                           .cap = REDDO2D_SHEET_NAME);
    }
    return later;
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

// The name of the image of the layer `layer` on the bone `bone` into `name`: its view, its number and its layer. The
// first bone of a limb adds `upper` where a joint cuts the layer, and the next ones `lower`
static void cut_image_named(const Cut *cut, unsigned int layer, unsigned int part, char *name)
{
    static const char *const s_part[] = {"", "_upper", "_lower"};
    const Reddo2dSheetLayer *const own = &cut->args->layers_read[layer];
    VerbaLinea line = mmgr_line_over(name, REDDO2D_SHEET_NAME);
    mmgr_line_put(&line, s_cut_view[own->view]);
    mmgr_line_ch(&line, '_');
    mmgr_line_decimal(&line, cut->room->images, 3u);
    mmgr_line_ch(&line, '_');
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = own->name, .cap = REDDO2D_SHEET_NAME);
    for (embed_word at = 0u; at < length; at += 1u)
    {
        // a name of a file and of a chain takes the letters and the digits, and each other byte is a line
        const int plain =
            EMBED_CALL(ascii.in, AsciiCfg, .type = MMGR_ASCII_ALNUM, .byte = (embed_u8)own->name[at]) != 0;
        mmgr_line_ch(&line, plain ? own->name[at] : '_');
    }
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

// the image of the layer `layer` on the bone `bone`, put and kept. `part` is the place of its bone in the limb
static unsigned int cut_image_put(Cut *cut, unsigned int layer, unsigned int limb, unsigned int bone, unsigned int part,
                                  const unsigned int *takes)
{
    const Reddo2dSheetCutCfg *const args = cut->args;
    CutRoom *const room = cut->room;
    const unsigned int view = args->layers_read[layer].view;
    if (room->images == REDDO2D_SLOTS)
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
    for (int y = 0; y < own.height; y += 1)
    {
        EMBED_CALL(memor.move_down, MemoriaCfg, .dst = &pixels[(embed_word)y * (embed_word)own.width],
                   .src = &pixels[((embed_word)(own.y + y) * width) + (embed_word)own.x],
                   .bytes = (embed_word)own.width * EMBED_SIZEOF(Color));
    }
    CutImage *const image = &room->image[room->images];
    *image =
        (CutImage){.bone = bone, .view = view, .width = (unsigned int)own.width, .height = (unsigned int)own.height};
    cut_image_named(cut, layer, part, image->name);
    const float middle[2] = {
        (((float)(cut->box.x + own.x) + (0.5f * (float)own.width)) - args->places_read[view][0]) * cut->unit,
        (((float)(cut->box.y + own.y) + (0.5f * (float)own.height)) - args->places_read[view][1]) * cut->unit};
    cut_image_placed(cut, image, middle);
    const Raster raster = {.width = image->width, .height = image->height, .pixels = pixels};
    const unsigned int answer = args->image_put(args->context, image->name, &raster);
    room->images += (answer == REDDO2D_READ) ? 1u : 0u;
    g_platform_guard->buf_release(pixels, args->owner);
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
        cut->layer = args->layer_read(args->context, layer);
        if (cut->layer == EMBED_NULL)
        {
            return REDDO2D_UNREAD;
        }
        if (!cut_boxed(cut))
        {
            continue;
        }
        if (own->bone != EMBED_NULL)
        {
            const unsigned int bone = cut_bone_named(args->skeleton_read, own->bone);
            answer = (bone != REDDO2D_NONE) ? cut_image_put(cut, layer, REDDO2D_NONE, bone, 0u, EMBED_NULL)
                                            : REDDO2D_NAME_UNKNOWN;
            continue;
        }
        CutWay way = cut_way_found(cut, layer);
        const int whole = (way.went != 0u) && (way.bone != REDDO2D_NONE);
        const unsigned int limb = whole ? REDDO2D_NONE : cut_limb_found(cut, view, cut_named_later(args, layer), &way);
        const unsigned int bone = whole ? way.bone : cut_body_found(cut, view);
        answer = (limb != REDDO2D_NONE) ? cut_limb_put(cut, layer, limb)
                                        : cut_image_put(cut, layer, REDDO2D_NONE, bone, 0u, EMBED_NULL);
        cut->room->way[layer] = (CutWay){1u, (limb != REDDO2D_NONE) ? REDDO2D_NONE : bone,
                                         (limb != REDDO2D_NONE) ? cut->room->ids.reach[limb].level : 0u};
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
            shows = (room->image[at].view == REDDO2D_SHEET_SIDE) && (room->limb[room->image[at].bone] == limb);
        }
        for (unsigned int at = 0u; !shows && (at < images); at += 1u)
        {
            const CutImage *const read = &room->image[at];
            const unsigned int other = room->limb[read->bone];
            if ((read->view != REDDO2D_SHEET_SIDE) || (other == REDDO2D_NONE) ||
                (room->ids.reach[other].level != room->ids.reach[limb].level))
            {
                continue;
            }
            if (room->images == REDDO2D_SLOTS)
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
    return REDDO2D_READ;
}

// the name of the slot of `image` onto the new text
static void cut_slot_named(const Cut *cut, VerbaLinea *out, const CutImage *image)
{
    mmgr_line_put(out, cut->args->skeleton_read->bones[image->bone].name);
    mmgr_line_ch(out, '.');
    mmgr_line_put(out, image->name);
}

// the slot of each image, those of the hidden limbs first
static void cut_slots_put(const Cut *cut, VerbaLinea *out)
{
    for (unsigned int step = 0u; step < 2u; step += 1u)
    {
        for (unsigned int at = 0u; at < cut->room->images; at += 1u)
        {
            const CutImage *const image = &cut->room->image[at];
            if (image->far == step)
            {
                continue;
            }
            skeleton_statement_put(out, SKELETON_RULES_SLOT);
            cut_slot_named(cut, out, image);
            if (image->view == REDDO2D_SHEET_FRONT)
            {
                skeleton_key_word_put(out, SKELETON_RULES_SLOT, STATEMENT_NAME, 0u);
                mmgr_line_put(out, "art_front");
            }
            mmgr_line_ch(out, '\n');
        }
    }
}

// the number `value` of the key at the place `place` of a region onto the new text
static void cut_number_put(VerbaLinea *out, unsigned int place, float value, double round)
{
    skeleton_key_word_put(out, SKELETON_RULES_REGION, STATEMENT_NUMBER, place);
    dopesheet_number_put(out, arith_round((double)value * round) / round);
}

// the attachment of each image in the skin `default`
static void cut_skin_put(const Cut *cut, VerbaLinea *out)
{
    skeleton_statement_put(out, SKELETON_RULES_SKIN);
    mmgr_line_put(out, "default\n");
    for (unsigned int at = 0u; at < cut->room->images; at += 1u)
    {
        const CutImage *const image = &cut->room->image[at];
        skeleton_statement_put(out, SKELETON_RULES_ATTACHMENT);
        cut_slot_named(cut, out, image);
        mmgr_line_put(out, ".art_");
        mmgr_line_put(out, s_cut_view[image->view]);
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
    skeleton_end_put(out);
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
    cut_limbs_found(cut.room, skeleton);
    for (unsigned int view = 0u; (answer == REDDO2D_READ) && (view < REDDO2D_SHEET_VIEWS); view += 1u)
    {
        answer = cut_layers_put(&cut, view);
    }
    answer = (answer == REDDO2D_READ) ? cut_hidden_put(&cut) : answer;
    if (answer == REDDO2D_READ)
    {
        VerbaLinea *const out = &args->text_out->line;
        MergeWalk walk = {.text = {args->text, args->length}, .at = 0u, .line = 1u};
        cut_lines_put(&walk, out, edit_slot_line(skeleton));
        cut_slots_put(&cut, out);
        cut_lines_put(&walk, out, edit_skin_line(skeleton));
        cut_skin_put(&cut, out);
        cut_lines_put(&walk, out, 0u);
        answer = mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_NO_CELL;
    }
    g_platform_guard->buf_release(cut.room, args->owner);
    return answer;
}
