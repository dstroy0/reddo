// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sheet_cut_test.c: the check of the layers of a character sheet on a body (sheet_cut.h). The check paints a sheet with
// a coat, two sleeves and a hat as boxes. A sleeve parts at the elbow, and no pixel of it goes. The coat goes on the
// trunk from the side too, where a sleeve hides the middle of it. Each image stands upright at its place on the sheet
#include "../../../../../../includes/reddo/reddo2d/sheet_cut.h"
#include "../../../../../../includes/reddo/reddo2d/turn.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

#define CHECK_BYTES 65536u
#define CHECK_CELL_DOUBLES (1u << 17u)
#define CHECK_WIDE 400u
#define CHECK_HIGH 140u
#define CHECK_IMAGES 128u

static double s_cell[CHECK_CELL_DOUBLES];
static double s_made_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_body;
static Reddo2dSkeleton s_made;
static Color s_pixels[CHECK_WIDE * CHECK_HIGH];
static Raster s_layer = {.width = CHECK_WIDE, .height = CHECK_HIGH, .pixels = s_pixels};
static char s_out[CHECK_BYTES];

// the second bone of the layer `hat`, EMBED_NULL for none
static const char *s_other;
// the view of the layer `hat`
static unsigned int s_view;
// the skin of the layer `hat`, EMBED_NULL for the skin `default`
static const char *s_skin;
// the first letter of a second layer that goes with `hat`, 0 for none
static char s_more;

// the images that came: the name of each, and the count of its pixels
static char s_name[CHECK_IMAGES][REDDO2D_SHEET_NAME];
static unsigned int s_count[CHECK_IMAGES];
static unsigned int s_images;

static const char s_text[] =
    "skeleton body\nbone m\nbone m.hips y -50\nbone m.hips.trunk rotation -90 length 40\n"
    "bone m.hips.trunk.head x 45 length 20\nbone m.hips.trunk.left x 38 rotation 180 length 20 side -14\n"
    "bone m.hips.trunk.left.low x 20 length 18\nbone m.hips.trunk.right x 38 rotation 180 length 20 side 14\n"
    "bone m.hips.trunk.right.low x 20 length 18\nbone m.hips.one rotation 90 length 25 side -5\n"
    "bone m.hips.one.low x 25 length 24\nbone m.hips.two rotation 90 length 25 side 5\n"
    "bone m.hips.two.low x 25 length 24\nbone m.aim\n"
    "ik a bones m.hips.trunk.left m.hips.trunk.left.low target m.aim mix 0\n"
    "ik b bones m.hips.trunk.right m.hips.trunk.right.low target m.aim mix 0\n"
    "ik c bones m.hips.one m.hips.one.low target m.aim mix 0\n"
    "ik d bones m.hips.two m.hips.two.low target m.aim mix 0\n"
    "animation still\ntime 0\nm.hips.translatey(0)\nend\n"
    "animation bent_front\ntime 0\nm.hips.trunk.right.low.rotate(deg -90)\nend\n";

// A layer of the sheet: its name and its view, then its box against the ground under the character. The side has one
// sleeve, which lies over the middle of the coat
typedef struct
{
    const char *name;
    unsigned int view;
    int box[4];
} CheckLayer;
static const CheckLayer s_layers[] = {
    {"cape", REDDO2D_SHEET_FRONT, {-12, -90, 24, 80}}, {"boot", REDDO2D_SHEET_FRONT, {-8, -24, 6, 20}},
    {"cape", REDDO2D_SHEET_SIDE, {2, -90, 12, 80}},    {"boot", REDDO2D_SHEET_SIDE, {-3, -24, 6, 20}},
    {"coat", REDDO2D_SHEET_FRONT, {-10, -92, 20, 44}}, {"sleeve", REDDO2D_SHEET_FRONT, {-17, -88, 6, 38}},
    {"sleeve", REDDO2D_SHEET_FRONT, {11, -88, 6, 38}}, {"hat", REDDO2D_SHEET_FRONT, {-8, -115, 16, 8}},
    {"coat", REDDO2D_SHEET_SIDE, {-6, -92, 12, 44}},   {"sleeve", REDDO2D_SHEET_SIDE, {-3, -88, 6, 38}},
    {"coat", REDDO2D_SHEET_BACK, {-10, -92, 20, 44}},  {"clasp: gold", REDDO2D_SHEET_BACK, {-2, -60, 4, 4}},
    {"wrap", REDDO2D_SHEET_FRONT, {16, -71, 14, 6}}};
#define CHECK_LAYERS (EMBED_SIZEOF(s_layers) / EMBED_SIZEOF(s_layers[0]))
static const float s_places[REDDO2D_SHEET_VIEWS][2] = {{60.0f, 130.0f},  {200.0f, 130.0f}, {340.0f, 130.0f},
                                                       {130.0f, 130.0f}, {270.0f, 130.0f}, {130.0f, 130.0f},
                                                       {270.0f, 130.0f}};

// the layer `layer` painted as its box. It is the Reddo2dSheetLayerRead of the check
static const Raster *layer_read(void *context, unsigned int layer)
{
    (void)context;
    const CheckLayer *const own = &s_layers[layer];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_pixels, .val = 0u, .bytes = EMBED_SIZEOF(s_pixels));
    for (int y = 0; y < own->box[3]; y += 1)
    {
        for (int x = 0; x < own->box[2]; x += 1)
        {
            // the boxes lie inside the sheet
            const int across = (int)s_places[own->view][0] + own->box[0] + x;
            const int down = (int)s_places[own->view][1] + own->box[1] + y;
            s_pixels[((unsigned int)down * CHECK_WIDE) + (unsigned int)across] = 0xff336699u;
        }
    }
    return &s_layer;
}

// the image `name` kept with the count of its pixels. It is the Reddo2dSheetImagePut of the check
static unsigned int image_put(void *context, const char *name, const Raster *image)
{
    (void)context;
    if (s_images == CHECK_IMAGES)
    {
        return REDDO2D_TABLE_FULL;
    }
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_name[s_images], .src = name, .cap = REDDO2D_SHEET_NAME);
    s_count[s_images] = 0u;
    for (unsigned int at = 0u; at < (image->width * image->height); at += 1u)
    {
        s_count[s_images] += ((image->pixels[at] >> 24u) != 0u) ? 1u : 0u;
    }
    s_images += 1u;
    return REDDO2D_READ;
}

// the `length` bytes at `text` read into `skeleton` at the cell `cell`: 1, or 0
static int reads(Reddo2dSkeleton *skeleton, double *cell, const char *text, unsigned int length)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    if ((EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text, .length = length,
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return 0;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = cell, .skeleton = skeleton);
    return EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length, .skeleton = skeleton,
                      .owner = g_view_owner, .line_out = &line) == REDDO2D_READ;
}

// The sheet cut onto the body in the pose `pose`, with the layer `hat` on the bone `bone`. Each can be EMBED_NULL for
// none
static unsigned int cut(const char *bone, const char *pose)
{
    static Reddo2dSheetLayer s_given[CHECK_LAYERS];
    for (unsigned int at = 0u; at < CHECK_LAYERS; at += 1u)
    {
        const int own = (s_layers[at].name[0] == 'h') || ((s_more != 0) && (s_layers[at].name[0] == s_more));
        s_given[at] = (Reddo2dSheetLayer){.view = (s_layers[at].name[0] == 'h') ? s_view : s_layers[at].view,
                                          .bone = own ? bone : EMBED_NULL,
                                          .other = s_other,
                                          .skin = own ? s_skin : EMBED_NULL};
        EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_given[at].name, .src = s_layers[at].name,
                   .cap = REDDO2D_SHEET_NAME);
    }
    s_images = 0u;
    PlatformText text;
    platform_text_begun(&text, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer =
        EMBED_CALL(reddo2d_sheet_cut.made, Reddo2dSheetCutCfg, .skeleton_read = &s_body, .text = s_text,
                   .length = (unsigned int)(EMBED_SIZEOF(s_text) - 1u), .layers_read = s_given, .layers = CHECK_LAYERS,
                   .layer_read = layer_read, .image_put = image_put, .places_read = s_places, .pose = pose,
                   .folder = "art", .text_out = &text, .owner = g_view_owner);
    const char *const bytes = platform_text_bytes(&text);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&text);
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_out, .cap = CHECK_BYTES);
    answer = ((answer == REDDO2D_READ) && !reads(&s_made, s_made_cell, s_out, length)) ? REDDO2D_UNREAD : answer;
    return answer;
}

// the place in the new skeleton of the first `slot` whose name has `part`, and the count of its slots for none
static unsigned int slot_with(const char *part)
{
    unsigned int found = s_made.count.slots;
    for (unsigned int at = s_made.count.slots; at > 0u; at -= 1u)
    {
        found =
            EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_made.slots[at - 1u].name, .other = part,
                       .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = REDDO2D_CHAIN_BYTES),
                       .cap = REDDO2D_CHAIN_BYTES)
                ? (at - 1u)
                : found;
    }
    return found;
}

// the place of the image whose name has `part`, and the count of the images for none
static unsigned int image_with(const char *part)
{
    unsigned int found = s_images;
    for (unsigned int at = s_images; at > 0u; at -= 1u)
    {
        found =
            EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_name[at - 1u], .other = part,
                       .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = REDDO2D_CHAIN_BYTES),
                       .cap = REDDO2D_SHEET_NAME)
                ? (at - 1u)
                : found;
    }
    return found;
}

// the count of the slots of the bone `bone` with an attachment for the side `end`
static unsigned int slots_of(const char *bone, const char *end)
{
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < s_made.count.attachments; at += 1u)
    {
        const unsigned int own = s_made.slots[s_made.attachments[at].slot].bone;
        count += (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_made.bones[own].name, .other = bone,
                             .cap = REDDO2D_CHAIN_BYTES) &&
                  EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_made.attachments[at].name, .other = end,
                             .cap = REDDO2D_CHAIN_BYTES))
                     ? 1u
                     : 0u;
    }
    return count;
}

static int near(float value, float other)
{
    return arith_abs_f32(value - other) < 0.02f;
}

// 1 where each image of the coat and of the hat stands upright at its place on the sheet, in the view at `yaw`
static int upright(double yaw, const char *end, const float *middle)
{
    static Reddo2dTurnPlace s_place[REDDO2D_BONES];
    (void)EMBED_CALL(reddo2d_turn.viewed, Reddo2dTurnCfg, .skeleton_read = &s_body, .yaws_read = &yaw, .yaws = 1u,
                     .places_out = s_place, .owner = g_view_owner);
    for (unsigned int at = 0u; at < s_made.count.attachments; at += 1u)
    {
        const Reddo2dAttachment *const own = &s_made.attachments[at];
        const unsigned int bone = s_made.slots[own->slot].bone;
        if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own->name, .other = end, .cap = REDDO2D_CHAIN_BYTES) ||
            !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_made.bones[bone].name, .other = "m.hips.trunk",
                        .cap = REDDO2D_CHAIN_BYTES) ||
            !EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_made.slots[own->slot].name, .other = "coat",
                        .other_len = 4u, .cap = REDDO2D_CHAIN_BYTES))
        {
            continue;
        }
        const Reddo2dTurnPlace *const view = &s_place[bone];
        // the places of the check are far inside a float
        const float x = (float)own->value[REDDO2D_ATTACHMENT_X];
        const float y = (float)own->value[REDDO2D_ATTACHMENT_Y];
        const float turn = (float)(own->value[REDDO2D_ATTACHMENT_ROTATION] * (ARITH_PI / 180.0));
        const float across[2] = {arith_cos_f32(turn) * (float)own->value[REDDO2D_ATTACHMENT_SCALE_X],
                                 arith_sin_f32(turn) * (float)own->value[REDDO2D_ATTACHMENT_SCALE_X]};
        const float down[2] = {-arith_sin_f32(turn) * (float)own->value[REDDO2D_ATTACHMENT_SCALE_Y],
                               arith_cos_f32(turn) * (float)own->value[REDDO2D_ATTACHMENT_SCALE_Y]};
        return near((view->a * across[0]) + (view->b * across[1]), 1.0f) &&
               near((view->c * across[0]) + (view->d * across[1]), 0.0f) &&
               near((view->a * down[0]) + (view->b * down[1]), 0.0f) &&
               near((view->c * down[0]) + (view->d * down[1]), 1.0f) &&
               near((view->a * x) + (view->b * y) + view->x, middle[0]) &&
               near((view->c * x) + (view->d * y) + view->y, middle[1]);
    }
    return 0;
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_that(reads(&s_body, s_cell, s_text, (unsigned int)(EMBED_SIZEOF(s_text) - 1u)),
               "the body of the check reads");
    check_that(cut(EMBED_NULL, EMBED_NULL) == REDDO2D_READ, "a sheet goes onto the body, and the new skeleton reads");
    check_that((slots_of("m.hips.trunk.left", "art_front") == 1u) &&
                   (slots_of("m.hips.trunk.left.low", "art_front") == 1u) &&
                   (slots_of("m.hips.trunk.right", "art_front") == 1u) &&
                   (slots_of("m.hips.trunk.right.low", "art_front") == 1u),
               "each sleeve goes on its own arm, in two images that part at the elbow");
    // the two images of the first sleeve come one after the other, and the sleeve has 6 by 38 pixels
    const unsigned int sleeve = image_with("sleeve");
    check_that((s_count[sleeve] + s_count[sleeve + 1u]) >= (6u * 38u), "no pixel of a sleeve goes");
    check_that((slots_of("m.hips.trunk", "art_front") == 3u) && (slots_of("m.hips.trunk.head", "art_front") == 1u),
               "the coat goes on the trunk, and the hat on the head");
    check_that((slots_of("m.hips.trunk", "art_side") == 2u) && (slots_of("m.hips.trunk", "art_back") == 2u),
               "the coat goes on the trunk from the side, where a sleeve lies over it, and from behind");
    check_that((slots_of("m.hips.trunk.left", "art_side") == 1u) && (slots_of("m.hips.trunk.right", "art_side") == 1u),
               "the arm that the side hides takes the sleeve of the other one");
    static const float s_front[2] = {0.0f, -70.0f};
    check_that(upright(0.0, "art_front", s_front) && upright(270.0, "art_side", s_front) &&
                   upright(180.0, "art_back", s_front),
               "an image stands upright at its place from each side");
    check_that(image_with("_clasp__gold") < s_images, "a name of an image has letters, digits and lines alone");
    check_that((slot_with("front_000_cape") < slot_with("front_001_boot")) &&
                   (slot_with("side_009_cape") < s_made.count.slots) &&
                   (slot_with("side_009_cape") > slot_with("side_010_boot")),
               "a cape is under the legs from the front, and over them from the side");
    // the coat is 20 wide and 12 deep, and a row of it from 45 degrees is the square root of half the sum of the
    // squares
    const unsigned int round = slot_with("m.hips.trunk.round_front");
    unsigned int wide = 0u;
    for (unsigned int at = 0u; at < s_made.count.attachments; at += 1u)
    {
        const Reddo2dAttachment *const own = &s_made.attachments[at];
        // the width of an image of the check is a small whole number
        wide = ((own->slot == round) &&
                EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own->name, .other = "art_45", .cap = REDDO2D_CHAIN_BYTES))
                   ? (unsigned int)own->value[REDDO2D_ATTACHMENT_WIDTH]
                   : wide;
    }
    check_that((slots_of("m.hips.trunk", "art_45") == 2u) && (slots_of("m.hips.trunk", "art_225") == 1u) &&
                   (wide >= 16u),
               "a bone has a drawing between the front and the side, and one between the side and the back");
    check_that((cut("m.hips.two", EMBED_NULL) == REDDO2D_READ) && (slots_of("m.hips.two", "art_front") == 1u),
               "a layer with a bone of its own goes there");
    s_other = "m.hips.trunk.head";
    check_that((cut("m.hips.two", EMBED_NULL) == REDDO2D_READ) && (slots_of("m.hips.trunk.head", "art_front") == 1u) &&
                   (slots_of("m.hips.two", "art_front") == 0u),
               "a layer with two bones goes to the nearer one");
    s_other = EMBED_NULL;
    s_skin = "weapon";
    const int parted = cut("m.hips.two", EMBED_NULL) == REDDO2D_READ;
    unsigned int inside = 0u;
    for (unsigned int at = 0u; parted && (at < s_made.count.attachments); at += 1u)
    {
        const Reddo2dAttachment *const own = &s_made.attachments[at];
        const int weapon = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_made.skins[own->skin].name,
                                      .other = "weapon", .cap = REDDO2D_CHAIN_BYTES) != 0;
        const int hat = EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_made.slots[own->slot].name, .other = "_weapon",
                                   .other_len = 7u, .cap = REDDO2D_CHAIN_BYTES) != 0;
        inside += (weapon && hat) ? 1u : 0u;
        inside = (weapon != hat) ? CHECK_IMAGES : inside;
    }
    check_that((s_made.count.skins == 2u) && (inside == 3u),
               "a layer with a skin goes into that skin alone, and nothing else is in it");
    // the layer `wrap` comes next to `hat` in its view, and the coat is between `boot` and `hat`
    s_more = 'w';
    const int beside = (cut("m.hips.two", EMBED_NULL) == REDDO2D_READ) && (slots_of("m.hips.two", "art_front") == 1u);
    s_more = 'b';
    const int apart = (cut("m.hips.two", EMBED_NULL) == REDDO2D_READ) && (slots_of("m.hips.two", "art_front") == 2u);
    s_more = 0;
    check_that(beside && apart, "the layers of a thing are one image, and two where another part is between them");
    s_skin = EMBED_NULL;
    s_view = REDDO2D_SHEET_FRONT_LEFT;
    check_that((cut(EMBED_NULL, EMBED_NULL) == REDDO2D_READ) && (slots_of("m.hips.trunk", "art_45") == 0u) &&
                   (slots_of("m.hips.trunk", "art_225") == 1u) &&
                   ((slots_of("m.hips.trunk.head", "art_45") + slots_of("m.hips.trunk", "art_45")) == 1u),
               "a view between the front and the side takes the place of the drawings there, for both sides");
    s_view = REDDO2D_SHEET_SIDE;
    s_other = "m.hips.two";
    check_that((cut("m.hips.one", EMBED_NULL) == REDDO2D_READ) &&
                   (slots_of("m.hips.one", "art_side") == slots_of("m.hips.two", "art_side")) &&
                   (slots_of("m.hips.one", "art_side") != 0u),
               "a part with two bones is on both of them from the side");
    s_other = EMBED_NULL;
    s_view = REDDO2D_SHEET_FRONT;
    check_that(cut("m.tail", EMBED_NULL) == REDDO2D_NAME_UNKNOWN, "a bone that the body does not have is a refusal");
    check_that((cut(EMBED_NULL, "bent") == REDDO2D_READ) && (slots_of("m.hips.trunk.right.low", "art_front") == 1u),
               "a forearm that bends on the sheet goes on its own bone with the pose of the sheet");
    check_that((s_made.count.animations == 1u) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_made.animations[0].name, .other = "bent_front",
                              .cap = REDDO2D_CHAIN_BYTES),
               "the new skeleton keeps the pose, and no other animation");
    check_that(cut(EMBED_NULL, "none") == REDDO2D_NAME_UNKNOWN, "a pose that the body does not have is a refusal");
    return check_ended();
}
