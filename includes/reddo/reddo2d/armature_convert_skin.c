// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// armature_convert_skin.c: the skins of an armature of DragonBones as the skins of Spine.
//
// A slot of DragonBones shows a display by its place in a list, and each skin has a list of its own. A slot of Spine
// shows an attachment by its name. Thus the name in the default skin is the key of that place in each skin.
//
// A region of Spine has no skew. An image with one becomes a mesh of four vertices. The vertices of a mesh with weights
// are in the space of the armature, and those of Spine are in the space of each bone
#include "armature_convert_internal.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "skeleton.h"

// the numbers of a matrix in a file, and those of a bone with its matrix
#define ARMATURE_MATRIX_NUMBERS 6u
#define ARMATURE_POSE_NUMBERS 7u
// how far a skew can be from none for an image that stays a region, in degrees
#define ARMATURE_SKEW_NEAR 0.0001
// the vertices of the polygon of an ellipse
#define ARMATURE_ELLIPSE 16u

unsigned int armature_display(const Armature *armature, unsigned int skin, StatementWord slot, unsigned int place)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int own = (skin != REDDO2D_NONE) ? armature_named(tree, skin, "slot", slot) : REDDO2D_NONE;
    if (own == REDDO2D_NONE)
    {
        return REDDO2D_NONE;
    }
    unsigned int end = 0u;
    unsigned int at = 0u;
    unsigned int display = armature_first(tree, own, "display", &end);
    while ((display < end) && (at < place))
    {
        display = tree->nodes[display].next;
        at += 1u;
    }
    // a place of the list can be empty
    return ((display < end) && (tree->nodes[display].kind == JSON_OBJECT)) ? display : REDDO2D_NONE;
}

unsigned int armature_display_type(const Armature *armature, unsigned int at)
{
    static const char *const s_words[ARMATURE_TYPES] = {"image", "armature", "mesh", "boundingBox", "path"};
    static const char s_codes[] = "01234";
    const unsigned int member = json_child(armature->tree, at, "type");
    unsigned int type = ARMATURE_IMAGE;
    for (unsigned int each = 0u; (member != REDDO2D_NONE) && (each < ARMATURE_TYPES); each += 1u)
    {
        const StatementWord word = armature->tree->nodes[member].text;
        const int coded = (word.length == 1u) && (word.text[0] == s_codes[each]);
        type = (coded || json_word_is(word, s_words[each])) ? each : type;
    }
    return type;
}

unsigned int armature_display_key(const Armature *armature, StatementWord slot, unsigned int place, char *key)
{
    const JsonTree *const tree = armature->tree;
    unsigned int skin = armature->skin;
    unsigned int display = armature_display(armature, skin, slot, place);
    unsigned int end = 0u;
    for (unsigned int each = armature_first(tree, armature->armature, "skin", &end);
         (display == REDDO2D_NONE) && (each < end); each = tree->nodes[each].next)
    {
        skin = each;
        display = armature_display(armature, skin, slot, place);
    }
    if (display == REDDO2D_NONE)
    {
        return 0u;
    }
    const StatementWord name = armature_text(tree, display, "name");
    unsigned int twice = 0u;
    for (unsigned int before = 0u; before < place; before += 1u)
    {
        const unsigned int other = armature_display(armature, skin, slot, before);
        twice += ((other != REDDO2D_NONE) && armature_same(armature_text(tree, other, "name"), name)) ? 1u : 0u;
    }
    VerbaLinea line = mmgr_line_over(key, ARMATURE_KEY_BYTES);
    (void)mmgr_line_put_n(&line, name.text, name.length);
    if ((twice != 0u) || (name.length == 0u))
    {
        // the place tells a display from another one of its name
        mmgr_line_ch(&line, '-');
        mmgr_line_decimal(&line, place, 1u);
    }
    (void)mmgr_line_finish(&line);
    return mmgr_line_ok(&line) ? 1u : 0u;
}

// the size of the image `name` of the atlas into `width` and `height`: 1, or 0 for an image that is not there
static int armature_sized(const Armature *armature, StatementWord name, double *width, double *height)
{
    const JsonTree *const atlas = armature->atlas;
    const unsigned int region = (atlas != EMBED_NULL) ? armature_named(atlas, 0u, "SubTexture", name) : REDDO2D_NONE;
    if (region == REDDO2D_NONE)
    {
        return 0;
    }
    const double across = armature_number(atlas, region, "frameWidth", -1.0);
    const double down = armature_number(atlas, region, "frameHeight", -1.0);
    const int framed = (across > 0.0) && (down > 0.0);
    // a turned region lies on the page with its two sides in the place of each other
    const int turned = armature_truth(atlas, region, "rotated", 0);
    *width = framed ? across : armature_number(atlas, region, turned ? "height" : "width", 0.0);
    *height = framed ? down : armature_number(atlas, region, turned ? "width" : "height", 0.0);
    return 1;
}

// the count of the numbers of the list `key` of the display at `at`
static unsigned int armature_numbers_counted(const JsonTree *tree, unsigned int at, const char *key)
{
    const unsigned int list = json_child(tree, at, key);
    const int numbers = (list != REDDO2D_NONE) && (tree->nodes[list].kind == JSON_NUMBERS);
    return numbers ? json_numbers_counted(tree->nodes[list].text) : 0u;
}

// the numbers of the list `key` of the display at `at` into `out`, which has room for each: 1, or 0 for a word that is
// no number
static int armature_numbers_read(const JsonTree *tree, unsigned int at, const char *key, unsigned int count,
                                 double *out)
{
    const unsigned int list = json_child(tree, at, key);
    unsigned int place = 0u;
    int read = 1;
    for (unsigned int number = 0u; read && (number < count); number += 1u)
    {
        read = statement_number(json_number_next(tree->nodes[list].text, &place), &out[number]) == REDDO2D_READ;
    }
    return read;
}

// the matrix of the 6 numbers at `numbers`
static ArmatureMatrix armature_matrix_of(const double *numbers)
{
    return (ArmatureMatrix){numbers[0], numbers[1], numbers[2], numbers[3], numbers[4], numbers[5]};
}

// Whether the weights of the mesh `mesh` fit its vertices and the `bones` bones of the armature. The count of its
// points goes into it
static int armature_weights_fit(ArmatureMesh *mesh, unsigned int bones)
{
    unsigned int at = 0u;
    int fits = 1;
    mesh->moved = 0u;
    for (unsigned int vertex = 0u; fits && (vertex < (mesh->points_count / 2u)); vertex += 1u)
    {
        const double count = (at < mesh->weights_count) ? mesh->weights[at] : 0.0;
        fits = (count >= 1.0) && (count <= (double)REDDO2D_VERTEX_BONES);
        // the comparisons come first, and thus the cast holds the count
        const unsigned int held = fits ? (unsigned int)count : 0u;
        fits = fits && ((at + 1u + (2u * held)) <= mesh->weights_count);
        for (unsigned int each = 0u; fits && (each < held); each += 1u)
        {
            const double bone = mesh->weights[at + 1u + (2u * each)];
            fits = (bone >= 0.0) && (bone < (double)bones);
        }
        at += 1u + (2u * held);
        mesh->moved += held;
    }
    return fits;
}

unsigned int armature_mesh_read(const Armature *armature, unsigned int at, ArmatureMesh *mesh)
{
    const JsonTree *const tree = armature->tree;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = mesh, .val = 0, .bytes = EMBED_SIZEOF(*mesh));
    mesh->points_count = armature_numbers_counted(tree, at, "vertices");
    mesh->weights_count = armature_numbers_counted(tree, at, "weights");
    mesh->poses_count = armature_numbers_counted(tree, at, "bonePose");
    mesh->own = armature_matrix(armature_transform(tree, at, "transform"));
    mesh->slot = (ArmatureMatrix){.a = 1.0, .d = 1.0};
    const unsigned int whole = mesh->points_count + mesh->weights_count + mesh->poses_count;
    if ((mesh->points_count == 0u) || ((mesh->points_count % 2u) != 0u) ||
        ((mesh->poses_count % ARMATURE_POSE_NUMBERS) != 0u))
    {
        return REDDO2D_RANGE;
    }
    mesh->cell = (double *)g_platform_guard->temporary_buf_alloc((embed_word)whole * EMBED_SIZEOF(double),
                                                                 armature->args->owner);
    if (mesh->cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    mesh->points = mesh->cell;
    mesh->weights = mesh->points + mesh->points_count;
    mesh->poses = mesh->weights + mesh->weights_count;
    double slot[ARMATURE_MATRIX_NUMBERS];
    const int posed = armature_numbers_counted(tree, at, "slotPose") == ARMATURE_MATRIX_NUMBERS;
    const int read = armature_numbers_read(tree, at, "vertices", mesh->points_count, mesh->points) &&
                     armature_numbers_read(tree, at, "weights", mesh->weights_count, mesh->weights) &&
                     armature_numbers_read(tree, at, "bonePose", mesh->poses_count, mesh->poses) &&
                     (!posed || armature_numbers_read(tree, at, "slotPose", ARMATURE_MATRIX_NUMBERS, slot));
    mesh->slot = (read && posed) ? armature_matrix_of(slot) : mesh->slot;
    mesh->moved = mesh->points_count / 2u;
    if (!read || ((mesh->weights_count != 0u) && !armature_weights_fit(mesh, armature->bones_count)))
    {
        armature_mesh_ended(armature, mesh);
        return REDDO2D_RANGE;
    }
    return REDDO2D_READ;
}

void armature_mesh_ended(const Armature *armature, ArmatureMesh *mesh)
{
    g_platform_guard->buf_release(mesh->cell, armature->args->owner);
    mesh->cell = EMBED_NULL;
}

// The point `x`, `y` through the matrix `matrix`, with `change` with no place, into the two numbers at `out`
static void armature_moved(const ArmatureMatrix *matrix, double x, double y, int change, double *out)
{
    out[0] = (matrix->a * x) + (matrix->c * y) + (change ? 0.0 : matrix->x);
    out[1] = (matrix->b * x) + (matrix->d * y) + (change ? 0.0 : matrix->y);
}

// the point `x`, `y` back through the matrix `matrix` into the two numbers at `out`, both 0 for a matrix with no area
static void armature_moved_back(const ArmatureMatrix *matrix, double x, double y, int change, double *out)
{
    const double area = (matrix->a * matrix->d) - (matrix->b * matrix->c);
    const double part = (area != 0.0) ? (1.0 / area) : 0.0;
    const double across = x - (change ? 0.0 : matrix->x);
    const double down = y - (change ? 0.0 : matrix->y);
    out[0] = ((matrix->d * across) - (matrix->c * down)) * part;
    out[1] = ((matrix->a * down) - (matrix->b * across)) * part;
}

// the matrix of the bone `bone` of the mesh in the space of the armature, and one that moves nothing for none
static ArmatureMatrix armature_pose_of(const ArmatureMesh *mesh, double bone)
{
    ArmatureMatrix found = {.a = 1.0, .d = 1.0};
    for (unsigned int at = 0u; at < mesh->poses_count; at += ARMATURE_POSE_NUMBERS)
    {
        found = (mesh->poses[at] == bone) ? armature_matrix_of(mesh->poses + at + 1u) : found;
    }
    return found;
}

void armature_mesh_moved(const ArmatureMesh *mesh, const double *points_read, int change, double *out)
{
    unsigned int at = 0u;
    unsigned int put = 0u;
    for (unsigned int vertex = 0u; vertex < (mesh->points_count / 2u); vertex += 1u)
    {
        double place[2];
        const int weighted = mesh->weights_count != 0u;
        armature_moved(weighted ? &mesh->slot : &mesh->own, points_read[2u * vertex], points_read[(2u * vertex) + 1u],
                       change, place);
        // the read of the mesh holds each count
        const unsigned int bones = weighted ? (unsigned int)mesh->weights[at] : 1u;
        for (unsigned int each = 0u; each < bones; each += 1u)
        {
            double moved[2] = {place[0], place[1]};
            if (weighted)
            {
                const ArmatureMatrix pose = armature_pose_of(mesh, mesh->weights[at + 1u + (2u * each)]);
                armature_moved_back(&pose, place[0], place[1], change, moved);
            }
            out[2u * put] = moved[0];
            out[(2u * put) + 1u] = -moved[1];
            put += 1u;
        }
        at += weighted ? (1u + (2u * bones)) : 0u;
    }
}

// The numbers of the list `key` of the display at `at` as the list `name` of the JSON
static void armature_list_put(Armature *armature, unsigned int at, const char *key, const char *name)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int count = armature_numbers_counted(tree, at, key);
    const unsigned int list = json_child(tree, at, key);
    unsigned int place = 0u;
    armature_open(armature, name, '[');
    for (unsigned int number = 0u; number < count; number += 1u)
    {
        double value = 0.0;
        (void)statement_number(json_number_next(tree->nodes[list].text, &place), &value);
        armature_value_put(armature, value);
    }
    armature_close(armature, ']');
}

// Whether the edge from `one` to `other` is on the border of the triangles of the `count` numbers at `triangles`. An
// edge inside belongs to two triangles
static int armature_edge_outer(const double *triangles, unsigned int count, double one, double other)
{
    unsigned int found = 0u;
    for (unsigned int at = 0u; at < count; at += 3u)
    {
        for (unsigned int side = 0u; side < 3u; side += 1u)
        {
            const double from = triangles[at + side];
            const double to = triangles[at + ((side + 1u) % 3u)];
            found += (((from == one) && (to == other)) || ((from == other) && (to == one))) ? 1u : 0u;
        }
    }
    return found == 1u;
}

// The count of the hull of the mesh of `vertices` vertices whose triangles are those of the display at `at`. The first
// vertices of the mesh are its hull in Spine. The answer is 0 where the first ones are not the border
static unsigned int armature_hull(const Armature *armature, unsigned int at, unsigned int vertices)
{
    const unsigned int count = armature_numbers_counted(armature->tree, at, "triangles");
    // a mesh with no hole has two triangles for each vertex, less one for each vertex of the hull, and less two
    const unsigned int whole = 2u * vertices;
    const unsigned int inner = (count / 3u) + 2u;
    const unsigned int hull = (whole > inner) ? (whole - inner) : 0u;
    if ((hull < 3u) || (hull > vertices))
    {
        return 0u;
    }
    double *const triangles = (double *)g_platform_guard->temporary_buf_alloc((embed_word)count * EMBED_SIZEOF(double),
                                                                              armature->args->owner);
    if (triangles == EMBED_NULL)
    {
        return 0u;
    }
    int is = armature_numbers_read(armature->tree, at, "triangles", count, triangles) && ((count % 3u) == 0u);
    for (unsigned int vertex = 0u; is && (vertex < hull); vertex += 1u)
    {
        is = armature_edge_outer(triangles, count, (double)vertex, (double)((vertex + 1u) % hull));
    }
    g_platform_guard->buf_release(triangles, armature->args->owner);
    return is ? hull : 0u;
}

// The vertices of the mesh `mesh` as those of Spine. A vertex with weights has the count of its bones, and then the
// place, x, y and the weight of each. The answer is REDDO2D_READ or REDDO2D_NO_CELL
static unsigned int armature_vertices_put(Armature *armature, const ArmatureMesh *mesh)
{
    const embed_word bytes = (embed_word)mesh->moved * 2u * EMBED_SIZEOF(double);
    double *const out = (double *)g_platform_guard->temporary_buf_alloc(bytes, armature->args->owner);
    if (out == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    armature_mesh_moved(mesh, mesh->points, 0, out);
    armature_open(armature, "vertices", '[');
    unsigned int at = 0u;
    unsigned int put = 0u;
    for (unsigned int vertex = 0u; vertex < (mesh->points_count / 2u); vertex += 1u)
    {
        const int weighted = mesh->weights_count != 0u;
        // the read of the mesh holds each count and each bone
        const unsigned int bones = weighted ? (unsigned int)mesh->weights[at] : 1u;
        if (weighted)
        {
            armature_value_put(armature, (double)bones);
        }
        for (unsigned int each = 0u; each < bones; each += 1u)
        {
            if (weighted)
            {
                armature_value_put(armature,
                                   (double)armature->places[(unsigned int)mesh->weights[at + 1u + (2u * each)]]);
            }
            armature_value_put(armature, out[2u * put]);
            armature_value_put(armature, out[(2u * put) + 1u]);
            if (weighted)
            {
                armature_value_put(armature, mesh->weights[at + 2u + (2u * each)]);
            }
            put += 1u;
        }
        at += weighted ? (1u + (2u * bones)) : 0u;
    }
    armature_close(armature, ']');
    g_platform_guard->buf_release(out, armature->args->owner);
    return REDDO2D_READ;
}

// The corners of a box of `width` by `height` as four vertices of Spine, through the matrix `matrix`. `across` and
// `down` are the part of the box before the place of the display
static void armature_corners_put(Armature *armature, const ArmatureMatrix *matrix, double width, double height,
                                 double across, double down)
{
    static const double s_corners[][2] = {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
    armature_open(armature, "vertices", '[');
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        double place[2];
        armature_moved(matrix, (s_corners[at][0] - across) * width, (s_corners[at][1] - down) * height, 0, place);
        armature_value_put(armature, place[0]);
        armature_value_put(armature, -place[1]);
    }
    armature_close(armature, ']');
}

// the path of the image of the display at `at`, which is its name where it gives none
static StatementWord armature_path(const JsonTree *tree, unsigned int at)
{
    const StatementWord path = armature_text(tree, at, "path");
    return (path.length != 0u) ? path : armature_text(tree, at, "name");
}

// the path and the size of the image of the display at `at`: 1, or 0 with a note for an image with no size
static int armature_image_put(Armature *armature, unsigned int at, double *width, double *height)
{
    const StatementWord path = armature_path(armature->tree, at);
    const int sized = armature_sized(armature, path, width, height);
    armature_key(armature, "path");
    armature_word_put(armature, path);
    if (sized)
    {
        armature_number_put(armature, "width", *width);
        armature_number_put(armature, "height", *height);
    }
    else
    {
        armature_noted(armature, path, "the texture atlas has no such image, and it goes in with no size");
    }
    return sized;
}

static void armature_region_put(Armature *armature, unsigned int at)
{
    const JsonTree *const tree = armature->tree;
    ArmatureTransform transform = armature_transform(tree, at, "transform");
    const unsigned int pivot = json_child(tree, at, "pivot");
    const double across = (pivot != REDDO2D_NONE) ? armature_number(tree, pivot, "x", 0.0) : 0.5;
    const double down = (pivot != REDDO2D_NONE) ? armature_number(tree, pivot, "y", 0.0) : 0.5;
    const double skew = armature_turn(transform.skew);
    // a skew of a half turn is a mirror
    const int mirrored = (skew < (ARMATURE_SKEW_NEAR - 180.0)) || (skew > (180.0 - ARMATURE_SKEW_NEAR));
    const int straight = mirrored || ((skew < ARMATURE_SKEW_NEAR) && (skew > -ARMATURE_SKEW_NEAR));
    const ArmatureMatrix matrix = armature_matrix(transform);
    double width = 0.0;
    double height = 0.0;
    if (!straight)
    {
        static const double s_uvs[] = {0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0};
        static const double s_triangles[] = {0.0, 1.0, 2.0, 2.0, 3.0, 0.0};
        armature_text_put(armature, "type", "mesh");
        (void)armature_image_put(armature, at, &width, &height);
        armature_open(armature, "uvs", '[');
        for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_uvs) / EMBED_SIZEOF(s_uvs[0])); each += 1u)
        {
            armature_value_put(armature, s_uvs[each]);
        }
        armature_close(armature, ']');
        armature_open(armature, "triangles", '[');
        for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_triangles) / EMBED_SIZEOF(s_triangles[0])); each += 1u)
        {
            armature_value_put(armature, s_triangles[each]);
        }
        armature_close(armature, ']');
        armature_corners_put(armature, &matrix, width, height, across, down);
        armature_number_put(armature, "hull", 4.0);
        return;
    }
    (void)armature_image_put(armature, at, &width, &height);
    double place[2];
    // Spine has the place of the middle of the image
    armature_moved(&matrix, (0.5 - across) * width, (0.5 - down) * height, 0, place);
    armature_number_put(armature, "x", place[0]);
    armature_number_put(armature, "y", -place[1]);
    armature_number_put(armature, "rotation", -transform.turn);
    armature_number_put(armature, "scaleX", transform.scale_x);
    armature_number_put(armature, "scaleY", mirrored ? -transform.scale_y : transform.scale_y);
}

// the mesh of the display at `at`, whose lists are those of the display at `from`: the answer of its read
static unsigned int armature_mesh_put(Armature *armature, unsigned int at, unsigned int from)
{
    ArmatureMesh mesh;
    double width = 0.0;
    double height = 0.0;
    unsigned int answer = armature_mesh_read(armature, from, &mesh);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    armature_text_put(armature, "type", "mesh");
    (void)armature_image_put(armature, at, &width, &height);
    armature_list_put(armature, from, "uvs", "uvs");
    armature_list_put(armature, from, "triangles", "triangles");
    answer = armature_vertices_put(armature, &mesh);
    const unsigned int hull = armature_hull(armature, from, mesh.points_count / 2u);
    armature_number_put(armature, "hull", (double)hull);
    if (hull == 0u)
    {
        armature_noted(armature, armature_text(armature->tree, at, "name"),
                       "the first vertices of this mesh are not its hull, and it goes in with no hull");
    }
    armature_mesh_ended(armature, &mesh);
    return answer;
}

// The mesh of the display at `at` in the slot `slot` of the skin `skin`, which takes the lists of another mesh
static unsigned int armature_linked_put(Armature *armature, unsigned int at, unsigned int skin, StatementWord slot)
{
    const JsonTree *const tree = armature->tree;
    const StatementWord share = armature_text(tree, at, "share");
    const StatementWord from = armature_text(tree, at, "skin");
    const unsigned int named =
        (from.length != 0u) ? armature_named(tree, armature->armature, "skin", from) : REDDO2D_NONE;
    const unsigned int holder = (named != REDDO2D_NONE) ? named : armature->skin;
    unsigned int end = 0u;
    unsigned int mesh = REDDO2D_NONE;
    for (unsigned int each = armature_first(tree, holder, "slot", &end); (mesh == REDDO2D_NONE) && (each < end);
         each = tree->nodes[each].next)
    {
        mesh = armature_named(tree, each, "display", share);
    }
    if (mesh == REDDO2D_NONE)
    {
        armature_noted(armature, armature_text(tree, at, "name"), "the mesh that it shares is not there");
        return REDDO2D_NAME_UNKNOWN;
    }
    // the parent of a linked mesh of Spine is in the same slot
    const unsigned int own = armature_named(tree, holder, "slot", slot);
    const int linked = (own != REDDO2D_NONE) && (armature_named(tree, own, "display", share) == mesh);
    if (!linked)
    {
        return armature_mesh_put(armature, at, mesh);
    }
    double width = 0.0;
    double height = 0.0;
    armature_text_put(armature, "type", "linkedmesh");
    (void)armature_image_put(armature, at, &width, &height);
    armature_key(armature, "parent");
    armature_word_put(armature, share);
    if ((holder != skin) && (holder != armature->skin))
    {
        armature_key(armature, "skin");
        armature_word_put(armature, armature_text(tree, holder, "name"));
    }
    armature_key(armature, "timelines");
    mmgr_line_put(armature->out, armature_truth(tree, at, "inheritDeform", 1) ? "true" : "false");
    armature->comma = 1u;
    return REDDO2D_READ;
}

// the polygon of the box or of the ellipse of the display at `at`
static void armature_box_put(Armature *armature, unsigned int at)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int type = json_child(tree, at, "subType");
    const StatementWord none = {"", 0u};
    const StatementWord word = (type != REDDO2D_NONE) ? tree->nodes[type].text : none;
    const ArmatureMatrix matrix = armature_matrix(armature_transform(tree, at, "transform"));
    const double width = armature_number(tree, at, "width", 0.0);
    const double height = armature_number(tree, at, "height", 0.0);
    armature_text_put(armature, "type", "boundingbox");
    if (json_word_is(word, "polygon") || json_word_is(word, "2"))
    {
        ArmatureMesh mesh;
        const int read = armature_mesh_read(armature, at, &mesh) == REDDO2D_READ;
        armature_number_put(armature, "vertexCount", read ? (double)(mesh.points_count / 2u) : 0.0);
        if (read)
        {
            // a box has no weights, and thus no cell for them
            (void)armature_vertices_put(armature, &mesh);
            armature_mesh_ended(armature, &mesh);
        }
        return;
    }
    const int round = json_word_is(word, "ellipse") || json_word_is(word, "1");
    armature_number_put(armature, "vertexCount", round ? (double)ARMATURE_ELLIPSE : 4.0);
    if (!round)
    {
        armature_corners_put(armature, &matrix, width, height, 0.5, 0.5);
        return;
    }
    armature_open(armature, "vertices", '[');
    for (unsigned int each = 0u; each < ARMATURE_ELLIPSE; each += 1u)
    {
        const double turn = (2.0 * ARITH_PI * (double)each) / (double)ARMATURE_ELLIPSE;
        double place[2];
        armature_moved(&matrix, 0.5 * width * arith_cos(turn), 0.5 * height * arith_sin(turn), 0, place);
        armature_value_put(armature, place[0]);
        armature_value_put(armature, -place[1]);
    }
    armature_close(armature, ']');
}

// The display at `at` of the slot `slot` of the skin `skin` as an attachment of the key `key`: the answer of its read
static unsigned int armature_display_put(Armature *armature, unsigned int at, unsigned int skin, StatementWord slot,
                                         const char *key)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int type = armature_display_type(armature, at);
    const ArmatureTransform transform = armature_transform(tree, at, "transform");
    unsigned int answer = REDDO2D_READ;
    armature_word_key(armature, armature_key_word(key));
    armature_open(armature, EMBED_NULL, '{');
    switch (type)
    {
    case ARMATURE_MESH:
        answer = (json_child(tree, at, "share") != REDDO2D_NONE) ? armature_linked_put(armature, at, skin, slot)
                                                                 : armature_mesh_put(armature, at, at);
        break;
    case ARMATURE_BOX:
        armature_box_put(armature, at);
        break;
    case ARMATURE_IMAGE:
        armature_region_put(armature, at);
        break;
    default:
        armature_text_put(armature, "type", "point");
        armature_number_put(armature, "x", transform.x);
        armature_number_put(armature, "y", -transform.y);
        armature_number_put(armature, "rotation", -transform.turn);
        armature_noted(armature, armature_key_word(key),
                       (type == ARMATURE_CHILD)
                           ? "an armature inside an armature has no match, and it goes in as a point"
                           : "a path of DragonBones stays out, and a point has its place");
        break;
    }
    armature_close(armature, '}');
    return answer;
}

unsigned int armature_skins_put(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    unsigned int answer = REDDO2D_READ;
    unsigned int end = 0u;
    armature_open(armature, "skins", '[');
    for (unsigned int skin = armature_first(tree, armature->armature, "skin", &end);
         (answer == REDDO2D_READ) && (skin < end); skin = tree->nodes[skin].next)
    {
        const StatementWord name = armature_text(tree, skin, "name");
        unsigned int slots = 0u;
        armature_open(armature, EMBED_NULL, '{');
        armature_key(armature, "name");
        armature_word_put(armature, (skin == armature->skin) ? armature_key_word("default") : name);
        armature_open(armature, "attachments", '{');
        for (unsigned int slot = armature_first(tree, skin, "slot", &slots); (answer == REDDO2D_READ) && (slot < slots);
             slot = tree->nodes[slot].next)
        {
            const StatementWord own = armature_text(tree, slot, "name");
            unsigned int displays = 0u;
            unsigned int place = 0u;
            // the runtime has no use for the displays of a slot that is not there
            if (armature_named(tree, armature->armature, "slot", own) == REDDO2D_NONE)
            {
                continue;
            }
            armature_word_key(armature, own);
            armature_open(armature, EMBED_NULL, '{');
            for (unsigned int display = armature_first(tree, slot, "display", &displays);
                 (answer == REDDO2D_READ) && (display < displays); display = tree->nodes[display].next)
            {
                char key[ARMATURE_KEY_BYTES];
                if ((tree->nodes[display].kind == JSON_OBJECT) &&
                    (armature_display_key(armature, own, place, key) != 0u))
                {
                    answer = armature_display_put(armature, display, skin, own, key);
                }
                place += 1u;
            }
            armature_close(armature, '}');
        }
        armature_close(armature, '}');
        armature_close(armature, '}');
    }
    armature_close(armature, ']');
    return answer;
}
