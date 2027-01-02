// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// live_picture_test.c: the check that an image looks the same live as in baked frames. Two games show one skeleton. The
// skeleton of the first game plays live. That of the second one also has a filled shape far outside the view. Such a
// shape has no live limbs, and thus the game plays its baked frames.
//
// One skeleton has a mesh of nine vertices on two bones, with a picture of 160 pixels a side. Another one has regions
// with a large image and a small one, on a bone with a shear. A third one has clips. In the last games a lamp throws
// the shadow of the regions on a gray ground.
//
// The check counts the pixels that differ past a small step. It also compares the masks of the two sprites. It writes
// the two pictures of each pair next to the games, where a person can look at them. With words, it draws the game that
// they name instead (harness_look.py)
#include "../../../../../../includes/reddo/reddo2d/answer.h"
#include "../../../../../../includes/reddo/reddo2d/png_write.h"
#include "../../../../../../includes/reddo/reddo2d/runner.h"
#include "../../../../../../includes/reddo/reddo2d/statement.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// the side of the picture, and the sides of the view
#define LOOK_SIDE 160u
#define LOOK_WIDTH 240u
#define LOOK_HEIGHT 200u
#define LOOK_SCALE 3u
// the most pixels of a picture that the check compares
#define LOOK_MOST (2048u * 2048u)
// the most step of a channel between two pixels that count as the same
#define LOOK_STEP 3
// the same for two pictures that a person compares, where the rims of many small images lie on each other
#define LOOK_LOOKED 24

static Reddo2dRunner s_runner;
static Color s_picture[LOOK_SIDE * LOOK_SIDE];
static Color s_kept[LOOK_MOST];
static unsigned char s_png[32u << 20u];
static char s_folder[PATH_MAX_LEN];

static const char s_bones[] = "x -120\ny -100\nsize 240 200\nfps 2\nimages art\n"
                              "bone root rotation 7\nbone root.top x 3 y -10 rotation 24\n"
                              "slot root.body attachment look\n";
static const char s_mesh[] = "skin default\n"
                             "attachment root.body.look mesh path rings width 160 height 160\n"
                             "uvs 0 0 0.5 0 1 0 0 0.5 0.5 0.5 1 0.5 0 1 0.5 1 1 1\n"
                             "triangles 0 1 3 3 1 4 1 2 4 4 2 5 3 4 6 6 4 7 4 5 7 7 5 8\n"
                             "vertices 1 root.top -70 -62 1\nvertices 1 root.top 0 -68 1\n"
                             "vertices 1 root.top 66 -60 1\n"
                             "vertices 2 root -71 -4 0.5 root.top -70 6 0.5\n"
                             "vertices 2 root 2 0 0.5 root.top 0 9 0.5\n"
                             "vertices 2 root 72 5 0.5 root.top 70 8 0.5\n"
                             "vertices 1 root -68 70 1\nvertices 1 root 0 74 1\nvertices 1 root 70 68 1\nend\n";
// two regions on a bone with a shear: the large image at a turn and two scales, and a small one
static const char s_sheared[] = "x -120\ny -100\nsize 240 200\nfps 2\nimages art\n"
                                "bone root rotation 7\nbone root.top x 3 y -10 rotation 24 shearX 12 scaleY 0.9\n"
                                "slot root.top.body attachment look\nslot root.top.mark attachment mark\n";
static const char s_regions[] = "skin default\n"
                                "attachment root.top.body.look region path rings x 4 y 3 rotation 15 scaleX 0.7 scaleY "
                                "1.1 width 160 height 160\n"
                                "attachment root.top.mark.mark region path dots x 60 y -40 rotation -30 width 24 "
                                "height 24\n";
// slots with a dark color and with each blend of Spine: the large image under three small ones
static const char s_blended[] = "x -120\ny -100\nsize 240 200\nfps 2\nimages art\n"
                                "bone root rotation 7\nbone root.top x 3 y -10 rotation 24\n"
                                "slot root.top.body attachment look color e0ffc0d0 dark 402060\n"
                                "slot root.top.one attachment mark color ffffffa0 blend additive\n"
                                "slot root.top.two attachment mark color ffffffc0 dark 103010 blend multiply\n"
                                "slot root.top.three attachment mark blend screen\n";
static const char s_blends[] =
    "skin default\n"
    "attachment root.top.body.look region path rings width 160 height 160\n"
    "attachment root.top.one.mark region path soft x -30 y -20 width 48 height 48\n"
    "attachment root.top.two.mark region path soft x 30 y -20 width 48 height 48\n"
    "attachment root.top.three.mark region path soft y 30 width 48 height 48 color c0e0ffff\n";
// A clip over the large image, and a small image after its end. Its polygon has a corner that goes in, and two bones
// carry it
static const char s_clipped[] = "x -120\ny -100\nsize 240 200\nfps 2\nimages art\n"
                                "bone root rotation 7\nbone root.top x 3 y -10 rotation 24\n"
                                "slot root.cut attachment cut\nslot root.top.body attachment look\n"
                                "slot root.top.mark attachment mark\n";
static const char s_polygon[] = "vertices 1 root -60 -60 1\nvertices 1 root.top 2 -14 1\nvertices 1 root 62 -58 1\n"
                                "vertices 2 root 50 52 0.5 root.top 54 50 0.5\nvertices 1 root.top -44 46 1\nend\n"
                                "attachment root.top.body.look region path rings width 160 height 160\n"
                                "attachment root.top.mark.mark region path dots x 50 y -50 width 24 height 24\n";
// the filled shape and the dot lie far outside the view
static const char s_filled[] = "attachment root.dot.dot region\nrect 400 0 4 4 color ff0000ff\nend\n";
static const char s_dot[] = "attachment root.dot.dot region\ndot 400 0 color ff0000ff stroke 2\nend\n";

// the file `name` of the folder of the check written with the texts at `parts`, whose last one is EMBED_NULL
static void text_written(const char *name, const char *const *parts)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, s_folder);
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
    char text[4096];
    VerbaLinea body = mmgr_line_over(text, EMBED_SIZEOF(text));
    for (unsigned int at = 0u; parts[at] != EMBED_NULL; at += 1u)
    {
        mmgr_line_put(&body, parts[at]);
    }
    const embed_word length = mmgr_line_finish(&body);
    check_that((length != 0u) && platform_file_written(path, text, length), name);
}

// the raster `raster` written as the PNG file `path`
static void raster_put(const char *path, const Raster *raster)
{
    unsigned long long size = 0ULL;
    const unsigned int answer = EMBED_CALL(reddo2d_png.written, Reddo2dPngCfg, .width = raster->width,
                                           .height = raster->height, .raster = raster, .out = s_png,
                                           .room = EMBED_SIZEOF(s_png), .size_out = &size, .owner = g_view_owner);
    check_that((answer == REDDO2D_READ) && platform_file_written(path, s_png, size), path);
}

// the raster `raster` written as the PNG file `name` of the folder of the check
static void raster_written(const char *name, const Raster *raster)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, s_folder);
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
    raster_put(path, raster);
}

// The picture: a disc of rings and lines of ink on a ramp of colors. Its rim goes clear over a few pixels
static void picture_made(void)
{
    for (unsigned int y = 0u; y < LOOK_SIDE; y += 1u)
    {
        for (unsigned int x = 0u; x < LOOK_SIDE; x += 1u)
        {
            // each place is a small whole number
            const float across = (float)x - 79.5f;
            const float down = (float)y - 79.5f;
            const float way = arith_root_f32((across * across) + (down * down));
            const float rim = arith_min_f32(arith_max_f32((78.0f - way) / 6.0f, 0.0f), 1.0f);
            const int ink = (((unsigned int)way % 16u) < 2u) || ((x % 23u) == 0u) || (((x + y) % 31u) == 0u);
            const Color color = ink ? 0x00101018u : (((x + 90u) << 16u) | ((y + 60u) << 8u) | 0x40u);
            s_picture[(y * LOOK_SIDE) + x] = ((Color)(rim * 255.0f) << 24u) | color;
        }
    }
}

// A game to draw: its path, the sides of its view, the whole scale, and the steps before the picture
typedef struct
{
    const char *path;
    unsigned int width;
    unsigned int height;
    unsigned int scale;
    unsigned int steps;
} LookGame;

// the game `game` begun, stepped and drawn: 1, or 0 where it does not begin
static int game_looked(const LookGame *game)
{
    const char *refused = "";
    unsigned int line = 0u;
    const unsigned int width = game->width * game->scale;
    const unsigned int height = game->height * game->scale;
    const unsigned int answer = EMBED_CALL(
        reddo2d_runner.begun, Reddo2dRunnerCfg, .runner = &s_runner, .path = game->path, .owner = g_view_owner,
        .width = width, .height = height, .width_max = (width > 1280u) ? width : 1280u,
        .height_max = (height > 720u) ? height : 720u, .path_out = &refused, .line_out = &line);
    char said[PATH_MAX_LEN + 128u];
    VerbaLinea reason = mmgr_line_over(said, EMBED_SIZEOF(said));
    mmgr_line_put(&reason, EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer));
    mmgr_line_put(&reason, " ");
    mmgr_line_put(&reason, refused);
    mmgr_line_put(&reason, ":");
    mmgr_line_decimal(&reason, line, 1u);
    (void)mmgr_line_finish(&reason);
    check_that(answer == REDDO2D_READ, said);
    if (answer != REDDO2D_READ)
    {
        return 0;
    }
    CompositorRect box = {0, 0, 0, 0};
    CompositorRect made = {0, 0, 0, 0};
    EMBED_CALL(reddo2d_runner.held, Reddo2dRunnerCfg, .runner = &s_runner);
    for (unsigned int step = 0u; step < game->steps; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_runner.stepped, Reddo2dRunnerCfg, .runner = &s_runner);
    }
    // a side of the view is below 32768 pixels
    EMBED_CALL(reddo2d_runner.drawn, Reddo2dRunnerCfg, .runner = &s_runner,
               .clip = {0, 0, (int)s_runner.view.width, (int)s_runner.view.height}, .box_out = &box, .made_out = &made);
    return (s_runner.shown->width == width) && (s_runner.shown->height == height);
}

// the game `path` of the folder of the check drawn at the whole scale `scale`: 1, or 0 where it does not begin
static int game_drawn(const char *path, unsigned int scale)
{
    char full[PATH_MAX_LEN];
    VerbaLinea name = mmgr_line_over(full, EMBED_SIZEOF(full));
    mmgr_line_put(&name, s_folder);
    mmgr_line_put(&name, path);
    (void)mmgr_line_finish(&name);
    return game_looked(&(LookGame){full, LOOK_WIDTH, LOOK_HEIGHT, scale, 1u});
}

// the whole number of `word`, 0 for a word that is none
static unsigned int word_number(const char *word)
{
    double number = 0.0;
    const StatementWord text = {word, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = 16u)};
    // a side, a scale or a count of steps is far inside an unsigned int
    return (statement_number(text, &number) == REDDO2D_READ) ? (unsigned int)number : 0u;
}

// the greatest step between two channels of the pixels `one` and `other`
static int pixel_step(Color one, Color other)
{
    int most = 0;
    for (unsigned int shift = 0u; shift < 24u; shift += 8u)
    {
        const int step = (int)((one >> shift) & 0xffu) - (int)((other >> shift) & 0xffu);
        const int size = (step < 0) ? -step : step;
        most = (size > most) ? size : most;
    }
    return most;
}

// Two games of one skeleton, the first live and the second baked. `pictures` is the count of the pictures of the first
// one. Their pictures go to the files `one` and `other`. One pixel of `least` can be apart
typedef struct
{
    const char *live;
    const char *baked;
    unsigned int pictures;
    unsigned int scale;
    const char *one;
    const char *other;
    unsigned int least;
} LookPair;

// the two games of `pair` drawn, and the pixels of the second one that differ from those of the first
static void looks_compared(const LookPair *pair)
{
    const unsigned int scale = pair->scale;
    const embed_word pixels = (embed_word)LOOK_WIDTH * LOOK_HEIGHT * scale * scale;
    const int first = game_drawn(pair->live, scale);
    const Reddo2dSprite mask = s_runner.play.scene.sprites[0];
    check_that(first && (s_runner.play.lives[0].counts.pictures == pair->pictures), "the first skeleton plays live");
    if (!first)
    {
        return;
    }
    raster_written(pair->one, s_runner.shown);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_kept, .src = s_runner.shown->pixels,
               .bytes = pixels * EMBED_SIZEOF(Color));
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &s_runner);
    const int second = game_drawn(pair->baked, scale);
    check_that(second && (s_runner.play.lives[0].frames == 0u), "the skeleton with a filled shape plays its frames");
    if (!second)
    {
        return;
    }
    raster_written(pair->other, s_runner.shown);
    const Reddo2dSprite *const other_mask = &s_runner.play.scene.sprites[0];
    check_that((mask.left == other_mask->left) && (mask.top == other_mask->top) && (mask.right == other_mask->right) &&
                   (mask.bottom == other_mask->bottom) && ((mask.right - mask.left) > REDDO2D_FIXED(60)),
               "the two sprites have the same mask, the box of the pixels");
    unsigned int shown = 0u;
    unsigned int apart = 0u;
    int most = 0;
    for (embed_word at = 0u; at < pixels; at += 1u)
    {
        const Color other = s_runner.shown->pixels[at];
        const int step = pixel_step(s_kept[at], other);
        shown += (pixel_step(other, s_runner.shown->pixels[0]) > LOOK_STEP) ? 1u : 0u;
        apart += (step > LOOK_STEP) ? 1u : 0u;
        most = (step > most) ? step : most;
    }
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &s_runner);
    char text[160];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "at the scale ");
    mmgr_line_decimal(&line, scale, 1u);
    mmgr_line_put(&line, " the two look the same: ");
    mmgr_line_decimal(&line, apart, 1u);
    mmgr_line_put(&line, " of ");
    mmgr_line_decimal(&line, shown, 1u);
    mmgr_line_put(&line, " pixels differ, by ");
    mmgr_line_decimal_signed(&line, most);
    mmgr_line_put(&line, " at most");
    (void)mmgr_line_finish(&line);
    // A pixel is in a triangle or not, and the bake gives the rim of an image a share of a pixel. Thus the rim of an
    // image with no clear border is apart, and so is the edge of a clip. An outline in baked frames goes by whole
    // pixels, and the soft rim of its shadow is apart
    check_that((shown > (pixels / 8u)) && ((apart * pair->least) < shown), text);
}

// The games `words[1]` and `words[2]` drawn with the sides `words[5]` and `words[6]` after `words[7]` steps, into the
// PNG files `words[3]` and `words[4]`. A line says how the first one plays, and how many pixels of the two are apart.
// It is for a person to read, and the answer is 1 where both draw
static int words_compared(char **words)
{
    LookGame game = {words[1], word_number(words[5]), word_number(words[6]), 1u, word_number(words[7])};
    const embed_word pixels = (embed_word)game.width * game.height;
    check_that(pixels <= LOOK_MOST, "the sides are inside the most pixels of a comparison");
    if ((pixels > LOOK_MOST) || !game_looked(&game))
    {
        return 0;
    }
    const Reddo2dLiveCounts counts = s_runner.play.lives[0].counts;
    raster_put(words[3], s_runner.shown);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_kept, .src = s_runner.shown->pixels,
               .bytes = pixels * EMBED_SIZEOF(Color));
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &s_runner);
    char text[200];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, (counts.frames != 0u) ? "LOOK live, pictures " : "LOOK baked, pictures ");
    mmgr_line_decimal(&line, counts.pictures, 1u);
    mmgr_line_put(&line, " clips ");
    mmgr_line_decimal(&line, counts.clips, 1u);
    game.path = words[2];
    const int second = game_looked(&game);
    unsigned int shown = 0u;
    unsigned int apart = 0u;
    for (embed_word at = 0u; second && (at < pixels); at += 1u)
    {
        const Color other = s_runner.shown->pixels[at];
        shown += (pixel_step(other, s_runner.shown->pixels[0]) > LOOK_STEP) ? 1u : 0u;
        apart += (pixel_step(s_kept[at], other) > LOOK_LOOKED) ? 1u : 0u;
    }
    if (second)
    {
        raster_put(words[4], s_runner.shown);
        mmgr_line_put(&line, " shown ");
        mmgr_line_decimal(&line, shown, 1u);
        mmgr_line_put(&line, " apart ");
        mmgr_line_decimal(&line, apart, 1u);
    }
    (void)mmgr_line_finish(&line);
    check_that(1, text);
    return second;
}

int program_main(int word_count, char **words)
{
    (void)pool_made(POOL_BYTES);
    if (word_count == 8)
    {
        check_that(words_compared(words), "the two games draw");
        return check_ended();
    }
    if (word_count == 7)
    {
        // a game of the caller, for a person to look at: its path, the PNG file, the sides, the scale and the steps
        const LookGame game = {words[1], word_number(words[3]), word_number(words[4]), word_number(words[5]),
                               word_number(words[6])};
        check_that(game_looked(&game), "the game draws");
        raster_put(words[2], s_runner.shown);
        return check_ended();
    }
    check_folder("live_picture", s_folder);
    char art[PATH_MAX_LEN];
    check_folder("live_picture/art", art);
    picture_made();
    raster_written("/art/rings.png", &(Raster){.width = LOOK_SIDE, .height = LOOK_SIDE, .pixels = s_picture});
    static Color s_dots[24u * 24u];
    for (unsigned int at = 0u; at < (24u * 24u); at += 1u)
    {
        const unsigned int cell = ((at % 24u) / 4u) + ((at / 24u) / 4u);
        s_dots[at] = ((cell % 2u) == 0u) ? 0xffe0c040u : 0xff203060u;
    }
    raster_written("/art/dots.png", &(Raster){.width = 24u, .height = 24u, .pixels = s_dots});
    static Color s_soft[48u * 48u];
    for (unsigned int at = 0u; at < (48u * 48u); at += 1u)
    {
        // each place is a small whole number
        const float across = (float)(at % 48u) - 23.5f;
        const float down = (float)(at / 48u) - 23.5f;
        const float rim = 1.0f - (arith_root_f32((across * across) + (down * down)) / 22.0f);
        s_soft[at] = ((Color)(arith_max_f32(rim, 0.0f) * 255.0f) << 24u) | 0x00f0a030u;
    }
    raster_written("/art/soft.png", &(Raster){.width = 48u, .height = 48u, .pixels = s_soft});
    static const char s_end[] = "end\nanimation still\ntime 0\nend\n";
    static const char s_slot[] = "slot root.dot attachment dot\n";
    text_written("/live.skeleton",
                 (const char *const[]){"skeleton look\n", s_bones, s_slot, s_mesh, s_dot, s_end, EMBED_NULL});
    text_written("/alone.skeleton", (const char *const[]){"skeleton look\n", s_bones, s_mesh, s_end, EMBED_NULL});
    text_written("/baked.skeleton",
                 (const char *const[]){"skeleton look\n", s_bones, s_slot, s_mesh, s_filled, s_end, EMBED_NULL});
    text_written("/regions.skeleton",
                 (const char *const[]){"skeleton look\n", s_sheared, s_regions, s_end, EMBED_NULL});
    text_written("/regions_baked.skeleton",
                 (const char *const[]){"skeleton look\n", s_sheared, s_slot, s_regions, s_filled, s_end, EMBED_NULL});
    text_written("/blends.skeleton", (const char *const[]){"skeleton look\n", s_blended, s_blends, s_end, EMBED_NULL});
    text_written("/blends_baked.skeleton",
                 (const char *const[]){"skeleton look\n", s_blended, s_slot, s_blends, s_filled, s_end, EMBED_NULL});
    // each clip of Spine: the polygon, its hull, and the outside of its hull
    static const char *const s_clips[3][3] = {{"", "/polygon.skeleton", "/polygon_baked.skeleton"},
                                              {" convex true", "/convex.skeleton", "/convex_baked.skeleton"},
                                              {" inverse true", "/inverse.skeleton", "/inverse_baked.skeleton"}};
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        static const char s_cut[] = "skin default\nattachment root.cut.cut clipping end root.top.body";
        // a key moves the corner that goes in out past the hull
        static const char s_moved[] =
            "end\nanimation still\ntime 0\nroot.cut.deform(cut offset 2)\nvertices 0 -60\nend\n";
        const char *const end = (at == 1u) ? s_moved : s_end;
        text_written(s_clips[at][1], (const char *const[]){"skeleton look\n", s_clipped, s_cut, s_clips[at][0], "\n",
                                                           s_polygon, end, EMBED_NULL});
        text_written(s_clips[at][2], (const char *const[]){"skeleton look\n", s_clipped, s_slot, s_cut, s_clips[at][0],
                                                           "\n", s_polygon, s_filled, end, EMBED_NULL});
    }
    static const char *const s_games[13][2] = {{"/polygon.game", "polygon.skeleton"},
                                               {"/polygon_baked.game", "polygon_baked.skeleton"},
                                               {"/convex.game", "convex.skeleton"},
                                               {"/convex_baked.game", "convex_baked.skeleton"},
                                               {"/inverse.game", "inverse.skeleton"},
                                               {"/inverse_baked.game", "inverse_baked.skeleton"},
                                               {"/blends.game", "blends.skeleton"},
                                               {"/blends_baked.game", "blends_baked.skeleton"},
                                               {"/live.game", "live.skeleton"},
                                               {"/alone.game", "alone.skeleton"},
                                               {"/baked.game", "baked.skeleton"},
                                               {"/regions.game", "regions.skeleton"},
                                               {"/regions_baked.game", "regions_baked.skeleton"}};
    for (unsigned int at = 0u; at < 13u; at += 1u)
    {
        text_written(s_games[at][0],
                     (const char *const[]){"game look\nview 240 200\natlas look ", s_games[at][1],
                                           "\nobject hero sprite_index look.look.still\ninstance hero 120 100\n",
                                           EMBED_NULL});
    }
    text_written("/ground.skeleton",
                 (const char *const[]){"skeleton ground\nx -120\ny -100\nsize 240 200\nfps 2\nbone root\n"
                                       "slot root.body attachment flat\nskin default\n"
                                       "attachment root.body.flat region\nrect -120 -100 240 200 color a0a0a0ff\nend\n",
                                       s_end, EMBED_NULL});
    static const char *const s_lit[4][2] = {{"/lit_clip.game", "polygon.skeleton"},
                                            {"/lit_clip_baked.game", "polygon_baked.skeleton"},
                                            {"/lit.game", "regions.skeleton"},
                                            {"/lit_baked.game", "regions_baked.skeleton"}};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        text_written(s_lit[at][0],
                     (const char *const[]){"game look\nview 240 200\natlas look ", s_lit[at][1],
                                           "\natlas ground ground.skeleton\n"
                                           "light dim global color ffffff intensity 0.3\n"
                                           "light lamp spot color ffffff intensity 1 inner_radius 200 outer_radius 400 "
                                           "inner_angle 360 outer_angle 360 shadow_strength 1\n"
                                           "object sun visible false light lamp\n"
                                           "object floor sprite_index ground.ground.still depth 9\n"
                                           "object hero sprite_index look.look.still shadow_caster sprite_renderer\n"
                                           "instance sun 6 8\ninstance floor 120 100\ninstance hero 120 100\n",
                                           EMBED_NULL});
    }
    static const LookPair s_pairs[12] = {
        {"/polygon.game", "/polygon_baked.game", 2u, 1u, "/polygon_1.png", "/polygon_baked_1.png", 15u},
        {"/convex.game", "/convex_baked.game", 2u, 1u, "/convex_1.png", "/convex_baked_1.png", 15u},
        {"/inverse.game", "/inverse_baked.game", 2u, 1u, "/inverse_1.png", "/inverse_baked_1.png", 15u},
        {"/lit_clip.game", "/lit_clip_baked.game", 2u, 1u, "/lit_clip_1.png", "/lit_clip_baked_1.png", 10u},
        {"/blends.game", "/blends_baked.game", 4u, 1u, "/blends_1.png", "/blends_baked_1.png", 100u},
        {"/live.game", "/baked.game", 1u, 1u, "/live_1.png", "/baked_1.png", 100u},
        {"/live.game", "/baked.game", 1u, LOOK_SCALE, "/live_3.png", "/baked_3.png", 100u},
        {"/alone.game", "/baked.game", 1u, 1u, "/alone_1.png", "/baked_1.png", 100u},
        {"/alone.game", "/baked.game", 1u, LOOK_SCALE, "/alone_3.png", "/baked_3.png", 100u},
        {"/regions.game", "/regions_baked.game", 2u, 1u, "/regions_1.png", "/regions_baked_1.png", 100u},
        {"/regions.game", "/regions_baked.game", 2u, LOOK_SCALE, "/regions_3.png", "/regions_baked_3.png", 100u},
        {"/lit.game", "/lit_baked.game", 2u, 1u, "/lit_1.png", "/lit_baked_1.png", 50u}};
    for (unsigned int at = 0u; at < 12u; at += 1u)
    {
        looks_compared(&s_pairs[at]);
    }
    return check_ended();
}
