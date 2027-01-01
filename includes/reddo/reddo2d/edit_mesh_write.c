// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// edit_mesh_write.c: the block of a mesh written anew, as a mesh or as a region. Its deform keys go with it
// (edit_vertex_keys.c)
#include "edit_mesh_internal.h"

// the numbers on one line of a list, and the round of a UV
#define MESH_LINE_NUMBERS 12u
#define MESH_UV 100000.0

// The values that a write of the statement leaves out, as the bits of their places. They are the transform, the hull,
// and the width with the height
#define MESH_CUT_TRANSFORM ((1u << EDIT_MESH_VALUES) - 1u)
#define MESH_CUT_HULL (1u << REDDO2D_ATTACHMENT_HULL)
#define MESH_CUT_SIZE ((1u << REDDO2D_ATTACHMENT_WIDTH) | (1u << REDDO2D_ATTACHMENT_HEIGHT))

// The statement at the byte `at` onto `out` with the type `type`, without the keys of `cut`. 1, or 0 where the words
// are no statement of an attachment
static int mesh_words_put(const Reddo2dEditCfg *args, unsigned int at, unsigned int type, unsigned int cut)
{
    VerbaLinea *const out = args->out;
    const StatementLine line = statement_line(args->text, args->length, at);
    const char *const end = line.text + line.length;
    const char *const front = args->text + at;
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    if ((statement_words_split(line.text, line.length, words, &count) != REDDO2D_READ) || (count < 3u))
    {
        return 0;
    }
    // a statement that changes its type leaves out its transform, and each key that the new type does not have
    const char *const named = skeleton_code_word(SKELETON_WORDS_TYPE, type);
    const unsigned int cuts = cut | (statement_word_is(words[2], named) ? 0u : MESH_CUT_TRANSFORM);
    const StatementRecord keys = statement_record(SKELETON_RULED(SKELETON_RULES_REGION + type), EMBED_NULL, EMBED_NULL);
    (void)mmgr_line_put_n(out, front, (embed_word)(statement_word_end(end, words[1]) - front));
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, named);
    for (unsigned int word = 3u; (word + 1u) < count; word += 2u)
    {
        const StatementKey *const key = statement_key_found(&keys, words[word]);
        const unsigned int place = skeleton_value_place(words[word], SKELETON_RULES_REGION + type);
        const int goes = (key == EMBED_NULL) || ((place != REDDO2D_NONE) && (((cuts >> place) & 1u) != 0u));
        if (!goes)
        {
            mmgr_line_ch(out, ' ');
            (void)mmgr_line_put_n(out, words[word].text,
                                  (embed_word)(statement_word_end(end, words[word + 1u]) - words[word].text));
        }
    }
    return 1;
}

// the word of the value `place` of an attachment of the type `type` onto `out`, with a blank before it
static void mesh_key_put(VerbaLinea *out, unsigned int type, unsigned int place)
{
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, skeleton_key_word(SKELETON_RULES_REGION + type, STATEMENT_NUMBER, place));
}

// 1 where the statement of the attachment gives the width and the height `size`, as a write rounds them
static int mesh_size_given(const Reddo2dEditCfg *args, const double *size)
{
    static const unsigned int s_sides[2] = {REDDO2D_ATTACHMENT_WIDTH, REDDO2D_ATTACHMENT_HEIGHT};
    const Reddo2dAttachment *const attachment = &args->skeleton_read->attachments[args->attachment];
    int given = 1;
    for (unsigned int side = 0u; side < 2u; side += 1u)
    {
        const double off = (attachment->value[s_sides[side]] - size[side]) * EDIT_PLACE;
        given = given && ((attachment->given & (1u << s_sides[side])) != 0u) && (off < 0.5) && (off > -0.5);
    }
    return given;
}

void edit_mesh_statement_put(const Reddo2dEditCfg *args, unsigned int at, const double *size)
{
    const int given = mesh_size_given(args, size);
    // the read took each statement of the text, and so its words split
    (void)mesh_words_put(args, at, REDDO2D_ATTACHMENT_MESH, MESH_CUT_HULL | (given ? 0u : MESH_CUT_SIZE));
    if (!given)
    {
        // the size of an image is far inside the range of a float
        mesh_key_put(args->out, REDDO2D_ATTACHMENT_MESH, REDDO2D_ATTACHMENT_WIDTH);
        edit_number_put(args->out, (float)size[0], EDIT_PLACE);
        mesh_key_put(args->out, REDDO2D_ATTACHMENT_MESH, REDDO2D_ATTACHMENT_HEIGHT);
        edit_number_put(args->out, (float)size[1], EDIT_PLACE);
    }
}

unsigned int edit_mesh_line_at(const Reddo2dEditCfg *args, unsigned int number)
{
    unsigned int at = 0u;
    for (unsigned int line = 1u; (line < number) && (at < args->length); line += 1u)
    {
        at = statement_line(args->text, args->length, at).next;
    }
    return at;
}

// The transform `value` of an attachment of the type `type` onto `out`, from its value `first` on. A value that is the
// default of its key stays out
static void mesh_transform_put(const Reddo2dEditCfg *args, unsigned int type, const double *value, unsigned int first)
{
    const double *const defaults = skeleton_rules(SKELETON_RULES_ATTACHMENT)->defaults;
    static const double s_rounds[EDIT_MESH_VALUES] = {EDIT_PLACE, EDIT_PLACE, EDIT_PLACE, EDIT_WEIGHT, EDIT_WEIGHT};
    for (unsigned int key = first; key < EDIT_MESH_VALUES; key += 1u)
    {
        const double off = (value[key] - defaults[key]) * s_rounds[key];
        if ((off >= 0.5) || (off <= -0.5))
        {
            mesh_key_put(args->out, type, key);
            // the transform of a region is far inside the range of a float
            edit_number_put(args->out, (float)value[key], s_rounds[key]);
        }
    }
}

int reddo2d_edit_mesh_transformed(const Reddo2dEditCfg *args)
{
    const float *const own = args->transform_read;
    // a float widens to a double with no loss
    const double value[EDIT_MESH_VALUES] = {0.0, 0.0, (double)own[0], (double)own[1], (double)own[2]};
    if (!mesh_words_put(args, 0u, REDDO2D_ATTACHMENT_MESH, MESH_CUT_TRANSFORM))
    {
        return 0;
    }
    mesh_transform_put(args, REDDO2D_ATTACHMENT_MESH, value, 2u);
    return mmgr_line_ok(args->out) ? 1 : 0;
}

// The statement of the region of the mesh at the byte `at` onto `out`. A region with no size takes that of its image,
// and so the size of the image stays out
static void mesh_region_put(const Reddo2dEditCfg *args, unsigned int at, const double *value)
{
    // a float widens to a double with no loss
    const double image[2] = {(double)args->image_width, (double)args->image_height};
    const unsigned int cut = MESH_CUT_HULL | (mesh_size_given(args, image) ? MESH_CUT_SIZE : 0u);
    // the read took each statement of the text, and so its words split
    (void)mesh_words_put(args, at, REDDO2D_ATTACHMENT_REGION, cut);
    mesh_transform_put(args, REDDO2D_ATTACHMENT_REGION, value, 0u);
    mmgr_line_ch(args->out, '\n');
}

// the word `word` onto a new line of `out` where the number `at` of a list is the first of its line
static void mesh_word_put(VerbaLinea *out, const char *word, unsigned int at)
{
    if ((at % MESH_LINE_NUMBERS) == 0u)
    {
        mmgr_line_ch(out, '\n');
        mmgr_line_put(out, word);
    }
}

// the `count` places of vertices at `places` as the list `word` onto `out`
static void mesh_places_put(VerbaLinea *out, const char *word, const unsigned int *places, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mesh_word_put(out, word, at);
        mmgr_line_ch(out, ' ');
        mmgr_line_decimal(out, places[at], 1u);
    }
}

void edit_mesh_triangles_put(VerbaLinea *out, const Reddo2dEditMesh *mesh)
{
    mesh_places_put(out, skeleton_list_word(REDDO2D_ATTACHMENT_MESH, SKELETON_LIST_TRIANGLES), mesh->triangle,
                    3u * mesh->triangles);
}

// the statement and the body of the mesh `mesh_read` onto `out`, for the statement at the byte `at`
static void mesh_block_put(const Reddo2dEditCfg *args, unsigned int at)
{
    const Reddo2dEditMesh *const mesh = args->mesh_read;
    VerbaLinea *const out = args->out;
    // a float widens to a double with no loss
    const double size[2] = {(double)mesh->width, (double)mesh->height};
    edit_mesh_statement_put(args, at, size);
    mesh_key_put(out, REDDO2D_ATTACHMENT_MESH, REDDO2D_ATTACHMENT_HULL);
    mmgr_line_ch(out, ' ');
    mmgr_line_decimal(out, mesh->hull, 1u);
    for (unsigned int number = 0u; number < (2u * mesh->set.vertices); number += 1u)
    {
        mesh_word_put(out, skeleton_list_word(REDDO2D_ATTACHMENT_MESH, SKELETON_LIST_UVS), number);
        edit_number_put(out, mesh->uv[number], MESH_UV);
    }
    edit_mesh_triangles_put(out, mesh);
    mesh_places_put(out, skeleton_list_word(REDDO2D_ATTACHMENT_MESH, SKELETON_LIST_EDGES), mesh->edge,
                    2u * mesh->edges);
    Reddo2dEditCfg vertices = *args;
    vertices.vertices_read = &mesh->set;
    edit_vertices_put(&vertices, "", 0u);
    mmgr_line_ch(out, '\n');
    skeleton_end_put(out);
}

// the mesh, or the region of the transform at `context` where it is not EMBED_NULL, onto `out` for the statement at the
// byte `at`
static void mesh_run_block(const Reddo2dEditCfg *args, const void *context, unsigned int at)
{
    if (context != EMBED_NULL)
    {
        mesh_region_put(args, at, (const double *)context);
        return;
    }
    mesh_block_put(args, at);
}

int edit_mesh_run_put(const Reddo2dEditCfg *args, const double *value)
{
    const Reddo2dEditMesh *const mesh = args->mesh_read;
    const Reddo2dEditMesh *const from = args->mesh_from_read;
    const int follows = (value == EMBED_NULL) && (mesh->renewed == 0u);
    const EditKeysRun run = {.from = follows ? &from->set : EMBED_NULL,
                             .to = follows ? &mesh->set : EMBED_NULL,
                             .sources = follows ? mesh->source : EMBED_NULL,
                             .block = mesh_run_block,
                             .context = value};
    return edit_keys_run_put(args, &run);
}

int reddo2d_edit_mesh_written(const Reddo2dEditCfg *args)
{
    return edit_mesh_run_put(args, EMBED_NULL);
}
