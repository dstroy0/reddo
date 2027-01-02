// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// live_test.c: the check of the live limbs. A skeleton of strokes plays live, and a skeleton with a fill does not. The
// count gives a capsule for each line and each dot, and REDDO2D_LIVE_STEPS for each curve. An image next to a stroke
// gives one for each run of pixels of one color.
//
// The live bake paints no frame. Each capsule holds its ends in the units of its bone, through the place of its
// attachment. Each frame holds the matrix of each bone from the root, its pen, its light and the draw order. Each
// region holds the place of its frame. The cut of a line gives its part inside a bound
#include "../../../../../../includes/reddo/reddo2d/bake.h"
#include "../../../../../../includes/reddo/reddo2d/scene_internal.h"
#include "../../../check/check.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

// the cell of the tables of the skeleton, and of the live limbs, at the alignment of a double
#define CHECK_CELL_DOUBLES (1u << 16u)
#define CHECK_LIVE_DOUBLES 8192u
// the regions of the atlas of the check
#define CHECK_REGIONS 8u
// the pages of the atlas of the check at most
#define CHECK_ATLAS_PAGES 4u

static double s_cell[CHECK_CELL_DOUBLES];
static double s_live_cell[CHECK_LIVE_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dAtlasRegion s_regions[CHECK_REGIONS];
static Reddo2dAtlasPage s_atlas_pages[CHECK_ATLAS_PAGES];
static Reddo2dAtlas s_atlas;
static Reddo2dLive s_live;
static unsigned int s_page_width;
static Reddo2dLiveCounts s_counts;

// An arm of a red line turns a quarter in a second. A head is a green dot at half alpha with a blue curve. The arm has
// a longer and thicker line too, which the setup pose does not draw
static const char s_stick[] = "skeleton stick\n"
                              "x -16\n"
                              "y -16\n"
                              "size 32 32\n"
                              "fps 2\n"
                              "bone root\n"
                              "bone root.arm\n"
                              "bone root.target x 20\n"
                              "slot root.arm.art attachment limb\n"
                              "slot root.head attachment ball\n"
                              "ik root.arm.ik bones root.arm target root.target mix 0 softness 2 bendPositive false\n"
                              "physics root.arm.swing bone root.arm rotate 1 strength 36 mass 2 damping 0.75 mix 0\n"
                              "skin default\n"
                              "attachment root.arm.art.limb region x 1\n"
                              "line 0 0 10 0 color ff0000ff stroke 2\n"
                              "end\n"
                              "attachment root.head.ball region\n"
                              "dot 0 -6 color 00ff0080 stroke 4\n"
                              "quad 0 0 4 4 8 0 color 0000ffff stroke 1\n"
                              "end\n"
                              "attachment root.arm.art.reached region\n"
                              "line 0 0 30 0 color ff0000ff stroke 8\n"
                              "end\n"
                              "end\n"
                              "animation swing\n"
                              "time 0\n"
                              "root.arm.rotate(deg 0)\n"
                              "time 1\n"
                              "root.arm.rotate(deg 90)\n"
                              "end\n";

// the arm of `s_stick` with a filled square as its head
static const char s_filled[] = "skeleton filled\n"
                               "x -16\n"
                               "y -16\n"
                               "size 32 32\n"
                               "fps 2\n"
                               "bone root\n"
                               "slot root.head attachment box\n"
                               "skin default\n"
                               "attachment root.head.box region\n"
                               "rect -4 -4 8 8 color ff0000ff\n"
                               "end\n"
                               "end\n"
                               "animation still\n"
                               "time 0\n"
                               "end\n";

// The art of the check: the image `face` of 3 by 2 pixels. Its first row is two red pixels and a clear one. Its second
// row is a green pixel at half alpha and two blue ones. The images `eye1` and `eye2` have one pixel each, and `wide`
// has a side past REDDO2D_LIVE_SIDE
static Color s_face_pixels[6] = {0xffff0000u, 0xffff0000u, 0x00000000u, 0x8000ff00u, 0xff0000ffu, 0xff0000ffu};
static Color s_eye_pixels[1] = {0xffffffffu};
static Color s_wide_pixels[REDDO2D_LIVE_SIDE + 1u];
static const Raster s_face = {.width = 3u, .height = 2u, .pixels = s_face_pixels};
static const Raster s_eye = {.width = 1u, .height = 1u, .pixels = s_eye_pixels};
static const Raster s_wide = {.width = REDDO2D_LIVE_SIDE + 1u, .height = 1u, .pixels = s_wide_pixels};
static const Raster *const s_rasters[4] = {&s_eye, &s_eye, &s_face, &s_wide};
// the parts go in the order of their names
static const Reddo2dPngPart s_parts[4] = {{.name = "eye1", .index = -1, .file = 0u},
                                          {.name = "eye2", .index = -1, .file = 1u},
                                          {.name = "face", .index = -1, .file = 2u},
                                          {.name = "wide", .index = -1, .file = 3u}};

// the length of a terminated text of the check, a few hundred bytes at most
static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 16384u);
}

// the text read into the skeleton of the check. The answer is the answer of the read
static unsigned int read_of(const char *text)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    const unsigned int counted = EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text,
                                            .length = length_of(text), .counts_out = &counts);
    if (counted != REDDO2D_READ)
    {
        return counted;
    }
    if (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell))
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &s_skeleton);
    return EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length_of(text),
                      .skeleton = &s_skeleton, .owner = g_view_owner, .line_out = &line);
}

// the width of the page that the bake gives
static void page_kept(void *context, unsigned int page, const Raster *raster)
{
    (void)context;
    (void)page;
    s_page_width = raster->width;
}

// whether `value` is `expected` give or take 2 in 16.16
static int near(embed_i32 value, embed_i32 expected)
{
    return (value >= (expected - 2)) && (value <= (expected + 2));
}

// The answer to whether a coin plays live. The bone `root` has the keys `setup`, and the animation has the key `key`
static unsigned int coin_live(const char *setup, const char *key)
{
    char text[1024];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "skeleton coin\nx -8\ny -8\nsize 16 16\nfps 2\nbone root");
    mmgr_line_put(&line, setup);
    mmgr_line_put(&line, "\nbone root.coin\nslot root.coin.art attachment disc\nskin default\n"
                         "attachment root.coin.art.disc region\ncircle 0 0 6 color ffd35aff\nend\nend\n"
                         "animation spin\ntime 0\n");
    mmgr_line_put(&line, key);
    mmgr_line_put(&line, "\nend\n");
    (void)mmgr_line_finish(&line);
    check_that(read_of(text) == REDDO2D_READ, "the coin reads");
    return EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .counts_out = &s_counts);
}

// a circle that a scale or a shear makes an ellipse does not play live, as a live circle has one radius
static void uneven_checked(void)
{
    check_that(coin_live("", "root.coin.scale(0.5 0.5)") == 1u, "a circle with one scale plays live");
    check_that(coin_live(" scaleX -1", "root.coin.scale(1 1)") == 1u, "a mirrored circle plays live");
    check_that(coin_live("", "root.coin.scale(0.2 1)") == 0u, "a circle with two scales does not play live");
    check_that(coin_live("", "root.scale(0.2 1)") == 0u, "nor does one with two scales on the bone above it");
    check_that(coin_live("", "root.coin.scalex(0.2)") == 0u, "nor does one with a key of one axis");
    check_that(coin_live("", "root.coin.shear(deg 10 0)") == 0u, "nor does one with a shear");
    check_that(coin_live(" scaleY 2", "root.coin.scale(1 1)") == 0u, "nor does one with two scales in the setup pose");
}

static void counted_checked(void)
{
    check_that(read_of(s_filled) == REDDO2D_READ, "the skeleton with a fill reads");
    check_that(
        EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .counts_out = &s_counts) == 0u,
        "a skeleton with a fill does not play live");
    check_that(read_of(s_stick) == REDDO2D_READ, "the skeleton of strokes reads");
    check_that((EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton,
                           .counts_out = &s_counts) == 1u) &&
                   (s_counts.capsules == (3u + REDDO2D_LIVE_STEPS)) && (s_counts.vertices == 0u),
               "a skeleton of strokes plays live, with a capsule for each line and dot, and a run for a curve");
}

// The answer to whether an image plays live. The bone `root.head` has the keys `setup`, and the region of the image has
// the keys `keys`. The bone `root` draws a line where `stroke` is 1. The count of the capsules goes into `capsules_out`
static unsigned int image_live(const char *setup, const char *keys, int stroke, unsigned int *capsules_out)
{
    char text[1024];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "skeleton pixels\nx -16\ny -16\nsize 32 32\nfps 2\nbone root\nbone root.head");
    mmgr_line_put(&line, setup);
    mmgr_line_put(&line, "\nslot root.neck attachment line\nslot root.head.art attachment look\nskin default\n");
    if (stroke == 1)
    {
        mmgr_line_put(&line, "attachment root.neck.line region\nline 0 0 4 0 color ff0000ff stroke 2\nend\n");
    }
    mmgr_line_put(&line, "attachment root.head.art.look region ");
    mmgr_line_put(&line, keys);
    mmgr_line_put(&line, "\nend\nanimation still\ntime 0\nend\n");
    (void)mmgr_line_finish(&line);
    check_that(read_of(text) == REDDO2D_READ, "the skeleton with an image reads");
    const unsigned int answer =
        EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .parts_read = s_parts,
                   .parts_count = 4u, .rasters = s_rasters, .counts_out = &s_counts);
    *capsules_out = s_counts.capsules;
    return answer;
}

// whether the counts of the check are those of one region that is a picture, with no capsule of its image
static int image_pictured(unsigned int capsules)
{
    return (capsules <= 1u) && (s_counts.pictures == 1u) && (s_counts.vertices == 4u) && (s_counts.weights == 4u) &&
           (s_counts.texels == 4u) && (s_counts.indexes == 6u) && (s_counts.bones == 1u);
}

// The counts of a skeleton with the line of a stroke and an image. Their slots have the keys `stroke` and `image`, and
// `more` goes at the end of its skin. The answer is 1 where it plays live
static unsigned int slots_live(const char *stroke, const char *image, const char *more)
{
    char text[1024];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "skeleton pixels\nx -16\ny -16\nsize 32 32\nfps 2\nbone root\nslot root.neck attachment line");
    mmgr_line_put(&line, stroke);
    mmgr_line_put(&line, "\nslot root.art attachment look");
    mmgr_line_put(&line, image);
    mmgr_line_put(&line, "\nskin default\nattachment root.neck.line region\nline 0 0 4 0 color ff0000ff stroke 2\nend\n"
                         "attachment root.art.look region path face\n");
    mmgr_line_put(&line, more);
    mmgr_line_put(&line, "end\nanimation still\ntime 0\nend\n");
    check_that((mmgr_line_finish(&line) != 0u) && (read_of(text) == REDDO2D_READ), "the skeleton with two slots reads");
    return EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .parts_read = s_parts,
                      .parts_count = 4u, .rasters = s_rasters, .counts_out = &s_counts);
}

// a dark color plays live, and so does the blend of an image and a path
static void slots_checked(void)
{
    check_that((slots_live(" dark 102030", " dark 302010", "") == 1u) && (s_counts.pictures == 0u),
               "a skeleton with dark colors plays live, and its small image keeps its capsules");
    check_that((slots_live("", " blend additive", "") == 1u) && (s_counts.pictures == 1u) && (s_counts.capsules == 1u),
               "an image whose slot does not blend normal is a picture");
    check_that(slots_live(" blend additive", "", "") == 0u, "a stroke whose slot does not blend normal is not live");
    check_that(
        slots_live("", "", "attachment root.art.way path\nvertices 0 -10 0 0 0 10\nvertices 0 20 0 30 0 40\nend\n") ==
            1u,
        "a path draws nothing, and its skeleton plays live");
    check_that(slots_live("", "", "attachment root.art.cut clipping\nvertices 0 0 5 0 5 5\nend\n") == 0u,
               "a clip does not play live next to a stroke");
}

// a small image with square pixels plays live next to a stroke as capsules, and each other image is a picture
static void images_counted_checked(void)
{
    unsigned int capsules = 0u;
    Reddo2dLiveCounts artless = {0};
    check_that((image_live("", "path eye count 2 start 1", 1, &capsules) == 1u) && (capsules == 4u),
               "a sequence plays live, with the capsules of its setup image and of each of its images");
    check_that(image_live("", "path gone", 1, &capsules) == 0u, "an image that is not in the art does not play live");
    check_that((image_live("", "path face", 0, &capsules) == 1u) && image_pictured(capsules),
               "the image of a skeleton with no stroke is a picture of four corners");
    check_that((image_live("", "path wide", 1, &capsules) == 1u) && image_pictured(capsules),
               "an image with a side past 64 pixels is a picture too");
    check_that((image_live("", "path face width 6 height 2", 1, &capsules) == 1u) && image_pictured(capsules),
               "and so is one with wide pixels");
    check_that((image_live("", "path face scaleX 2", 1, &capsules) == 1u) && image_pictured(capsules),
               "and so is one with two scales");
    check_that((image_live(" scaleX 2", "path face", 1, &capsules) == 1u) && image_pictured(capsules),
               "and so is one on a bone with two scales");
    check_that(
        (EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .parts_read = s_parts,
                    .parts_count = 4u, .rasters = s_rasters, .strokes = 1u, .counts_out = &artless) == 1u) &&
            (image_live("", "path face", 0, &capsules) == 1u) &&
            (EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .parts_read = s_parts,
                        .parts_count = 4u, .rasters = s_rasters, .strokes = 1u, .counts_out = &artless) == 0u),
        "a call for strokes alone takes a skeleton with a stroke, and not one of images alone");
    check_that((image_live(" x 5", "path face x 10", 1, &capsules) == 1u) && (capsules == 4u),
               "an image plays live, with a capsule for each run of pixels of one color");
    check_that(EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .counts_out = &artless) ==
                   0u,
               "an image with no art does not play live");
}

// the skeleton with an image baked into the live limbs of the check
static void image_baked(void)
{
    const unsigned int frames = EMBED_CALL(reddo2d_bake.frames, Reddo2dBakeCfg, .skeleton_read = &s_skeleton);
    s_counts.frames = frames;
    const unsigned long long bytes = EMBED_CALL(reddo2d_live.bytes, Reddo2dLiveCfg, .counts_read = &s_counts);
    check_that(bytes <= EMBED_SIZEOF(s_live_cell), "the tables of the image fit the cell of the check");
    EMBED_CALL(reddo2d_live.laid, Reddo2dLiveCfg, .counts_read = &s_counts, .live = &s_live, .cell = s_live_cell);
    s_atlas = (Reddo2dAtlas){
        .pages = s_atlas_pages, .pages_room = CHECK_ATLAS_PAGES, .regions = s_regions, .regions_room = CHECK_REGIONS};
    unsigned int refused = 0u;
    check_that(EMBED_CALL(reddo2d_bake.baked, Reddo2dBakeCfg, .skeleton_read = &s_skeleton, .parts_read = s_parts,
                          .parts_count = 4u, .rasters = s_rasters, .skin = REDDO2D_NONE, .page_side = 64u,
                          .atlas = &s_atlas, .page_put = page_kept, .owner = g_view_owner, .refused_out = &refused,
                          .live = &s_live) == REDDO2D_READ,
               "the skeleton with an image bakes live");
}

// The capsules of the image `face` at 10 across of its bone. A pixel is one unit, and the image goes from 8.5 to 11.5
// across and from -1 to 1 down. Its bone is at 5 across, and thus it has points of its own
static void image_baked_checked(void)
{
    image_baked();
    const Reddo2dLiveCapsule *const red = &s_live.capsules[1];
    check_that((red->x0 == (9 << 16)) && (red->x1 == (10 << 16)) && (red->y0 == -32768) && (red->y1 == -32768) &&
                   (red->color == 0xffff0000u),
               "a run goes from the middle of its first pixel to the middle of its last, and a clear pixel has none");
    check_that(red->radius > 46341, "the radius of a run covers the corners of its pixels");
    const Reddo2dLiveCapsule *const green = &s_live.capsules[2];
    check_that((green->x0 == (9 << 16)) && (green->x1 == (9 << 16)) && (green->y0 == 32768) &&
                   (green->color == 0x80008000u),
               "a run of one pixel is a dot, its color multiplied by its alpha");
    check_that((s_live.capsules[3].x0 == (10 << 16)) && (s_live.capsules[3].x1 == (11 << 16)) &&
                   (s_live.capsules[3].color == 0xff0000ffu),
               "the next color of the row starts a new run");
    check_that((s_live.joints[1].first == 1u) && (s_live.joints[1].count == 3u),
               "the joint of the image names its three runs");
    const Reddo2dLiveRig *const rig = s_live.rig;
    check_that((rig->points == 3u) && (rig->local[s_live.bodies[1].tip][0] == (10 << 16)) &&
                   (rig->local[s_live.bodies[1].tip][1] == 0),
               "the ragdoll takes the image as one circle in its middle");
}

// A bone at the origin of its parent, which no key turns, takes the body of its parent
static void carried_checked(void)
{
    unsigned int capsules = 0u;
    check_that(image_live("", "path face x 10", 1, &capsules) == 1u, "an image on a bone that glides plays live");
    image_baked();
    check_that((s_live.rig->points == 2u) && (s_live.bodies[1].origin == s_live.bodies[0].origin) &&
                   (s_live.bodies[1].tip == s_live.bodies[0].tip) && (s_live.bodies[0].tip == 1u),
               "a bone that no key turns goes with the body of its parent in the ragdoll");
}

// whether `value` is `expected` give or take a 256th of a unit, as the weights of an end round
static int beside(embed_i32 value, embed_i32 expected)
{
    return (value >= (expected - 256)) && (value <= (expected + 256));
}

// The image `face` on a mesh of two triangles, whose right side hangs on a bone with a spring. A pixel is three units,
// and the image goes from 4 to 13 across and from -3 to 3 down. The head has a stroke of its own, and thus it has an
// end
static const char s_hair[] = "skeleton hair\nx -16\ny -16\nsize 48 32\nfps 2\n"
                             "bone root\nbone root.head x 5\nbone root.head.lock x 6 length 4\n"
                             "slot root.neck attachment line\nslot root.head.skull attachment line\n"
                             "slot root.head.art attachment look\n"
                             "physics root.head.lock.swing bone root.head.lock rotate 1 strength 3600 damping 0.8\n"
                             "skin default\n"
                             "attachment root.neck.line region\nline 0 0 4 0 color ff0000ff stroke 2\nend\n"
                             "attachment root.head.skull.line region\nline 0 0 0 -9 color ff0000ff stroke 2\nend\n"
                             "attachment root.head.art.look mesh path face width 9 height 6\n"
                             "uvs 0 0 1 0 0 1 1 1\ntriangles 0 1 2 2 1 3\n"
                             "vertices 1 root.head 4 -3 1\nvertices 1 root.head.lock 7 -3 1\n"
                             "vertices 1 root.head 4 3 1\nvertices 1 root.head.lock 7 3 1\nend\n"
                             "end\nanimation still\ntime 0\n";

// The image of `s_hair`. The setup pose puts each end where the image has it, and its weights are those of its place.
// The bone of the right side swings as hair does. Its end is loose with a range, and its root rides on the head
static void hair_checked(void)
{
    char text[2048];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, s_hair);
    mmgr_line_put(&line, "end\n");
    (void)mmgr_line_finish(&line);
    check_that(read_of(text) == REDDO2D_READ, "the skeleton with hair reads");
    check_that((EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .parts_read = s_parts,
                           .parts_count = 4u, .rasters = s_rasters, .counts_out = &s_counts) == 1u) &&
                   (s_counts.capsules == 5u) && (s_counts.vertices == 6u) && (s_counts.weights == 12u) &&
                   (s_counts.bones == 2u),
               "a small image on a mesh plays live, with two ends for each run of its pixels");
    image_baked();
    const Reddo2dLiveCapsule *const run = &s_live.capsules[2];
    check_that(beside(run[0].x0, 360448) && beside(run[0].x1, 557056) && beside(run[0].y0, -98304) &&
                   beside(run[1].x0, 360448) && beside(run[2].x0, 557056) && beside(run[2].x1, 753664) &&
                   beside(run[2].y1, 98304),
               "each end of a run lies where the image has it in the setup pose");
    check_that((run[0].color == 0xffff0000u) && (run[1].color == 0x80008000u) && (run[2].color == 0xff0000ffu) &&
                   near(run[0].radius, 147456),
               "a run keeps the color and the radius of its pixels");
    const Reddo2dLiveVertex *const end = &s_live.vertices[run[0].from - 1u];
    const Reddo2dLiveWeight *const weight = &s_live.weights[end->first];
    check_that((end->count == 2u) && near(weight[0].share + weight[1].share, 65536) && near(weight[1].share, 10923) &&
                   (s_live.bones[weight[1].bone].bone == 2u),
               "the weights of an end are those of its place on the mesh");
    const Reddo2dLiveRig *const rig = s_live.rig;
    const unsigned int root = s_live.bones[weight[1].bone].body.origin;
    const unsigned int tip = s_live.bones[weight[1].bone].body.tip;
    check_that((tip < rig->points) && ((rig->marks[tip] & PHYSICS_MARK_LOOSE) != 0u) &&
                   ((rig->marks[tip] & PHYSICS_MARK_HELD) != 0u),
               "the end of a bone of hair swings, and its joint has a range");
    check_that((root < rig->points) && ((rig->marks[root] & PHYSICS_MARK_PINNED) != 0u) &&
                   (rig->pin_tip[root] != root) && (rig->pin_tip[root] == s_live.bodies[1].tip),
               "the root of hair rides on the head, from its origin to its own end");
}

// the limbs of the skeleton past 32 points, and the points of it: its root, and three on each limb of two bones
#define CHECK_LIMBS 20u
#define CHECK_LIMB_POINTS (1u + (3u * CHECK_LIMBS))

// The line `before`, the name of the limb `limb`, and `after` on `line`. The bone of a limb is root.a to root.t
static void limb_line(VerbaLinea *line, const char *before, unsigned int limb, const char *after)
{
    mmgr_line_put(line, before);
    mmgr_line_put(line, "root.");
    // a limb is below 26
    mmgr_line_ch(line, (char)('a' + (char)limb));
    mmgr_line_put(line, after);
}

// A skeleton of 20 limbs of two bones, each with an ik constraint, has 61 points and 20 reaches. It keeps its whole
// ragdoll, and the places of a frame have the count of the points
static void limbs_checked(void)
{
    static char text[16384];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "skeleton limbs\nx -16\ny -16\nsize 48 200\nfps 2\nbone root\nbone root.goal x 30\n");
    for (unsigned int limb = 0u; limb < CHECK_LIMBS; limb += 1u)
    {
        limb_line(&line, "bone ", limb, " x 8 y ");
        mmgr_line_decimal(&line, limb * 6u, 1u);
        limb_line(&line, "\nbone ", limb, ".low x 9\n");
    }
    for (unsigned int limb = 0u; limb < CHECK_LIMBS; limb += 1u)
    {
        limb_line(&line, "slot ", limb, ".art attachment line\n");
        limb_line(&line, "slot ", limb, ".low.art attachment line\n");
    }
    for (unsigned int limb = 0u; limb < CHECK_LIMBS; limb += 1u)
    {
        limb_line(&line, "ik ", limb, ".ik bones ");
        limb_line(&line, "", limb, " ");
        limb_line(&line, "", limb, ".low target root.goal mix 0\n");
    }
    mmgr_line_put(&line, "skin default\n");
    for (unsigned int limb = 0u; limb < CHECK_LIMBS; limb += 1u)
    {
        limb_line(&line, "attachment ", limb, ".art.line region\nline 0 0 9 0 color ff0000ff stroke 2\nend\n");
        limb_line(&line, "attachment ", limb, ".low.art.line region\nline 0 0 7 0 color ff0000ff stroke 2\nend\n");
    }
    mmgr_line_put(&line, "end\nanimation still\ntime 0\nend\n");
    check_that((mmgr_line_finish(&line) != 0u) && (read_of(text) == REDDO2D_READ), "the skeleton of 20 limbs reads");
    check_that((EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .parts_read = s_parts,
                           .parts_count = 4u, .rasters = s_rasters, .counts_out = &s_counts) == 1u) &&
                   (s_counts.points >= CHECK_LIMB_POINTS),
               "the skeleton of 20 limbs plays live, and its cell has room for each point");
    image_baked();
    const Reddo2dLiveRig *const rig = s_live.rig;
    check_that((rig->points == CHECK_LIMB_POINTS) && (s_live.counts.points == CHECK_LIMB_POINTS) &&
                   (rig->reaches == CHECK_LIMBS),
               "a skeleton past 32 points and 8 reaches keeps its whole ragdoll");
    const Reddo2dLiveReach *const reach = &rig->reach[CHECK_LIMBS - 1u];
    const Reddo2dLiveBody low = s_live.bodies[(2u * CHECK_LIMBS) - 1u];
    const int whole = (low.origin < rig->points) && (low.tip < rig->points) && (reach->end == low.tip) &&
                      (reach->joint == low.origin) && (reach->root == rig->parent[low.origin]);
    check_that(whole, "the last reach goes from the start of the last limb to its end");
    const int last = (int)((CHECK_LIMBS - 1u) * 6u);
    check_that(whole && near(s_live.targets[2u * low.tip], 24 << 16) &&
                   near(s_live.targets[(2u * low.tip) + 1u], last << 16) && near(s_live.rests[low.tip], 7 << 16) &&
                   near(s_live.rests[low.origin], 9 << 16),
               "the frame has the place and the link of each point past the first 32");
}

// The skeleton of `s_hair` read, with `slots` after its slots and `attachments` at the end of its skin. Its mesh has
// the image of the words `mesh`, and `keys` go at its time 0. The counts go into those of the check, and the answer is
// 1 where it plays live
static unsigned int hair_live(const char *slots, const char *mesh, const char *attachments, const char *keys)
{
    static char text[4096];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    const char *const physics = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = s_hair, .other = "physics ",
                                           .other_cap = 32u, .cap = EMBED_SIZEOF(s_hair));
    const char *const path = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = s_hair, .other = "path face",
                                        .other_cap = 32u, .cap = EMBED_SIZEOF(s_hair));
    const char *const end = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = s_hair, .other = "end\nanimation",
                                       .other_cap = 32u, .cap = EMBED_SIZEOF(s_hair));
    (void)mmgr_line_put_n(&line, s_hair, (embed_word)(physics - s_hair));
    mmgr_line_put(&line, slots);
    (void)mmgr_line_put_n(&line, physics, (embed_word)(path - physics));
    mmgr_line_put(&line, mesh);
    (void)mmgr_line_put_n(&line, path + 9, (embed_word)(end - (path + 9)));
    mmgr_line_put(&line, attachments);
    mmgr_line_put(&line, end);
    mmgr_line_put(&line, keys);
    mmgr_line_put(&line, "end\n");
    check_that((mmgr_line_finish(&line) != 0u) && (read_of(text) == REDDO2D_READ), "the skeleton with the mesh reads");
    return EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .parts_read = s_parts,
                      .parts_count = 4u, .rasters = s_rasters, .counts_out = &s_counts);
}

// A linked mesh has the vertices and the weights of its parent with an image of its own. A mesh with a sequence has the
// capsules of each of its images. Neither paints a pixel on the page
static void kinds_checked(void)
{
    check_that(
        (hair_live("slot root.head.two attachment copy\n", "path face",
                   "attachment root.head.two.copy linkedmesh parent look slot root.head.art path eye1\n", "") == 1u) &&
            (s_counts.capsules == 6u) && (s_counts.vertices == 8u) && (s_counts.bones == 2u),
        "a linked mesh plays live with its own image");
    image_baked();
    const Reddo2dLiveJoint *const copy = &s_live.joints[3];
    const Reddo2dLiveCapsule *const run = &s_live.capsules[copy->first];
    const Reddo2dLiveVertex *const end = &s_live.vertices[run->from - 1u];
    const embed_i32 left = s_live.weights[end->first].share;
    check_that((copy->count == 1u) && (end->count == 2u) && near(left + s_live.weights[end->first + 1u].share, 65536) &&
                   (run->x0 >= (4 << 16)) && (run->x1 <= (13 << 16)) && (run->y0 >= -(3 << 16)) &&
                   (run->y1 <= (3 << 16)),
               "its capsules lie on the triangles of its parent, with the weights of the parent");
    check_that(s_page_width == 1u, "a mesh that plays live paints no pixel on the page of its skeleton");
    check_that((hair_live("", "path eye count 2 start 1", "", "") == 1u) && (s_counts.capsules == 5u) &&
                   (s_counts.vertices == 6u),
               "a mesh with a sequence plays live, with the capsules of its setup image and of each of its images");
    image_baked();
    check_that((s_live.joints[2].count == 1u) && (s_live.capsules[s_live.joints[2].first].from != 0u),
               "the joint of the mesh names the image that the sequence shows");
}

// the capsules that a walk of live limbs gave, and their count
typedef struct
{
    SceneCapsule capsule[16];
    unsigned int count;
} CheckWalk;

static void capsule_taken(void *context, const SceneCapsule *capsule)
{
    CheckWalk *const walk = (CheckWalk *)context;
    if (walk->count < 16u)
    {
        walk->capsule[walk->count] = *capsule;
        walk->count += 1u;
    }
}

// the triangles that a walk of live limbs gave, and their count
static SceneTriangle s_triangles[8];
static unsigned int s_triangles_count;

static void triangle_taken(void *context, const SceneTriangle *triangle)
{
    (void)context;
    if (s_triangles_count < 8u)
    {
        s_triangles[s_triangles_count] = *triangle;
        s_triangles_count += 1u;
    }
}

// the live limbs of the check walked between its frames `from` and `to` at the share `share`, at the place 0, 0
static void walked(unsigned int from, unsigned int to, embed_i32 share, CheckWalk *walk)
{
    const SceneView view = {.alpha = 65536, .scale = 1};
    const ScenePose pose = {from, to, share};
    const SceneLive instance = {.across = 1,
                                .down = 1,
                                .matrix = {65536, 0, 0, 65536},
                                .size = 65536,
                                .live = &s_live,
                                .before = pose,
                                .after = pose,
                                .start = pose,
                                .blend = 65536};
    walk->count = 0u;
    s_triangles_count = 0u;
    scene_live_walked(&view, &instance, capsule_taken, triangle_taken, walk);
}

// A deform key moves the last vertex of the mesh by 2 across and 1 down in the second frame. An end takes the part of
// that corner in its triangle. That is 0 on the upper row, a quarter at the middle of the image, and 7 of 12 at its
// right. Halfway between the two frames it takes the half. A linked mesh in another slot takes the keys of its parent
// too
static void deformed_checked(void)
{
    static char text[4096];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, s_hair);
    mmgr_line_put(&line, "root.head.art.deform(look)\nvertices 0 0\n"
                         "time 0.5\nroot.head.art.deform(look offset 6)\nvertices 2 1\n"
                         "time 1\nroot.head.art.deform(look offset 6)\nvertices 2 1\nend\n");
    check_that((mmgr_line_finish(&line) != 0u) && (read_of(text) == REDDO2D_READ), "the skeleton with the keys reads");
    check_that((EMBED_CALL(reddo2d_live.counted, Reddo2dLiveCfg, .skeleton_read = &s_skeleton, .parts_read = s_parts,
                           .parts_count = 4u, .rasters = s_rasters, .counts_out = &s_counts) == 1u) &&
                   (s_counts.corners == 4u) && (s_counts.pulls == 4u) && (s_counts.bends == s_counts.vertices) &&
                   (s_counts.offsets == 5u),
               "a mesh whose vertices have keys plays live, with a place in each frame for the offset of each vertex");
    image_baked();
    CheckWalk rest;
    CheckWalk bent;
    CheckWalk half;
    walked(0u, 0u, 0, &rest);
    walked(1u, 1u, 0, &bent);
    walked(0u, 1u, 32768, &half);
    check_that((rest.count == 5u) && (bent.count == 5u) && (half.count == 5u), "each walk gives the capsules");
    const SceneCapsule *const upper = &bent.capsule[2];
    check_that((upper->x0 == rest.capsule[2].x0) && (upper->y0 == rest.capsule[2].y0) &&
                   (upper->x1 == rest.capsule[2].x1) && (upper->y1 == rest.capsule[2].y1),
               "a run in the other triangle stays");
    const embed_i32 middle = bent.capsule[4].x0 - rest.capsule[4].x0;
    const embed_i32 right = bent.capsule[4].x1 - rest.capsule[4].x1;
    check_that(near(middle, 32768) && near(bent.capsule[4].y0 - rest.capsule[4].y0, 16384) && near(right, 76459) &&
                   near(bent.capsule[4].y1 - rest.capsule[4].y1, 38229),
               "each end moves by its part of the offset of the corner");
    check_that(near(half.capsule[4].x0 - rest.capsule[4].x0, 16384) &&
                   near(half.capsule[4].y1 - rest.capsule[4].y1, 19115),
               "an end goes half of the way between two frames");
    static const char copy[] = "attachment root.head.two.copy linkedmesh parent look slot root.head.art path eye1\n";
    static const char apart[] =
        "attachment root.head.two.copy linkedmesh parent look slot root.head.art path eye1 timelines false\n";
    static const char keys[] = "root.head.art.deform(look offset 6)\nvertices 2 1\n";
    check_that((hair_live("slot root.head.two attachment copy\n", "path face", copy, keys) == 1u) &&
                   (s_counts.offsets == 10u) && (s_counts.corners == 8u),
               "a linked mesh in another slot takes the keys of its parent");
    image_baked();
    CheckWalk both;
    walked(0u, 0u, 0, &both);
    const Reddo2dLiveJoint *const linked = &s_live.joints[3];
    check_that((both.count == 6u) &&
                   (s_live.offsets[2u * (s_live.offset_place[3] - 1u)] ==
                    s_live.offsets[2u * (s_live.offset_place[2] - 1u)]) &&
                   (s_live.offsets[(2u * s_live.offset_place[3]) + 6u] == (2 << 16)) &&
                   (s_live.offsets[(2u * s_live.offset_place[3]) + 7u] == (1 << 16)) && (linked->count == 1u),
               "its offsets in a frame are those of its parent");
    check_that((hair_live("slot root.head.two attachment copy\n", "path face", apart, keys) == 1u) &&
                   (s_counts.offsets == 5u) && (s_counts.corners == 4u),
               "a linked mesh with no timelines of its parent takes none");
}

// whether the corner `at` of the triangle `triangle` lies at `x`, `y` in 16.16, with the texel `u`, `v`
static int corner_at(unsigned int triangle, unsigned int at, embed_i32 x, embed_i32 y, unsigned int u, unsigned int v)
{
    const SceneTriangle *const held = &s_triangles[triangle];
    // a corner of the check is far inside 16.16
    return near((embed_i32)(held->corners[at][0] * 65536.0), x) &&
           near((embed_i32)(held->corners[at][1] * 65536.0), y) && (held->texels[at][0] == (double)u) &&
           (held->texels[at][1] == (double)v);
}

// A mesh with an image past the side of a live image is a picture. It has the two triangles of its mesh, and its image
// is the page of the skeleton. A key moves the last corner by 2 across and 1 down
static void pictured_checked(void)
{
    const Raster *const wide = &s_wide;
    check_that((hair_live("", "path wide", "", "root.head.art.deform(look offset 6)\nvertices 2 1\n") == 1u) &&
                   (s_counts.pictures == 1u) && (s_counts.indexes == 6u) && (s_counts.texels == 4u) &&
                   (s_counts.vertices == 4u) && (s_counts.capsules == 2u),
               "a mesh with a large image plays live as a picture, with a vertex for each vertex of the mesh");
    image_baked();
    check_that((s_page_width == wide->width) && (s_live.joints[2].count == REDDO2D_LIVE_PICTURED) &&
                   (s_live.joints[2].first == 0u),
               "the page of the skeleton has the image, and the joint names the picture");
    CheckWalk walk;
    walked(0u, 0u, 0, &walk);
    check_that((walk.count == 2u) && (s_triangles_count == 2u), "a walk gives the triangles of the picture");
    // the head stands at 5 across, and the vertices are in its units
    check_that(corner_at(0u, 0u, 9 << 16, -(3 << 16), 0u, 0u) &&
                   corner_at(0u, 1u, 18 << 16, -(3 << 16), wide->width, 0u) &&
                   corner_at(0u, 2u, 9 << 16, 3 << 16, 0u, wide->height),
               "each corner has the place of its vertex and its texel");
    check_that(corner_at(1u, 2u, 20 << 16, 4 << 16, wide->width, wide->height),
               "a key moves the corner of its vertex whole");
    const Reddo2dLiveRig *const rig = s_live.rig;
    const unsigned int tip = s_live.bones[1].body.tip;
    check_that((tip < rig->points) && ((rig->marks[tip] & PHYSICS_MARK_LOOSE) != 0u),
               "a picture hangs on a loose bone of the ragdoll as a small image does");
}

static void baked_checked(void)
{
    const unsigned int frames = EMBED_CALL(reddo2d_bake.frames, Reddo2dBakeCfg, .skeleton_read = &s_skeleton);
    s_counts.frames = frames;
    const unsigned long long bytes = EMBED_CALL(reddo2d_live.bytes, Reddo2dLiveCfg, .counts_read = &s_counts);
    check_that(bytes <= EMBED_SIZEOF(s_live_cell), "the tables of the live limbs fit the cell of the check");
    EMBED_CALL(reddo2d_live.laid, Reddo2dLiveCfg, .counts_read = &s_counts, .live = &s_live, .cell = s_live_cell);
    s_atlas = (Reddo2dAtlas){
        .pages = s_atlas_pages, .pages_room = CHECK_ATLAS_PAGES, .regions = s_regions, .regions_room = CHECK_REGIONS};
    unsigned int refused = 0u;
    check_that(EMBED_CALL(reddo2d_bake.baked, Reddo2dBakeCfg, .skeleton_read = &s_skeleton, .skin = REDDO2D_NONE,
                          .page_side = 64u, .atlas = &s_atlas, .page_put = page_kept, .owner = g_view_owner,
                          .refused_out = &refused, .live = &s_live) == REDDO2D_READ,
               "the skeleton bakes live");
    check_that((s_atlas.regions_count == 2u) && (s_regions[0].width == 1u) && (s_page_width <= 4u),
               "the live bake paints no frame, and its page is a clear pixel");
    check_that((s_regions[0].frame == 0u) && (s_regions[1].frame == 1u) && (s_regions[0].pivot_x == 16),
               "each region holds the place of its frame and the root of the frame");
    const Reddo2dLiveCapsule *const limb = &s_live.capsules[0];
    check_that((limb->x0 == (1 << 16)) && (limb->y0 == 0) && (limb->x1 == (11 << 16)) && (limb->radius == (1 << 16)) &&
                   (limb->color == 0xffff0000u),
               "a line goes through the place of its attachment, with half its stroke as its radius");
    const Reddo2dLiveCapsule *const dot = &s_live.capsules[2];
    check_that((dot->x0 == dot->x1) && (dot->y0 == -(6 << 16)) && (dot->radius == (2 << 16)) &&
                   (dot->color == 0x80008000u),
               "a dot is a capsule of no length, its color multiplied by its alpha");
    const Reddo2dLiveCapsule *const curve = &s_live.capsules[3];
    check_that((curve->x0 == 0) && (curve->y0 == 0) && (curve[REDDO2D_LIVE_STEPS - 1u].x1 == (8 << 16)) &&
                   (curve[REDDO2D_LIVE_STEPS - 1u].y1 == 0) && (curve[3].x1 == (4 << 16)) && (curve[3].y1 == (2 << 16)),
               "a curve goes in even steps of its time from its first point to its last");
}

static void joints_checked(void)
{
    const Reddo2dLiveJoint *const first = &s_live.joints[0];
    const Reddo2dLiveJoint *const second = &s_live.joints[s_live.slots];
    check_that((first[0].first == 0u) && (first[0].count == 1u) && (first[1].first == 2u) &&
                   (first[1].count == (1u + REDDO2D_LIVE_STEPS)),
               "each joint names the capsules of its attachment");
    check_that((first[0].matrix[0] == 65536) && (first[0].matrix[1] == 0) && (first[0].matrix[4] == 0) &&
                   (first[0].matrix[5] == 0) && (first[0].pen == 65536) && (first[0].light == 0xffffffffu),
               "the joint of the first frame is the bone at the root, with a whole pen and a white light");
    check_that(near(second[0].matrix[0], 46341) && (second[0].matrix[0] == second[0].matrix[3]) &&
                   (second[0].matrix[1] == -second[0].matrix[2]) && near(second[0].pen, 65536),
               "the joint of the second frame turns an eighth, and its pen stays whole");
    check_that((s_live.order[0] == 0u) && (s_live.order[1] == 1u),
               "the order of a frame is the draw order of its slots");
}

// The rig of `s_stick`. The root is the first point, and the arm at the origin of the root shares it. The head and the
// arm each end in a point at the far end of their capsules. The curve ends at 8 across, and the line at 11
static void rig_checked(void)
{
    const Reddo2dLiveRig *const rig = s_live.rig;
    check_that((rig->points == 3u) && (rig->parent[0] == REDDO2D_LIVE_NO_POINT) && (rig->parent[1] == 0u) &&
                   (rig->parent[2] == 0u) && (rig->local[1][0] == (8 << 16)) && (rig->local[2][0] == (11 << 16)),
               "the rig has the root and an end for the head and for the arm");
    check_that(rig->radius[2] == (1 << 16), "a line that the setup pose does not draw is no part of the body");
    check_that((s_live.bodies[0].origin == 0u) && (s_live.bodies[0].tip == 2u) && (s_live.bodies[1].origin == 0u) &&
                   (s_live.bodies[1].tip == 1u),
               "the body of each slot goes from the root to the end of its bone");
    const embed_i32 *const second = &s_live.targets[rig->points * 2u];
    check_that((s_live.targets[4] == (11 << 16)) && (s_live.targets[5] == 0) && near(s_live.rests[2], 11 << 16) &&
                   near(second[4], 509750) && near(second[4], (second[5] < 0) ? -second[5] : second[5]) &&
                   near(s_live.rests[rig->points + 2u], 11 << 16),
               "the end of the arm turns an eighth in the second frame, and its link keeps 11 units");
    check_that((rig->marks[0] == 0u) && (rig->marks[1] == 0u) && (rig->marks[2] == PHYSICS_MARK_LOOSE) &&
                   near(rig->swing[2], 65536 / 200) && near(rig->drag[2], 65536 / 4) && (rig->swing[1] == 0) &&
                   (rig->drag[1] == 0),
               "a spring that turns the arm makes its end loose, with its strength over its mass and its damping");
    const Reddo2dLiveReach *const reach = &rig->reach[0];
    const int named = EMBED_CALL(memor.cmp, MemoriaCfg, .src = reach->bone, .other = "root.target", .bytes = 12u) == 0;
    check_that((rig->reaches == 1u) && named && (reach->root == 0u) && (reach->joint == REDDO2D_LIVE_NO_POINT) &&
                   (reach->end == 2u) && (reach->softness == (2 << 16)) && (reach->bend == -1),
               "the ik of the arm is a reach of one bone from the root to the end of the arm, toward root.target");
}

// a line from -100 to 100 on each axis: its ends, whether a part of it lies inside, and that part
typedef struct
{
    embed_i64 end[4];
    int there;
    embed_i64 part[4];
} LiveCut;

static void cuts_checked(void)
{
    static const LiveCut s_cuts[] = {{{-3, 4, 50, -60}, 1, {-3, 4, 50, -60}},
                                     {{-100, 100, 100, -100}, 1, {-100, 100, 100, -100}},
                                     {{7, 7, 7, 7}, 1, {7, 7, 7, 7}},
                                     {{-200, 0, 200, 0}, 1, {-100, 0, 100, 0}},
                                     {{0, 0, 200, 100}, 1, {0, 0, 100, 50}},
                                     {{0, -101, 0, 50}, 1, {0, -100, 0, 50}},
                                     {{101, 0, 101, 50}, 0, {101, 0, 101, 50}},
                                     {{-300, 0, 0, 300}, 0, {-300, 0, 0, 300}},
                                     {{-5, -400, 5, -300}, 0, {-5, -400, 5, -300}},
                                     {{200, 200, -200, -200}, 1, {100, 100, -100, -100}}};
    unsigned int wrong = 0u;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_cuts) / EMBED_SIZEOF(s_cuts[0])); at += 1u)
    {
        embed_i64 end[4];
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = end, .src = s_cuts[at].end, .bytes = EMBED_SIZEOF(end));
        const int there = scene_line_cut(end, 100);
        wrong +=
            ((there != s_cuts[at].there) ||
             (EMBED_CALL(memor.cmp, MemoriaCfg, .src = end, .other = s_cuts[at].part, .bytes = EMBED_SIZEOF(end)) != 0))
                ? 1u
                : 0u;
    }
    check_that(wrong == 0u, "a line gives its part inside the bound, and a line inside stays as it is");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    cuts_checked();
    uneven_checked();
    counted_checked();
    baked_checked();
    joints_checked();
    rig_checked();
    slots_checked();
    images_counted_checked();
    image_baked_checked();
    carried_checked();
    hair_checked();
    limbs_checked();
    kinds_checked();
    deformed_checked();
    pictured_checked();
    return check_ended();
}
