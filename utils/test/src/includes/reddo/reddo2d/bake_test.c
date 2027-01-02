// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// bake_test.c: the check of the bake. A skeleton of a square of inline shapes bakes a frame at each step of its fps.
// The trim cuts each frame to its square, and the atlas holds a region for each frame, with its offsets, its pivot and
// its box. The page holds the pixels of each frame at its region. A clip keeps the part of the square inside its
// polygon, and the color of a `slot` tints the square. The root of each frame comes from the foot that goes back.
//
// Two frames of the same pixels share one place on the page. A square on a bone that gravity pulls falls from frame to
// frame, from the start of its animation. A budget and an image that no art has each refuse the bake
#include "../../../../../../includes/reddo/reddo2d/bake.h"
#include "../../../../../../includes/reddo/reddo2d/svg_file.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// the cell of the tables of the check, at the alignment of a double
#define CHECK_CELL_DOUBLES (1u << 16u)
// the regions of the atlas of the check
#define CHECK_REGIONS 16u
// the pages of the atlas of the check at most
#define CHECK_ATLAS_PAGES 4u
// the most pixels of a page that the check keeps
#define CHECK_PAGE_PIXELS 4096u

static double s_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dAtlasRegion s_regions[CHECK_REGIONS];
static Reddo2dAtlasPage s_atlas_pages[CHECK_ATLAS_PAGES];
static Reddo2dAtlas s_atlas;
static Color s_page[CHECK_PAGE_PIXELS];
static unsigned int s_page_width;
static unsigned int s_page_height;
static unsigned int s_pages;

// a square of 8 pixels in red on the root, which moves 4 pixels across in a second. A box of 4 pixels rides on the root
static const char s_square[] = "skeleton dot\n"
                               "x -8\n"
                               "y -8\n"
                               "size 16 16\n"
                               "fps 2\n"
                               "bone root\n"
                               "slot root.body attachment square\n"
                               "slot root.hit attachment box\n"
                               "skin default\n"
                               "attachment root.body.square region\n"
                               "rect -4 -4 8 8 color ff0000ff\n"
                               "end\n"
                               "attachment root.hit.box boundingbox\n"
                               "vertices -2 -2 2 -2 2 2 -2 2\n"
                               "end\n"
                               "end\n"
                               "animation move\n"
                               "time 0\n"
                               "root.translate(px 0 0)\n"
                               "time 1\n"
                               "root.translate(px 4 0)\n"
                               "end\n";

// the still square, whose root is 4.6 pixels from the left of the frame and 8.5 from its top
static const char s_between[] = "skeleton between\n"
                                "x -4.6\n"
                                "y -8.5\n"
                                "size 16 16\n"
                                "fps 2\n"
                                "bone root\n"
                                "slot root.body attachment square\n"
                                "skin default\n"
                                "attachment root.body.square region\n"
                                "rect -4 -4 8 8 color ff0000ff\n"
                                "end\n"
                                "end\n"
                                "animation still\n"
                                "time 0\n"
                                "root.translate(px 0 0)\n"
                                "end\n";

// The square with two feet, each a point attachment on a bone of its own. The high foot goes back 4 pixels in a second,
// and the low foot goes forward 6
static const char s_stepped[] = "skeleton step\n"
                                "x -8\n"
                                "y -8\n"
                                "size 16 16\n"
                                "fps 2\n"
                                "bone root\n"
                                "bone root.foot y 4\n"
                                "bone root.lift y 1\n"
                                "slot root.body attachment square\n"
                                "slot root.foot.toe attachment mark\n"
                                "slot root.lift.toe attachment mark\n"
                                "skin default\n"
                                "attachment root.body.square region\n"
                                "rect -4 -4 8 8 color ff0000ff\n"
                                "end\n"
                                "attachment root.foot.toe.mark point\n"
                                "attachment root.lift.toe.mark point\n"
                                "end\n"
                                "animation step\n"
                                "time 0\n"
                                "root.foot.translate(px 0 0)\n"
                                "root.lift.translate(px 0 0)\n"
                                "time 1\n"
                                "root.foot.translate(px 6 0)\n"
                                "root.lift.translate(px -4 0)\n"
                                "end\n";

// the square under a clip that keeps its left half, with the tint of half its red
static const char s_clipped[] = "skeleton cut\n"
                                "x -8\n"
                                "y -8\n"
                                "size 16 16\n"
                                "fps 1\n"
                                "bone root\n"
                                "slot root.mask attachment half\n"
                                "slot root.body attachment square color 808080ff\n"
                                "skin default\n"
                                "attachment root.mask.half clipping end root.body\n"
                                "vertices -8 -8 0 -8 0 8 -8 8\n"
                                "end\n"
                                "attachment root.body.square region\n"
                                "rect -4 -4 8 8 color ff0000ff\n"
                                "end\n"
                                "end\n"
                                "animation still\n"
                                "time 0\n"
                                "end\n";

// the square under the clip of the vertices `vertices_` with the keys `keys_`
#define CHECK_CUT(keys_, vertices_)                                                                                    \
    "skeleton cut\nx -8\ny -8\nsize 16 16\nfps 1\nbone root\nslot root.mask attachment half\n"                         \
    "slot root.body attachment square\nskin default\nattachment root.mask.half clipping end root.body " keys_          \
    "\nvertices " vertices_ "\nend\nattachment root.body.square region\nrect -4 -4 8 8 color ff0000ff\nend\nend\n"     \
    "animation still\ntime 0\nend\n"
#define CHECK_LEFT "-8 -8 0 -8 0 8 -8 8"
// the whole frame with a notch from its foot up to its middle
#define CHECK_NOTCH "-8 -8 8 -8 8 8 0 0 -8 8"

// the square under the same clip with no `end`, and a second `slot` that shows nothing
static const char s_clipped_on[] = "skeleton cut\n"
                                   "x -8\n"
                                   "y -8\n"
                                   "size 16 16\n"
                                   "fps 1\n"
                                   "bone root\n"
                                   "slot root.mask attachment half\n"
                                   "slot root.none\n"
                                   "slot root.body attachment square\n"
                                   "skin default\n"
                                   "attachment root.mask.half clipping\n"
                                   "vertices -8 -8 0 -8 0 8 -8 8\n"
                                   "end\n"
                                   "attachment root.body.square region\n"
                                   "rect -4 -4 8 8 color ff0000ff\n"
                                   "end\n"
                                   "end\n"
                                   "animation still\n"
                                   "time 0\n"
                                   "end\n";

// The square under a clip whose right side moves to the left by a deform key. A `boundingbox` has half the weight of
// its vertices on a second bone. That bone stands four pixels to the right, and so the box moves by two
static const char s_deformed[] = "skeleton bent\n"
                                 "x -8\n"
                                 "y -8\n"
                                 "size 16 16\n"
                                 "fps 1\n"
                                 "bone root\n"
                                 "bone root.hand\n"
                                 "slot root.mask attachment half\n"
                                 "slot root.body attachment square\n"
                                 "slot root.hit attachment box\n"
                                 "skin default\n"
                                 "attachment root.mask.half clipping end root.body\n"
                                 "vertices -8 -8 0 -8 0 8 -8 8\n"
                                 "end\n"
                                 "attachment root.body.square region\n"
                                 "rect -4 -4 8 8 color ff0000ff\n"
                                 "end\n"
                                 "attachment root.hit.box boundingbox\n"
                                 "vertices 2 root -4 -4 0.5 root.hand -4 -4 0.5\n"
                                 "vertices 2 root -2 -4 0.5 root.hand -2 -4 0.5\n"
                                 "vertices 2 root -2 0 0.5 root.hand -2 0 0.5\n"
                                 "end\n"
                                 "end\n"
                                 "animation still\n"
                                 "time 0\n"
                                 "root.mask.deform(half offset 2)\n"
                                 "vertices -2 0 -2\n"
                                 "root.hand.translate(px 4 0)\n"
                                 "end\n";

// a square that holds still for a second at 2 fps, which gives two frames of the same pixels
static const char s_held[] = "skeleton held\n"
                             "x -8\n"
                             "y -8\n"
                             "size 16 16\n"
                             "fps 2\n"
                             "bone root\n"
                             "slot root.body attachment square\n"
                             "skin default\n"
                             "attachment root.body.square region\n"
                             "rect -4 -4 8 8 color ff0000ff\n"
                             "end\n"
                             "end\n"
                             "animation hold\n"
                             "time 0\n"
                             "root.translate(px 0 0)\n"
                             "time 1\n"
                             "root.translate(px 0 0)\n"
                             "end\n";

// the square of `s_held` on a bone that gravity pulls down, in an animation of four frames that starts at its second
// frame
static const char s_fallen[] = "skeleton fallen\n"
                               "x -8\n"
                               "y -8\n"
                               "size 16 16\n"
                               "fps 4\n"
                               "bone root\n"
                               "bone root.body\n"
                               "slot root.body.look attachment square\n"
                               "physics root.fall bone root.body y 1 gravity 2 damping 0.9\n"
                               "skin default\n"
                               "attachment root.body.look.square region\n"
                               "rect -4 -4 8 8 color ff0000ff\n"
                               "end\n"
                               "end\n"
                               "animation hold start 0.25\n"
                               "time 0\n"
                               "root.translate(px 0 0)\n"
                               "time 1\n"
                               "root.translate(px 0 0)\n"
                               "end\n";

// a region whose image no art has
static const char s_lost[] = "skeleton lost\n"
                             "size 8 8\n"
                             "fps 1\n"
                             "bone root\n"
                             "slot root.body attachment face\n"
                             "skin default\n"
                             "attachment root.body.face region path face\n"
                             "end\n"
                             "animation still\n"
                             "time 0\n"
                             "end\n";

// a region from the image `face`, and the same region at a size of 4 by 4
static const char s_face[] = "skeleton face\n"
                             "x -8\n"
                             "y -8\n"
                             "size 16 16\n"
                             "fps 1\n"
                             "bone root\n"
                             "slot root.body attachment face\n"
                             "skin default\n"
                             "attachment root.body.face region\n"
                             "end\n"
                             "animation still\n"
                             "time 0\n"
                             "end\n";
static const char s_sized[] = "skeleton sized\n"
                              "x -8\n"
                              "y -8\n"
                              "size 16 16\n"
                              "fps 1\n"
                              "bone root\n"
                              "slot root.body attachment face\n"
                              "skin default\n"
                              "attachment root.body.face region width 4 height 4\n"
                              "end\n"
                              "animation still\n"
                              "time 0\n"
                              "end\n";

// the art of SVG: a green box of 6 by 4 in the group `face`, away from the top left of the file
static const char s_art[] = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"32\" height=\"32\">"
                            "<g id=\"face\"><rect x=\"10\" y=\"12\" width=\"6\" height=\"4\" fill=\"#00ff00\"/></g>"
                            "</svg>";

// the length of a terminated text of the check, a few hundred bytes at most
static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 4096u);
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

// the page that the bake gives, kept where it fits the check
static void page_kept(void *context, unsigned int page, const Raster *raster)
{
    (void)context;
    (void)page;
    s_pages += 1u;
    s_page_width = raster->width;
    s_page_height = raster->height;
    const unsigned long long pixels = (unsigned long long)raster->width * raster->height;
    if (pixels <= CHECK_PAGE_PIXELS)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_page, .src = raster->pixels,
                   .bytes = (embed_word)pixels * EMBED_SIZEOF(Color));
    }
}

// the scale of the bakes of the check, 0 for 1
static unsigned int s_scale;

// The bake of the skeleton of the check with the budget `budget`, into the atlas of the check. The answer is the
// answer of the bake
static unsigned int baked(unsigned long long budget, unsigned int *refused)
{
    s_pages = 0u;
    s_atlas = (Reddo2dAtlas){
        .pages = s_atlas_pages, .pages_room = CHECK_ATLAS_PAGES, .regions = s_regions, .regions_room = CHECK_REGIONS};
    return EMBED_CALL(reddo2d_bake.baked, Reddo2dBakeCfg, .skeleton_read = &s_skeleton, .skin = REDDO2D_NONE,
                      .page_side = 64u, .scale = s_scale, .budget = budget, .atlas = &s_atlas, .page_put = page_kept,
                      .owner = g_view_owner, .refused_out = refused);
}

// the pixel of the page at x, y of the region `at`
static Color pixel_of(unsigned int at, unsigned int x, unsigned int y)
{
    const Reddo2dAtlasRegion *const region = &s_regions[at];
    return s_page[((region->y + y) * s_page_width) + region->x + x];
}

// the frames of an animation of `seconds` at 30 a second
static unsigned int frames_of(const char *seconds)
{
    char text[256];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "skeleton length\nsize 8 8\nfps 30\nbone root\nanimation move\ntime ");
    mmgr_line_put(&line, seconds);
    mmgr_line_put(&line, "\nroot.rotate(deg 90)\nend\n");
    (void)mmgr_line_finish(&line);
    check_that(read_of(text) == REDDO2D_READ, "the skeleton of the length reads");
    return EMBED_CALL(reddo2d_bake.frames, Reddo2dBakeCfg, .skeleton_read = &s_skeleton);
}

static void square_checked(void)
{
    unsigned int refused = 0u;
    check_that((frames_of("0.2667") == 8u) && (frames_of("0.3333") == 10u) && (frames_of("0.28") == 9u),
               "a length that the text rounds has its own frames, and a part of a frame has one more");
    check_that(read_of(s_square) == REDDO2D_READ, "the skeleton of the square reads");
    check_that(EMBED_CALL(reddo2d_bake.frames, Reddo2dBakeCfg, .skeleton_read = &s_skeleton) == 2u,
               "an animation of a second at 2 fps has 2 frames");
    check_that(baked(0ULL, &refused) == REDDO2D_READ, "the square bakes");
    check_that((s_atlas.pages_count == 1u) && (s_pages == 1u), "the frames go on one page, and the caller takes it");
    check_that(s_atlas.regions_count == 2u, "the atlas holds a region for each frame");
    const Reddo2dAtlasRegion *const first = &s_regions[0];
    const Reddo2dAtlasRegion *const second = &s_regions[1];
    check_that(EMBED_CALL(memor.cmp, MemoriaCfg, .src = first->name, .other = "dot.move", .bytes = 9u) == 0,
               "a region is named for the skeleton and its animation");
    check_that((first->index == 0) && (second->index == 1), "the regions are in the order of their indexes");
    check_that((first->width == 8u) && (first->height == 8u), "the trim cuts a frame to its square");
    check_that((first->offset_x == 4) && (first->offset_y == 4), "the offsets give the place of the trim in the frame");
    check_that(second->offset_x == 6, "the second frame holds the square 2 pixels further across");
    check_that((first->original_width == 16u) && (first->original_height == 16u),
               "a region keeps the size of its frame");
    check_that((first->pivot_x == 4) && (first->pivot_y == 4), "the pivot is the place of the root in the region");
    check_that((first->duration == 500u), "a frame at 2 fps lasts 500 ms");
    check_that((first->box[0] == 2) && (first->box[1] == 2) && (first->box[2] == 4) && (first->box[3] == 4),
               "the box of the boundingbox is in the region");
    check_that((pixel_of(0u, 0u, 0u) == 0xffff0000u) && (pixel_of(1u, 7u, 7u) == 0xffff0000u),
               "the page holds the red of each square at its region");
    check_that(baked(1ULL, &refused) == REDDO2D_BUDGET, "a budget below the bytes of the bake refuses it");
    s_scale = 2u;
    check_that(baked(0ULL, &refused) == REDDO2D_READ, "the square bakes at the scale 2");
    check_that((first->width == 16u) && (first->height == 16u) && (first->offset_x == 8) && (second->offset_x == 12) &&
                   (first->original_width == 32u) && (first->pivot_x == 8) && (first->box[0] == 4) &&
                   (first->box[2] == 8) && (pixel_of(1u, 15u, 15u) == 0xffff0000u),
               "a bake at the scale 2 draws each unit as two pixels, and its places and boxes are in those pixels");
    s_scale = 0u;
}

// A bar of 200 by 4 on a page of 64 on a side, whose frame is larger than that page. The page doubles its side until
// the bar fits. The frame of a skeleton can also be too large for a bake
static void large_checked(void)
{
    static const char s_large[] = "skeleton bar\n"
                                  "x -150\n"
                                  "y -150\n"
                                  "size 300 300\n"
                                  "fps 1\n"
                                  "bone root\n"
                                  "slot root.body attachment bar\n"
                                  "skin default\n"
                                  "attachment root.body.bar region\n"
                                  "rect -100 -2 200 4 color ff0000ff\n"
                                  "end\n"
                                  "end\n"
                                  "animation still\n"
                                  "end\n";
    unsigned int refused = 0u;
    check_that((read_of(s_large) == REDDO2D_READ) && (baked(0ULL, &refused) == REDDO2D_READ) &&
                   (s_atlas.regions_count == 1u) && (s_atlas.pages_count == 1u),
               "a skeleton whose frame is larger than a page bakes");
    check_that((s_regions[0].width == 200u) && (s_regions[0].height == 4u) && (s_regions[0].original_width == 300u) &&
                   (pixel_of(0u, 199u, 3u) == 0xffff0000u),
               "the page grows until its largest frame fits");
    s_skeleton.width = 273927.84;
    check_that(baked(0ULL, &refused) == REDDO2D_FRAME_LARGE, "a frame past the most pixels of a side is a refusal");
    s_skeleton.width = 65000.0;
    s_skeleton.height = 2000.0;
    check_that(baked(0ULL, &refused) == REDDO2D_FRAME_LARGE, "a frame past the most pixels in all is a refusal");
    s_skeleton.width = 0.0;
    check_that(baked(0ULL, &refused) == REDDO2D_RANGE, "a skeleton with no size is a refusal of its number");
}

// A root between two pixels keeps its fraction in the pivot, and the atlas of the bake reads back the same
static void between_checked(void)
{
    unsigned int refused = 0u;
    check_that((read_of(s_between) == REDDO2D_READ) && (baked(0ULL, &refused) == REDDO2D_READ) &&
                   (s_atlas.regions_count == 1u),
               "the square between the pixels bakes");
    const Reddo2dAtlasRegion region = s_regions[0];
    check_that((region.pivot_fixed[0] == 301466) && (region.pivot_x == 5) &&
                   ((region.pivot_fixed[1] % 65536) == 32768) &&
                   (region.pivot_y == ((region.pivot_fixed[1] + 32768) / 65536)),
               "a pivot keeps its fraction, and its whole number is the nearest one");
    PlatformText text;
    platform_text_begun(&text, 65536u, platform_place_g_view_owner, PLATFORM_TIER_MOVABLE);
    EMBED_CALL(reddo2d_atlas.written, Reddo2dAtlasCfg, .atlas_read = &s_atlas, .out = &text.line);
    const char *const bytes = platform_text_bytes(&text);
    unsigned int line = 0u;
    s_atlas = (Reddo2dAtlas){
        .pages = s_atlas_pages, .pages_room = CHECK_ATLAS_PAGES, .regions = s_regions, .regions_room = CHECK_REGIONS};
    check_that((bytes != EMBED_NULL) &&
                   (EMBED_CALL(reddo2d_atlas.read, Reddo2dAtlasCfg, .text = bytes,
                               .length = (unsigned int)platform_text_size(&text), .atlas = &s_atlas, .line_out = &line,
                               .owner = g_view_owner) == REDDO2D_READ) &&
                   (s_regions[0].pivot_x == region.pivot_x) && (s_regions[0].pivot_y == region.pivot_y) &&
                   (s_regions[0].pivot_fixed[0] == region.pivot_fixed[0]) &&
                   (s_regions[0].pivot_fixed[1] == region.pivot_fixed[1]),
               "the pivot of a bake reads back from its atlas");
    platform_text_ended(&text);
}

static void deformed_checked(void)
{
    unsigned int refused = 0u;
    check_that((read_of(s_deformed) == REDDO2D_READ) && (baked(0ULL, &refused) == REDDO2D_READ),
               "a clip with a deform key and a boundingbox with weights bake");
    check_that((s_regions[0].width == 2u) && (s_regions[0].height == 8u), "the clip cuts at its deformed side");
    check_that((s_regions[0].box[0] == 2) && (s_regions[0].box[1] == 0) && (s_regions[0].box[2] == 2) &&
                   (s_regions[0].box[3] == 4),
               "the box of the boundingbox follows the bones of its weights");
}

static void clip_checked(void)
{
    unsigned int refused = 0u;
    check_that(read_of(s_clipped) == REDDO2D_READ, "the skeleton of the clip reads");
    check_that(baked(0ULL, &refused) == REDDO2D_READ, "the clipped square bakes");
    check_that((s_regions[0].width == 4u) && (s_regions[0].height == 8u), "the clip keeps the left half of the square");
    const Color pixel = pixel_of(0u, 1u, 1u);
    const unsigned int red = (pixel >> 16u) & 0xffu;
    check_that(((pixel >> 24u) == 0xffu) && (red >= 0x7fu) && (red <= 0x81u) && ((pixel & 0xffffu) == 0u),
               "the color of the slot tints the square");
    check_that((read_of(s_clipped_on) == REDDO2D_READ) && (baked(0ULL, &refused) == REDDO2D_READ) &&
                   (s_regions[0].width == 4u) && (s_regions[0].height == 8u),
               "a clip with no `end` cuts each `slot` after it");
    static char own[1024];
    VerbaLinea line = mmgr_line_over(own, EMBED_SIZEOF(own));
    const char *const key = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = s_clipped_on, .other = "half clipping",
                                       .other_cap = 32u, .cap = EMBED_SIZEOF(s_clipped_on));
    (void)mmgr_line_put_n(&line, s_clipped_on, (embed_word)(key - s_clipped_on) + 13u);
    mmgr_line_put(&line, " end root.mask");
    mmgr_line_put(&line, key + 13u);
    (void)mmgr_line_finish(&line);
    check_that((read_of(own) == REDDO2D_READ) && (baked(0ULL, &refused) == REDDO2D_READ) &&
                   (s_regions[0].width == 4u) && (s_regions[0].height == 8u),
               "a clip that names its own `slot` as its `end` cuts each `slot` after it too");
    check_that((read_of(CHECK_CUT("inverse true", CHECK_LEFT)) == REDDO2D_READ) &&
                   (baked(0ULL, &refused) == REDDO2D_READ) && (s_regions[0].width == 4u) &&
                   (s_regions[0].height == 8u) && (s_regions[0].offset_x == 8),
               "a clip with `inverse` keeps the right half of the square");
    check_that((read_of(CHECK_CUT("", CHECK_NOTCH)) == REDDO2D_READ) && (baked(0ULL, &refused) == REDDO2D_READ) &&
                   ((pixel_of(0u, 4u, 0u) >> 24u) == 0xffu) && ((pixel_of(0u, 4u, 7u) >> 24u) == 0u),
               "a clip with a notch leaves the notch out");
    check_that((read_of(CHECK_CUT("convex true", CHECK_NOTCH)) == REDDO2D_READ) &&
                   (baked(0ULL, &refused) == REDDO2D_READ) && ((pixel_of(0u, 4u, 7u) >> 24u) == 0xffu),
               "with `convex` the clip is the hull of its polygon");
}

static void stepped_checked(void)
{
    unsigned int refused = 0u;
    check_that(read_of(s_stepped) == REDDO2D_READ, "the skeleton of the feet reads");
    check_that(baked(0ULL, &refused) == REDDO2D_READ, "the square with feet bakes");
    check_that((s_regions[0].has_root == 1u) && (s_regions[0].root[0] == 0) && (s_regions[0].root[1] == (2 << 16)),
               "the root of a frame goes forward by the move of the foot that goes back to the next frame");
    check_that((s_regions[1].root[0] == (2 << 16)) && (s_regions[1].root[1] == (5 << 16)),
               "the root of the last frame goes on to the first frame, by the other foot as it goes back");
    (void)read_of(s_square);
    (void)baked(0ULL, &refused);
    check_that(s_regions[0].has_root == 0u, "an animation with no point attachment has no root");
}

static void held_checked(void)
{
    unsigned int refused = 0u;
    check_that(read_of(s_held) == REDDO2D_READ, "the skeleton of the held square reads");
    check_that(baked(0ULL, &refused) == REDDO2D_READ, "the held square bakes");
    check_that((s_atlas.regions_count == 2u) && (s_regions[0].x == s_regions[1].x) &&
                   (s_regions[0].y == s_regions[1].y),
               "two frames of the same pixels share one place on the page");
    check_that((s_page_width == 8u) && (s_page_height == 8u), "the page holds the pixels of the two frames once");
}

static void fallen_checked(void)
{
    unsigned int refused = 0u;
    check_that(read_of(s_fallen) == REDDO2D_READ, "the skeleton of the fallen square reads");
    check_that(baked(0ULL, &refused) == REDDO2D_READ, "the fallen square bakes");
    check_that((s_atlas.regions_count == 4u) && (s_regions[0].offset_y == 4) && (s_regions[1].offset_y != 4) &&
                   (s_regions[3].offset_y != s_regions[1].offset_y),
               "the square rests at the start of its animation, then gravity pulls it from frame to frame");
}

static void lost_checked(void)
{
    unsigned int refused = 0u;
    check_that(read_of(s_lost) == REDDO2D_READ, "the skeleton of the lost image reads");
    check_that(baked(0ULL, &refused) == REDDO2D_NAME_UNKNOWN, "a region whose image no art has refuses the bake");
    check_that(refused == 7u, "the refusal gives the line of the attachment");
}

static void art_checked(void)
{
    unsigned int refused = 0u;
    Reddo2dSvgFile file;
    check_that(EMBED_CALL(reddo2d_svg_file.read, Reddo2dSvgFileCfg, .text = s_art, .length = length_of(s_art),
                          .file = &file, .owner = g_view_owner, .line_out = &refused) == REDDO2D_READ,
               "the file of the art reads");
    check_that(read_of(s_face) == REDDO2D_READ, "the skeleton of the art reads");
    s_atlas = (Reddo2dAtlas){
        .pages = s_atlas_pages, .pages_room = CHECK_ATLAS_PAGES, .regions = s_regions, .regions_room = CHECK_REGIONS};
    const unsigned int answer =
        EMBED_CALL(reddo2d_bake.baked, Reddo2dBakeCfg, .skeleton_read = &s_skeleton, .art_read = &file.document,
                   .skin = REDDO2D_NONE, .page_side = 64u, .atlas = &s_atlas, .page_put = page_kept,
                   .owner = g_view_owner, .refused_out = &refused);
    EMBED_CALL(reddo2d_svg_file.ended, Reddo2dSvgFileCfg, .file = &file, .owner = g_view_owner);
    check_that(answer == REDDO2D_READ, "a region from a group of the art bakes");
    check_that((s_regions[0].width == 6u) && (s_regions[0].height == 4u), "the image of a group is its covered box");
    check_that((s_regions[0].offset_x == 5) && (s_regions[0].offset_y == 6),
               "the middle of the image of a group is at the place of its region");
    check_that(pixel_of(0u, 0u, 0u) == 0xff00ff00u, "the page holds the green of the group");
}

static void part_checked(void)
{
    unsigned int refused = 0u;
    static Color blue[4] = {0xff0000ffu, 0xff0000ffu, 0xff0000ffu, 0xff0000ffu};
    const Raster raster = {.width = 2u, .height = 2u, .pixels = blue};
    const Raster *const rasters[1] = {&raster};
    const Reddo2dPngPart part = {.name = "face", .index = -1, .file = 0u};
    check_that(read_of(s_sized) == REDDO2D_READ, "the skeleton of the PNG part reads");
    s_atlas = (Reddo2dAtlas){
        .pages = s_atlas_pages, .pages_room = CHECK_ATLAS_PAGES, .regions = s_regions, .regions_room = CHECK_REGIONS};
    check_that(EMBED_CALL(reddo2d_bake.baked, Reddo2dBakeCfg, .skeleton_read = &s_skeleton, .parts_read = &part,
                          .parts_count = 1u, .rasters = rasters, .skin = REDDO2D_NONE, .page_side = 64u,
                          .atlas = &s_atlas, .page_put = page_kept, .owner = g_view_owner,
                          .refused_out = &refused) == REDDO2D_READ,
               "a region from a PNG part bakes");
    check_that((s_regions[0].width == 4u) && (s_regions[0].height == 4u) && (s_regions[0].offset_x == 6),
               "a PNG part takes the size of its region, with its middle at the place of the region");
    check_that(pixel_of(0u, 3u, 3u) == 0xff0000ffu, "the page holds the blue of the part");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    square_checked();
    between_checked();
    large_checked();
    clip_checked();
    deformed_checked();
    stepped_checked();
    held_checked();
    fallen_checked();
    lost_checked();
    art_checked();
    part_checked();
    return check_ended();
}
