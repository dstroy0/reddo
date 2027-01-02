// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// scene_outline.c: the outlines of the sprite renderer shadow casters, as Unity's Shadow Caster 2D takes the shape of a
// sprite. The shape of a frame at a cutoff is its pixels whose alpha is at or above that cutoff. The trace starts at
// the first such pixel in the order of the rows. It keeps that pixel and each pixel that touches the shape at a side or
// at a corner.
//
// The trace goes on the lines between the pixels, with the shape at the left of its way. Thus the outside is at the
// right, as the edges of a box caster have it. A point of the outline is a corner where the way turns.
//
// The first point of an outline is the start of the trace. Each next point is the corner farthest from the lines of
// the points before it. The points stop where no corner is more than half a pixel off a line.
//
// Each picture of a live skeleton has an outline too, and the draw of the shadows puts it through the triangles of the
// picture (scene_light.c).
//
// Each frame of each sprite of pixels has an outline at each cutoff of the scene. A first pass counts the points, and
// the cell of the outlines then takes their count. A second pass writes them
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"
#include "scene_internal.h"

// The square of the distance in pixels that a corner must pass to come into a simplified outline. It is half of the
// diagonal of a pixel. A stair of single pixels lies at that distance from its line, and the outline drops it. An arm
// one pixel wide lies a whole pixel off, and the outline keeps its corners
#define OUTLINE_TOLERANCE 0.5

// The frame of a trace. It holds the pixels of its top left in its image and the pixels of a row of that image. Then
// it holds the width and the height of the frame, and the least alpha of a pixel of the shape, 1 at least
typedef struct
{
    const Color *pixels;
    unsigned int stride;
    unsigned int width;
    unsigned int height;
    embed_u32 cutoff;
} OutlineFrame;

// whether the pixel `x`, `y` of `frame` has an alpha at or above its cutoff, 0 for a pixel past the frame
static int outline_inside(const OutlineFrame *frame, embed_i32 x, embed_i32 y)
{
    // a place 0 or more holds in an unsigned int
    const int on = (x >= 0) && (y >= 0) && ((unsigned int)x < frame->width) && ((unsigned int)y < frame->height);
    return on && ((frame->pixels[((unsigned int)y * frame->stride) + (unsigned int)x] >> 24u) >= frame->cutoff);
}

// The first pixel of `frame` in the order of the rows whose alpha is at or above its cutoff, into `start`. Each row
// jumps over its words of 0. The answer is 0 where the frame has no such pixel
static int outline_start(const OutlineFrame *frame, embed_i32 start[2])
{
    for (unsigned int y = 0u; y < frame->height; y += 1u)
    {
        const Color *const row = &frame->pixels[y * frame->stride];
        unsigned int x = 0u;
        while (x < frame->width)
        {
            const embed_word clear =
                EMBED_CALL(memor.run, MemoriaCfg, .src = &row[x],
                           .bytes = (embed_word)(frame->width - x) * EMBED_SIZEOF(Color), .val = 0u);
            // the words of 0 in a row are fewer than its width, which an unsigned int holds
            x += (unsigned int)(clear / EMBED_SIZEOF(Color));
            if ((x < frame->width) && ((row[x] >> 24u) >= frame->cutoff))
            {
                // a place in a frame holds in an embed_i32
                start[0] = (embed_i32)x;
                start[1] = (embed_i32)y;
                return 1;
            }
            x += 1u;
        }
    }
    return 0;
}

// Whether the pixel beside the line from the corner `corner` on the way `way` is in the shape. It is the pixel at the
// left of that line, or at its right where `right` is 1
static int outline_beside(const OutlineFrame *frame, const embed_i32 corner[2], const embed_i32 way[2], int right)
{
    const embed_i32 across = right ? (way[0] - way[1]) : (way[0] + way[1]);
    const embed_i32 down = right ? (way[0] + way[1]) : (way[1] - way[0]);
    return outline_inside(frame, corner[0] + ((across > 0) ? 0 : -1), corner[1] + ((down > 0) ? 0 : -1));
}

// The corners of the outline of `frame` from the pixel `start`, each where the way turns, into `points`. Each point is
// from the origin of the sprite at `left`, `top` of the frame. Where `points` is EMBED_NULL the walk counts them alone.
// The answer is the count of the corners, 0 where the walk passes the steps that a frame of its size allows
static unsigned int outline_walked(const OutlineFrame *frame, const embed_i32 start[2], embed_i32 left, embed_i32 top,
                                   embed_i32 (*points)[2])
{
    const unsigned long long steps =
        4ULL * ((unsigned long long)frame->width + 1ULL) * ((unsigned long long)frame->height + 1ULL);
    embed_i32 corner[2] = {start[0], start[1]};
    embed_i32 way[2] = {0, 1};
    unsigned int count = 0u;
    for (unsigned long long step = 0ULL; step < steps; step += 1ULL)
    {
        corner[0] += way[0];
        corner[1] += way[1];
        // The way turns right where the pixel at its right is in the shape. Else it goes on where the pixel at its left
        // is in the shape, and else it turns left
        const int right = outline_beside(frame, corner, way, 1);
        const int ahead = outline_beside(frame, corner, way, 0);
        const embed_i32 turned[2] = {right ? -way[1] : (ahead ? way[0] : way[1]),
                                     right ? way[0] : (ahead ? way[1] : -way[0])};
        if ((turned[0] != way[0]) || (turned[1] != way[1]))
        {
            if (points != EMBED_NULL)
            {
                points[count][0] = left + corner[0];
                points[count][1] = top + corner[1];
            }
            count += 1u;
        }
        way[0] = turned[0];
        way[1] = turned[1];
        if ((corner[0] == start[0]) && (corner[1] == start[1]) && (way[0] == 0) && (way[1] == 1))
        {
            return count;
        }
    }
    return 0u;
}

// The square of the distance of the point `point` from the line through `from` and `to`, in pixels. Where the two are
// one point, it is the square of the distance from that point
static double outline_off(const embed_i32 point[2], const embed_i32 from[2], const embed_i32 to[2])
{
    const double way_x = (double)(to[0] - from[0]);
    const double way_y = (double)(to[1] - from[1]);
    const double gap_x = (double)(point[0] - from[0]);
    const double gap_y = (double)(point[1] - from[1]);
    const double cross = (way_x * gap_y) - (way_y * gap_x);
    const double length = (way_x * way_x) + (way_y * way_y);
    return (length > 0.0) ? ((cross * cross) / length) : ((gap_x * gap_x) + (gap_y * gap_y));
}

// the place after `from` of the next point that `kept` marks among `count`, and `count` where none follows
static unsigned int outline_next(const unsigned char *kept, unsigned int from, unsigned int count)
{
    const unsigned char *const found =
        EMBED_CALL(memor.chr, MemoriaCfg, .src = &kept[from + 1u], .bytes = (embed_word)(count - from - 1u), .val = 1u);
    // a place among the points is below their count, which an unsigned int holds
    return (found != EMBED_NULL) ? (unsigned int)(found - kept) : count;
}

// The corner of `points` farthest from the line of the two kept points about it, over each such pair in turn. Its
// place goes into `farthest`, and the answer is the square of its distance
static double outline_farthest(const embed_i32 (*points)[2], const unsigned char *kept, unsigned int count,
                               unsigned int *farthest)
{
    double most = 0.0;
    unsigned int from = 0u;
    while (from < count)
    {
        const unsigned int to = outline_next(kept, from, count);
        for (unsigned int at = from + 1u; at < to; at += 1u)
        {
            const double off = outline_off(points[at], points[from], points[to % count]);
            *farthest = (off > most) ? at : *farthest;
            most = (off > most) ? off : most;
        }
        from = to;
    }
    return most;
}

// The points that the outline of `shape` keeps, from the origin of the sprite at `left`, `top` of the frame. Their
// count goes into `kept_out`, and the points go into `put` where it is not EMBED_NULL. The trace takes one cell from
// `owner` for the corners and their marks, and gives it back. The answer is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int outline_kept(const OutlineFrame *shape, embed_i32 left, embed_i32 top, embed_i32 (*put)[2],
                                 unsigned int *kept_out, const CellOwner *owner)
{
    *kept_out = 0u;
    embed_i32 start[2] = {0, 0};
    const unsigned int count = outline_start(shape, start) ? outline_walked(shape, start, left, top, EMBED_NULL) : 0u;
    if (count == 0u)
    {
        return REDDO2D_READ;
    }
    unsigned char *const cell =
        g_platform_guard->temporary_buf_alloc(((embed_word)count * EMBED_SIZEOF(embed_i32[2])) + count, owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    embed_i32(*const points)[2] = (embed_i32(*)[2])(void *)cell;
    unsigned char *const kept = &cell[(embed_word)count * EMBED_SIZEOF(embed_i32[2])];
    (void)outline_walked(shape, start, left, top, points);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = kept, .bytes = count, .val = 0u);
    kept[0] = 1u;
    unsigned int farthest = 0u;
    while (outline_farthest(points, kept, count, &farthest) > OUTLINE_TOLERANCE)
    {
        kept[farthest] = 1u;
    }
    unsigned int written = 0u;
    for (unsigned int at = 0u; at < count; at = outline_next(kept, at, count))
    {
        if (put != EMBED_NULL)
        {
            put[written][0] = points[at][0];
            put[written][1] = points[at][1];
        }
        written += 1u;
    }
    *kept_out = written;
    g_platform_guard->buf_release(cell, owner);
    return REDDO2D_READ;
}

// A pass over the shapes of a scene. It has the scene, the call, the count of the points so far, and the most points of
// the outline of a picture
typedef struct
{
    Reddo2dScene *scene;
    const Reddo2dSceneCfg *args;
    unsigned int points;
    unsigned int most;
} OutlinePass;

// The outline of the rectangle of `image` at `box`, its left, top, width and height, at the cutoff `cutoff`, with its
// points from `origin`. Where the scene has its cell, the record goes into `record` and the points after those of the
// pass. The answer is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int outline_put(OutlinePass *pass, const Raster *image, const unsigned int box[4],
                                const embed_i32 origin[2], unsigned int cutoff, Reddo2dSceneOutline *record)
{
    const int drawn = image->pixels != EMBED_NULL;
    const OutlineFrame shape = {drawn ? &image->pixels[((embed_word)box[1] * image->width) + box[0]] : EMBED_NULL,
                                image->width, drawn ? box[2] : 0u, box[3], pass->scene->cutoffs[cutoff]};
    embed_i32(*const put)[2] = (record != EMBED_NULL) ? &pass->scene->outline_points[pass->points] : EMBED_NULL;
    unsigned int kept = 0u;
    const unsigned int answer = outline_kept(&shape, origin[0], origin[1], put, &kept, pass->args->owner);
    if (record != EMBED_NULL)
    {
        *record = (Reddo2dSceneOutline){pass->points, kept};
    }
    pass->points += kept;
    pass->most = (kept > pass->most) ? kept : pass->most;
    return answer;
}

// The outlines of the pictures of the live sprite `sprite` at each cutoff, each from the top left of its picture. The
// answer is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int outline_pictures(OutlinePass *pass, unsigned int sprite)
{
    Reddo2dScene *const scene = pass->scene;
    const Reddo2dLive *const live = scene->live[sprite];
    // each frame of a live skeleton is on its one page
    const Raster *const page = &pass->args->images[scene->frames[scene->first[sprite]].image];
    static const embed_i32 s_corner[2] = {0, 0};
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < live->counts.pictures); at += 1u)
    {
        const Reddo2dLivePicture *const picture = &live->pictures[at];
        const unsigned int box[4] = {picture->x, picture->y, picture->width, picture->height};
        for (unsigned int cutoff = 0u; (answer == REDDO2D_READ) && (cutoff < scene->cutoffs_count); cutoff += 1u)
        {
            const embed_word place = ((embed_word)cutoff * scene->pictures_count) + scene->picture_first[sprite] + at;
            answer =
                outline_put(pass, page, box, s_corner, cutoff,
                            (scene->picture_outlines != EMBED_NULL) ? &scene->picture_outlines[place] : EMBED_NULL);
        }
    }
    return answer;
}

// The pass over each frame of each sprite of pixels and over each picture of each live skeleton, at each cutoff. Where
// the scene has no outlines yet, the pass counts the points alone. Else it writes each outline and its points. The
// answer is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int outline_passed(OutlinePass *pass)
{
    Reddo2dScene *const scene = pass->scene;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int sprite = 0u; (answer == REDDO2D_READ) && (sprite < scene->sprites_count); sprite += 1u)
    {
        const int live = scene->live[sprite] != EMBED_NULL;
        // the sprites of one skeleton stand together, and its pictures have their outlines once
        const int again = live && (sprite > 0u) && (scene->live[sprite - 1u] == scene->live[sprite]);
        answer = (live && !again) ? outline_pictures(pass, sprite) : answer;
        const unsigned int frames = live ? 0u : scene->sprites[sprite].frames;
        for (unsigned int index = 0u; (answer == REDDO2D_READ) && (index < frames); index += 1u)
        {
            const unsigned int place = scene->first[sprite] + index;
            const Reddo2dSceneFrame *const frame = &scene->frames[place];
            const unsigned int box[4] = {frame->source_x, frame->source_y, frame->width, frame->height};
            const embed_i32 origin[2] = {frame->left, frame->top};
            for (unsigned int cutoff = 0u; (answer == REDDO2D_READ) && (cutoff < scene->cutoffs_count); cutoff += 1u)
            {
                answer = outline_put(pass, &pass->args->images[frame->image], box, origin, cutoff,
                                     (scene->outlines != EMBED_NULL)
                                         ? &scene->outlines[(cutoff * scene->frames_count) + place]
                                         : EMBED_NULL);
            }
        }
    }
    return answer;
}

// the place of the pictures of each live sprite of `scene` among the pictures of the scene, and their count
static void outline_pictures_counted(Reddo2dScene *scene)
{
    unsigned int pictures = 0u;
    for (unsigned int sprite = 0u; sprite < scene->sprites_count; sprite += 1u)
    {
        const Reddo2dLive *const live = scene->live[sprite];
        const int again = (live != EMBED_NULL) && (sprite > 0u) && (scene->live[sprite - 1u] == live);
        scene->picture_first[sprite] = again ? scene->picture_first[sprite - 1u] : pictures;
        pictures += ((live != EMBED_NULL) && !again) ? live->counts.pictures : 0u;
    }
    scene->pictures_count = pictures;
}

unsigned int reddo2d_scene_outlined(const Reddo2dSceneCfg *args)
{
    Reddo2dScene *const scene = args->scene;
    reddo2d_scene_ended(args);
    outline_pictures_counted(scene);
    OutlinePass counted = {.scene = scene, .args = args};
    const unsigned int answer = outline_passed(&counted);
    const embed_word frames = (embed_word)scene->cutoffs_count * scene->frames_count;
    const embed_word records = frames + ((embed_word)scene->cutoffs_count * scene->pictures_count);
    if ((answer != REDDO2D_READ) || (records == 0u))
    {
        return answer;
    }
    const embed_word record_bytes = records * EMBED_SIZEOF(Reddo2dSceneOutline);
    const embed_word point_bytes = (embed_word)counted.points * EMBED_SIZEOF(embed_i32[2]);
    unsigned int clips = 0u;
    for (unsigned int sprite = 0u; sprite < scene->sprites_count; sprite += 1u)
    {
        clips += (scene->live[sprite] != EMBED_NULL) ? scene->live[sprite]->counts.clips : 0u;
    }
    // A side of a clip gives an outline two points at most for each of its edges that it crosses
    const unsigned int cut_room = (clips != 0u) ? ((2u * counted.most) + REDDO2D_PATH_VERTICES + 4u) : 0u;
    const unsigned int placed = (cut_room != 0u) ? cut_room : counted.most;
    const embed_word placed_bytes = (embed_word)placed * EMBED_SIZEOF(float[2]);
    // four rooms of corners: the outline, and those of the cut
    const embed_word cut_bytes = 4u * (embed_word)cut_room * EMBED_SIZEOF(SceneCorner);
    // The outlines last as long as the scene, past this call: the persistent tier
    unsigned char *const cell = g_platform_guard->persistent_buf_alloc(
        record_bytes + point_bytes + placed_bytes + cut_bytes + ((embed_word)counted.most * EMBED_SIZEOF(float)),
        args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = cell, .bytes = record_bytes, .val = 0u);
    scene->outline_cell = cell;
    scene->outlines = (Reddo2dSceneOutline *)(void *)cell;
    scene->picture_outlines = &scene->outlines[frames];
    scene->outline_points = (embed_i32(*)[2])(void *)&cell[record_bytes];
    scene->outline_points_count = counted.points;
    scene->outline_placed = (float (*)[2])(void *)&cell[record_bytes + point_bytes];
    // each part before the corners has a whole count of 8 bytes, which a double needs
    scene->outline_cut = (cut_room != 0u) ? &cell[record_bytes + point_bytes + placed_bytes] : EMBED_NULL;
    scene->outline_cut_room = cut_room;
    scene->outline_part = (float *)(void *)&cell[record_bytes + point_bytes + placed_bytes + cut_bytes];
    OutlinePass written = {.scene = scene, .args = args};
    return outline_passed(&written);
}

void reddo2d_scene_ended(const Reddo2dSceneCfg *args)
{
    Reddo2dScene *const scene = args->scene;
    g_platform_guard->buf_release(scene->outline_cell, args->owner);
    scene->outline_cell = EMBED_NULL;
    scene->outlines = EMBED_NULL;
    scene->picture_outlines = EMBED_NULL;
    scene->outline_placed = EMBED_NULL;
    scene->outline_part = EMBED_NULL;
    scene->outline_cut = EMBED_NULL;
    scene->outline_cut_room = 0u;
    scene->outline_points = EMBED_NULL;
    scene->outline_points_count = 0u;
    if (scene->light_cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(scene->light_cell, args->owner);
    }
    scene->light_cell = EMBED_NULL;
    scene->light_room = EMBED_NULL;
    scene->light_room_bytes = 0u;
    scene->lamps_gathered = EMBED_NULL;
    scene->lamps = EMBED_NULL;
    scene->lamp_order = EMBED_NULL;
    scene->lamp_order_spare = EMBED_NULL;
    scene->lamp_light = EMBED_NULL;
    scene->lamp_points = EMBED_NULL;
    scene->edges = EMBED_NULL;
    scene->edge_group = EMBED_NULL;
    scene->lamps_room = 0u;
    scene->points_room = 0u;
    scene->edges_room = 0u;
}
