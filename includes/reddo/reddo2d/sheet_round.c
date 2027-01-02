// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sheet_round.c: the drawings of each bone between the views of a sheet (sheet_cut.h). A drawing of the front faces the
// viewer, and a body that walks across at 45 degrees needs one that faces its own way.
//
// Each row of a part is an ellipse round its bone. The front of the sheet gives its width and the side gives its depth.
// The view at a yaw sees half of that ellipse. A point of it takes its color from the front or from the side, whichever
// it faces more.
//
// The names of the layers pair a part of the front with that of the side. A part with no pair that is as wide as the
// bone takes the whole side of the bone. A smaller one, as a buckle, lies on the ellipse of the bone.
//
// The ellipses of the rows beside a row even it out, as the sheet has whole pixels. A part with gaps, as a wing, is
// flat and gets narrow alone.
//
// The first row of a part on the front goes with its first row on the side. The last one goes with the last one, as
// the two drawings can have other ends.
//
// A bone has a row along it and a column across it. The column is the side of the character on the front, and the front
// of the character on the side
#include "sheet_cut_internal.h"

#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "verba_scribo/verba_linea.h"

// The canvases of a drawing: the part and the whole bone on the front or the back, and the same two on the side. Last
// is the drawing itself
#define ROUND_MAIN 0u
#define ROUND_MAIN_WHOLE 1u
#define ROUND_SIDE 2u
#define ROUND_SIDE_WHOLE 3u
#define ROUND_OUT 4u
#define ROUND_CANVASES 5u
// the part of the width of its bone from which a part with no pair goes round it
#define ROUND_WIDE 0.6f
// the depth of a part against its width where the side shows nothing of its bone
#define ROUND_DEEP 0.2f
// the rows on each side that even out a row
#define ROUND_EVEN 2u
// the part of its rows that a part with no gap fills at least
#define ROUND_FULL 0.72f
// the pixels at the edge of a part that are its line
#define ROUND_EDGE 2.5f

// the yaw of each drawing between two views, and the view that it shows beside the side
static const unsigned int s_round_yaw[CUT_ROUND_YAWS] = {45u, 315u, 135u, 225u};
static const unsigned int s_round_view[CUT_ROUND_YAWS] = {REDDO2D_SHEET_FRONT, REDDO2D_SHEET_FRONT, REDDO2D_SHEET_BACK,
                                                          REDDO2D_SHEET_BACK};

// The ellipse of a row: its middle and its half across to the side and to the front of the character. `from` is the
// first column of the part, and `to` the last one. `is` is 0 for a row with no pixel. `wraps` is 1 for a part that goes
// round its bone, and 0 for one that lies on it
typedef struct
{
    float side;
    float wide;
    float front;
    float deep;
    unsigned int from;
    unsigned int to;
    int is;
    int wraps;
} RoundRow;

// The work on a bone: the cut, the bone, and whether its parts hang behind the body. `down` is 1 for a bone that goes
// down in the setup pose, and -1 for one that goes up. Then come the canvases with their sides and their first row.
// Last are the ellipses of the rows of the part at work
typedef struct
{
    Cut *cut;
    unsigned int bone;
    unsigned int behind;
    float down;
    Color *canvas[ROUND_CANVASES];
    unsigned int width;
    unsigned int height;
    float first;
    RoundRow *rows;
    // the first and the last row of the part at work, on the front and on the side
    unsigned int ends[2][2];
} Round;

// 1 where the image `image` counts for the bone at work in the view `view`, with the name `name`, EMBED_NULL for each
// one
static int round_counts(const Round *round, const CutImage *image, unsigned int view, const char *name)
{
    return (image->bone == round->bone) && (image->view == view) && (image->given == 0u) &&
           (image->behind == round->behind) &&
           ((name == EMBED_NULL) ||
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = round->cut->args->layers_read[image->layer].name,
                       .other = name, .cap = REDDO2D_SHEET_NAME));
}

// the way of the image `image` across and down, in the units of its bone, into `across` and `down`
static void round_image_ways(const CutImage *image, float *across, float *down)
{
    const float turn = image->rotation * (float)(ARITH_PI / 180.0);
    across[0] = arith_cos_f32(turn) * image->scale_x;
    across[1] = arith_sin_f32(turn) * image->scale_x;
    down[0] = -arith_sin_f32(turn) * image->scale_y;
    down[1] = arith_cos_f32(turn) * image->scale_y;
}

// The parts `name` of the view `view` onto the canvas `place`, and the number of the images that it has
static unsigned int round_painted(const Round *round, unsigned int place, unsigned int view, const char *name)
{
    const CutRoom *const room = round->cut->room;
    const float unit = round->cut->unit;
    Color *const canvas = round->canvas[place];
    unsigned int count = 0u;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = canvas, .val = 0u,
               .bytes = (embed_word)round->width * round->height * EMBED_SIZEOF(Color));
    for (unsigned int at = 0u; at < room->images; at += 1u)
    {
        const CutImage *const image = &room->image[at];
        if (!round_counts(round, image, view, name))
        {
            continue;
        }
        count += 1u;
        float across[2];
        float down[2];
        round_image_ways(image, across, down);
        const float size = (across[0] * down[1]) - (across[1] * down[0]);
        for (unsigned int pixel = 0u; pixel < (round->width * round->height); pixel += 1u)
        {
            // the sides of a canvas are far inside a float
            const float column = (((float)(pixel % round->width) + 0.5f) - (0.5f * (float)round->width)) * unit;
            const float row = round->first + (((float)(pixel / round->width) + 0.5f) * unit);
            const float x = (row * round->down) - image->x;
            const float y = (-column * round->down) - image->y;
            const float own[2] = {(((x * down[1]) - (y * down[0])) / size) + (0.5f * (float)image->width),
                                  (((y * across[0]) - (x * across[1])) / size) + (0.5f * (float)image->height)};
            if ((own[0] >= 0.0f) && (own[1] >= 0.0f) && (own[0] < (float)image->width) &&
                (own[1] < (float)image->height))
            {
                // both places are 0 or more and under the sides of the image, as tested
                const Color color = image->pixels[((embed_word)own[1] * image->width) + (embed_word)own[0]];
                canvas[pixel] = ((color >> 24u) != 0u) ? color : canvas[pixel];
            }
        }
    }
    return count;
}

// the first and the last painted column of the row `row` of the canvas `place` into `row_out`. 1, or 0 for an empty row
static int round_row_read(const Round *round, unsigned int place, unsigned int row, unsigned int *from,
                          unsigned int *to)
{
    const Color *const pixels = &round->canvas[place][(embed_word)row * round->width];
    unsigned int first = 0u;
    while ((first < round->width) && ((pixels[first] >> 24u) == 0u))
    {
        first += 1u;
    }
    unsigned int last = round->width;
    while ((last > first) && ((pixels[last - 1u] >> 24u) == 0u))
    {
        last -= 1u;
    }
    *from = first;
    *to = (last > first) ? (last - 1u) : first;
    return last > first;
}

// the middle and the half of the columns `from` to `to`, in the units of the body
static void round_span(const Round *round, unsigned int from, unsigned int to, float *middle, float *half)
{
    const float unit = round->cut->unit;
    *middle = ((0.5f * (float)(from + to + 1u)) - (0.5f * (float)round->width)) * unit;
    *half = 0.5f * (float)(to + 1u - from) * unit;
}

// the color of the canvas `place` at the column `column` of the row `row`, 0 for a place out of it
static Color round_color(const Round *round, unsigned int place, unsigned int row, float column)
{
    const float at = arith_floor_f32((column / round->cut->unit) + (0.5f * (float)round->width));
    const int inside = (at >= 0.0f) && (at < (float)round->width);
    // the place is inside the row, as tested
    return inside ? round->canvas[place][((embed_word)row * round->width) + (embed_word)at] : 0u;
}

// the first and the last row with a pixel of the canvas `place` into `ends`
static void round_ends_read(const Round *round, unsigned int place, unsigned int *ends)
{
    int begun = 0;
    ends[0] = 0u;
    ends[1] = 0u;
    for (unsigned int row = 0u; row < round->height; row += 1u)
    {
        unsigned int from = 0u;
        unsigned int to = 0u;
        if (round_row_read(round, place, row, &from, &to))
        {
            ends[0] = begun ? ends[0] : row;
            ends[1] = row;
            begun = 1;
        }
    }
}

// the row of the side of a part with a pair that goes with the row `row` of its front
static unsigned int round_side_row(const Round *round, unsigned int row)
{
    const unsigned int *const main = round->ends[0];
    const unsigned int *const side = round->ends[1];
    // the rows of a part are far inside a float, and the share is from 0 to 1
    const float share = (main[1] > main[0]) ? ((float)(row - main[0]) / (float)(main[1] - main[0])) : 0.0f;
    return side[0] + (unsigned int)((share * (float)(side[1] - side[0])) + 0.5f);
}

// The ellipse of the row `row` of the part at work. `paired` is 1 for a part that the side has too. `sign` is 1 beside
// the front, and -1 beside the back
static RoundRow round_ellipse(const Round *round, unsigned int row, int paired, float sign)
{
    unsigned int from = 0u;
    unsigned int to = 0u;
    RoundRow own = {.is = 0};
    if (!round_row_read(round, ROUND_MAIN, row, &own.from, &own.to))
    {
        return own;
    }
    float middle = 0.0f;
    round_span(round, own.from, own.to, &middle, &own.wide);
    (void)round_row_read(round, ROUND_MAIN_WHOLE, row, &from, &to);
    float whole[2];
    round_span(round, from, to, &whole[0], &whole[1]);
    own.is = 1;
    own.wraps = paired || (own.wide >= (whole[1] * ROUND_WIDE));
    if (!own.wraps)
    {
        middle = whole[0];
        own.wide = whole[1];
    }
    own.side = middle * sign;
    own.deep = own.wide * ROUND_DEEP;
    if ((paired && round_row_read(round, ROUND_SIDE, round_side_row(round, row), &from, &to)) ||
        round_row_read(round, ROUND_SIDE_WHOLE, row, &from, &to))
    {
        round_span(round, from, to, &own.front, &own.deep);
    }
    return own;
}

// the ellipse of the row `row` with the mean of the rows beside it
static RoundRow round_even(const Round *round, unsigned int row)
{
    RoundRow own = round->rows[row];
    const unsigned int first = (row > ROUND_EVEN) ? (row - ROUND_EVEN) : 0u;
    float sum[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    float count = 0.0f;
    for (unsigned int at = first; (at <= (row + ROUND_EVEN)) && (at < round->height); at += 1u)
    {
        const RoundRow *const other = &round->rows[at];
        if ((other->is != 0) && (other->wraps == own.wraps))
        {
            sum[0] += other->side;
            sum[1] += other->wide;
            sum[2] += other->front;
            sum[3] += other->deep;
            count += 1.0f;
        }
    }
    if (count > 0.0f)
    {
        own.side = sum[0] / count;
        own.wide = sum[1] / count;
        own.front = sum[2] / count;
        own.deep = sum[3] / count;
    }
    return own;
}

// 1 for a part at work with gaps, whose rows have far fewer pixels than columns from the first to the last
static int round_open(const Round *round)
{
    unsigned int painted = 0u;
    unsigned int across = 0u;
    for (unsigned int row = 0u; row < round->height; row += 1u)
    {
        const RoundRow *const own = &round->rows[row];
        const Color *const pixels = &round->canvas[ROUND_MAIN][(embed_word)row * round->width];
        across += (own->is != 0) ? (own->to + 1u - own->from) : 0u;
        for (unsigned int at = own->from; (own->is != 0) && (at <= own->to); at += 1u)
        {
            painted += ((pixels[at] >> 24u) != 0u) ? 1u : 0u;
        }
    }
    // the pixels of a part are far inside a float
    return (float)painted < ((float)across * ROUND_FULL);
}

// The row `row` of a flat part from the yaw `yaw` onto the drawing
static void round_flat_put(const Round *round, unsigned int row, float yaw)
{
    const RoundRow own = round_even(round, row);
    const float unit = round->cut->unit;
    const float narrow = arith_abs_f32(arith_cos_f32(yaw));
    Color *const out = &round->canvas[ROUND_OUT][(embed_word)row * round->width];
    for (unsigned int at = 0u; (own.is != 0) && (at < round->width); at += 1u)
    {
        const float column = (((float)at + 0.5f) - (0.5f * (float)round->width)) * unit;
        const Color color = round_color(round, ROUND_MAIN, row, (column - (own.front * arith_sin_f32(yaw))) / narrow);
        out[at] = ((color >> 24u) != 0u) ? color : out[at];
    }
}

// The color of the part at work where the front of the sheet does not face the viewer. `ahead` is the place on the
// side. A gap of the side takes the pixel of the front that is next to the line at its edge
static Color round_aside_color(const Round *round, unsigned int row, int paired, const RoundRow *own, float aside,
                               float ahead, float sign)
{
    const Color color = paired ? round_color(round, ROUND_SIDE, round_side_row(round, row), ahead)
                               : round_color(round, ROUND_SIDE_WHOLE, row, ahead);
    const float most = arith_max_f32(own->wide - (ROUND_EDGE * round->cut->unit), 0.0f);
    const float inside = own->side + arith_clamp_f32(aside - own->side, -most, most);
    return ((color >> 24u) != 0u) ? color : round_color(round, ROUND_MAIN, row, inside * sign);
}

// The row `row` of the part at work from the yaw `yaw` onto the drawing. `sign` is 1 beside the front, and -1 beside
// the back
static void round_row_put(const Round *round, unsigned int row, int paired, float sign, float yaw)
{
    if (round->rows[row].is == 0)
    {
        return;
    }
    const RoundRow own = round_even(round, row);
    const float unit = round->cut->unit;
    const float cosine = arith_cos_f32(yaw);
    const float sine = arith_sin_f32(yaw);
    const float middle = (own.side * cosine) + (own.front * sine);
    const float parts[2] = {own.wide * cosine, own.deep * sine};
    const float half = arith_hypot_f32(parts[0], parts[1]);
    const float turn = arith_atan2_f32(parts[1], parts[0]);
    Color *const out = &round->canvas[ROUND_OUT][(embed_word)row * round->width];
    unsigned int first = round->width;
    unsigned int last = 0u;
    for (unsigned int at = 0u; at < round->width; at += 1u)
    {
        const float off = ((((float)at + 0.5f) - (0.5f * (float)round->width)) * unit) - middle;
        if (arith_abs_f32(off) > half)
        {
            continue;
        }
        // the two points of the ellipse at this column, and the one that is nearer to the viewer
        const float apart = arith_acos_f32(arith_clamp_f32(off / half, -1.0f, 1.0f));
        const float one[2] = {arith_cos_f32(turn + apart), arith_sin_f32(turn + apart)};
        const float two[2] = {arith_cos_f32(turn - apart), arith_sin_f32(turn - apart)};
        const float near_one = (one[1] * own.deep * cosine) - (one[0] * own.wide * sine);
        const float near_two = (two[1] * own.deep * cosine) - (two[0] * own.wide * sine);
        const float *const point = (near_one >= near_two) ? one : two;
        const int faces = (point[1] * sign * own.wide) >= (arith_abs_f32(point[0]) * own.deep);
        const float aside = own.side + (own.wide * point[0]);
        const float ahead = own.front + (own.deep * point[1]);
        // a part that lies on the bone shows from its own half alone
        const int shows = (own.wraps != 0) || ((point[1] * sign) > 0.0f);
        const Color color = (faces || (own.wraps == 0))
                                ? round_color(round, ROUND_MAIN, row, aside * sign)
                                : round_aside_color(round, row, paired, &own, aside, ahead, sign);
        if (((color >> 24u) != 0u) && shows)
        {
            out[at] = color;
            first = (at < first) ? at : first;
            last = at;
        }
    }
    if ((own.wraps != 0) && (first < round->width) && (last > (first + 2u)))
    {
        // the edge of the part has the color of its edge on the sheet
        const Color *const main = &round->canvas[ROUND_MAIN][(embed_word)row * round->width];
        out[first] = main[own.from];
        out[last] = main[own.to];
    }
}

// the drawing turned round its bone, for the other side of a view that the sheet has
static void round_turned(const Round *round)
{
    for (unsigned int row = 0u; row < round->height; row += 1u)
    {
        Color *const pixels = &round->canvas[ROUND_OUT][(embed_word)row * round->width];
        for (unsigned int at = 0u; at < (round->width / 2u); at += 1u)
        {
            const Color other = pixels[round->width - 1u - at];
            pixels[round->width - 1u - at] = pixels[at];
            pixels[at] = other;
        }
    }
}

// The box of the images of the bone at work in the view `view` and from the side. It gives the sides and the first row
// of the canvases. 1, or 0 where one of the two views has none
static int round_sized(Round *round, unsigned int view)
{
    const CutRoom *const room = round->cut->room;
    float rows[2] = {0.0f, 0.0f};
    float most[2] = {0.0f, 0.0f};
    unsigned int count[2] = {0u, 0u};
    for (unsigned int at = 0u; at < room->images; at += 1u)
    {
        const CutImage *const image = &room->image[at];
        const int aside = round_counts(round, image, REDDO2D_SHEET_SIDE, EMBED_NULL);
        if (!aside && !round_counts(round, image, view, EMBED_NULL))
        {
            continue;
        }
        float across[2];
        float down[2];
        round_image_ways(image, across, down);
        // the halves of an image are far inside a float
        const float half[2] = {0.5f * (float)image->width, 0.5f * (float)image->height};
        const float along = (arith_abs_f32(across[0]) * half[0]) + (arith_abs_f32(down[0]) * half[1]);
        const float aside_most =
            arith_abs_f32(image->y) + (arith_abs_f32(across[1]) * half[0]) + (arith_abs_f32(down[1]) * half[1]);
        const float row = image->x * round->down;
        const int begins = (count[0] + count[1]) == 0u;
        rows[0] = begins ? (row - along) : arith_min_f32(rows[0], row - along);
        rows[1] = begins ? (row + along) : arith_max_f32(rows[1], row + along);
        most[aside ? 1u : 0u] = arith_max_f32(most[aside ? 1u : 0u], aside_most);
        count[aside ? 1u : 0u] += 1u;
    }
    const float unit = round->cut->unit;
    round->first = rows[0];
    // the sides of the images of a sheet are far inside an unsigned int
    round->height = (unsigned int)arith_ceil_f32((rows[1] - rows[0]) / unit) + 1u;
    round->width = (2u * (unsigned int)arith_ceil_f32((most[0] + most[1]) / unit)) + 2u;
    const int drawn = view > REDDO2D_SHEET_BACK;
    return (count[0] != 0u) && (drawn || (count[1] != 0u));
}

// the drawing of the canvas `ROUND_OUT` put as the image of the bone at work for the place `at` of the yaws
static unsigned int round_image_put(const Round *round, unsigned int at)
{
    CutRoom *const room = round->cut->room;
    const Reddo2dSheetCutCfg *const args = round->cut->args;
    Color *const pixels = round->canvas[ROUND_OUT];
    int least[2] = {(int)round->width, (int)round->height};
    int most[2] = {-1, -1};
    for (unsigned int row = 0u; row < round->height; row += 1u)
    {
        unsigned int from = 0u;
        unsigned int to = 0u;
        if (round_row_read(round, ROUND_OUT, row, &from, &to))
        {
            // the sides of a canvas are far inside an int
            least[0] = ((int)from < least[0]) ? (int)from : least[0];
            most[0] = ((int)to > most[0]) ? (int)to : most[0];
            least[1] = (most[1] < 0) ? (int)row : least[1];
            most[1] = (int)row;
        }
    }
    if (most[1] < 0)
    {
        return REDDO2D_READ;
    }
    if (room->rounds == CUT_ROUNDS)
    {
        return REDDO2D_TABLE_FULL;
    }
    const Rect own = {least[0], least[1], (most[0] - least[0]) + 1, (most[1] - least[1]) + 1};
    sheet_cut_trimmed(pixels, round->width, own);
    const float unit = round->cut->unit;
    const float row = round->first + (((float)own.y + (0.5f * (float)own.height)) * unit);
    const float column = (((float)own.x + (0.5f * (float)own.width)) - (0.5f * (float)round->width)) * unit;
    CutImage *const image = &room->round[room->rounds];
    *image = (CutImage){.bone = round->bone,
                        .view = s_round_view[at],
                        .x = row * round->down,
                        .y = -column * round->down,
                        .rotation = -90.0f * round->down,
                        .scale_x = unit,
                        .scale_y = unit,
                        .width = (unsigned int)own.width,
                        .height = (unsigned int)own.height,
                        .behind = round->behind,
                        .yaw = s_round_yaw[at]};
    VerbaLinea line = mmgr_line_over(image->name, REDDO2D_SHEET_NAME);
    mmgr_line_put(&line, "round_");
    mmgr_line_decimal(&line, image->yaw, 3u);
    mmgr_line_ch(&line, '_');
    mmgr_line_decimal(&line, room->rounds, 3u);
    (void)mmgr_line_finish(&line);
    const Raster raster = {.width = image->width, .height = image->height, .pixels = pixels};
    const unsigned int answer = args->image_put(args->context, image->name, &raster);
    room->rounds += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
}

// 1 where no image before `at` has its name on the bone at work in the view `view`
static int round_name_first(const Round *round, unsigned int at, unsigned int view)
{
    const CutRoom *const room = round->cut->room;
    const char *const name = round->cut->args->layers_read[room->image[at].layer].name;
    int first = 1;
    for (unsigned int before = 0u; first && (before < at); before += 1u)
    {
        first = !round_counts(round, &room->image[before], view, name);
    }
    return first;
}

// The drawing of the bone at work for the place `at` of the yaws from the view `drawn` of the sheet. A view to
// the left gives the drawing for the right as its turn
static unsigned int round_drawn(const Round *round, unsigned int at, unsigned int drawn)
{
    (void)round_painted(round, ROUND_OUT, drawn, EMBED_NULL);
    if ((s_round_yaw[at] < 180u) && ((drawn == REDDO2D_SHEET_FRONT_LEFT) || (drawn == REDDO2D_SHEET_BACK_LEFT)))
    {
        round_turned(round);
    }
    return round_image_put(round, at);
}

// the drawing of the bone at work for the place `at` of the yaws, its parts in the order of the sheet
static unsigned int round_made(Round *round, unsigned int at)
{
    const CutRoom *const room = round->cut->room;
    const unsigned int view = s_round_view[at];
    const float sign = (view == REDDO2D_SHEET_BACK) ? -1.0f : 1.0f;
    const float yaw = (float)s_round_yaw[at] * (float)(ARITH_PI / 180.0);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = round->canvas[ROUND_OUT], .val = 0u,
               .bytes = (embed_word)round->width * round->height * EMBED_SIZEOF(Color));
    (void)round_painted(round, ROUND_MAIN_WHOLE, view, EMBED_NULL);
    (void)round_painted(round, ROUND_SIDE_WHOLE, REDDO2D_SHEET_SIDE, EMBED_NULL);
    for (unsigned int part = 0u; part < room->images; part += 1u)
    {
        if (!round_counts(round, &room->image[part], view, EMBED_NULL) || !round_name_first(round, part, view))
        {
            continue;
        }
        const char *const name = round->cut->args->layers_read[room->image[part].layer].name;
        (void)round_painted(round, ROUND_MAIN, view, name);
        const int paired = round_painted(round, ROUND_SIDE, REDDO2D_SHEET_SIDE, name) != 0u;
        round_ends_read(round, ROUND_MAIN, round->ends[0]);
        round_ends_read(round, ROUND_SIDE, round->ends[1]);
        for (unsigned int row = 0u; row < round->height; row += 1u)
        {
            round->rows[row] = round_ellipse(round, row, paired, sign);
        }
        const int open = round_open(round);
        for (unsigned int row = 0u; row < round->height; row += 1u)
        {
            if (open)
            {
                round_flat_put(round, row, yaw);
            }
            else
            {
                round_row_put(round, row, paired, sign, yaw);
            }
        }
    }
    return round_image_put(round, at);
}

unsigned int sheet_rounds_put(Cut *cut)
{
    const Reddo2dSheetCutCfg *const args = cut->args;
    // the setup pose tells which bones go down, as a limb of the sheet can go across
    const double yaw = 0.0;
    unsigned int answer =
        EMBED_CALL(reddo2d_turn.viewed, Reddo2dTurnCfg, .skeleton_read = args->skeleton_read, .yaws_read = &yaw,
                   .yaws = 1u, .places_out = cut->room->place, .owner = args->owner);
    for (unsigned int step = 0u; (answer == REDDO2D_READ) && (step < (args->skeleton_read->count.bones * 2u));
         step += 1u)
    {
        Round round = {.cut = cut, .bone = step / 2u, .behind = step % 2u};
        round.down = (cut->room->place[round.bone].c < 0.0f) ? -1.0f : 1.0f;
        for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < CUT_ROUND_YAWS); at += 1u)
        {
            const int front = s_round_view[at] == REDDO2D_SHEET_FRONT;
            const unsigned int left = front ? REDDO2D_SHEET_FRONT_LEFT : REDDO2D_SHEET_BACK_LEFT;
            const unsigned int right = front ? REDDO2D_SHEET_FRONT_RIGHT : REDDO2D_SHEET_BACK_RIGHT;
            const int own = (s_round_yaw[at] < 180u) && sheet_cut_has(cut, right);
            const unsigned int between = own ? right : left;
            const int drawn = sheet_cut_has(cut, between);
            if (!round_sized(&round, drawn ? between : s_round_view[at]))
            {
                continue;
            }
            const embed_word size = (embed_word)round.width * round.height;
            Color *const cell =
                g_platform_guard->temporary_buf_alloc(size * ROUND_CANVASES * EMBED_SIZEOF(Color), args->owner);
            if (cell == EMBED_NULL)
            {
                return REDDO2D_NO_CELL;
            }
            round.rows = g_platform_guard->temporary_buf_alloc(round.height * EMBED_SIZEOF(RoundRow), args->owner);
            for (unsigned int canvas = 0u; canvas < ROUND_CANVASES; canvas += 1u)
            {
                round.canvas[canvas] = &cell[size * canvas];
            }
            answer = REDDO2D_NO_CELL;
            if (round.rows != EMBED_NULL)
            {
                answer = drawn ? round_drawn(&round, at, between) : round_made(&round, at);
            }
            if (round.rows != EMBED_NULL)
            {
                g_platform_guard->buf_release(round.rows, args->owner);
            }
            g_platform_guard->buf_release(cell, args->owner);
        }
    }
    return answer;
}
