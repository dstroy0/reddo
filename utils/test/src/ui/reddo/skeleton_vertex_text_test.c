// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_vertex_text_test.c: the check of the writes of the block of an attachment, with no editor
#include "../../../../../includes/reddo/reddo2d/edit_mesh.h"
#include "../../../../../includes/reddo/reddo2d/pose.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_vertex_text.h"
#include "../../check/check.h"
#include "platform/platform.h"
#include "skeleton_lines_check.h"

#include "cellularum_laboro/cellularum_laboro.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the lines from 1 of the statements of the mesh and of the linked mesh in the text
#define MESH_LINE 6u
#define LINKED_LINE 11u

static const char s_text[] = "skeleton o\nfps 10\nbone root\nslot root.cloth attachment sheet\nskin default\n"
                             "attachment root.cloth.sheet mesh hull 3\n"
                             "uvs 0 0 1 0 0 1 0.25 0.25\ntriangles 0 1 3 1 2 3 2 0 3\nvertices 0 0 8 0 0 8 2 2\nend\n"
                             "attachment root.cloth.copy linkedmesh parent sheet\nend\n";

static ReddoSkeletonVertexWrite s_write;
static Reddo2dEditVertices s_taken;
static Reddo2dEditVertices s_made;
static unsigned int s_sources[REDDO2D_EDIT_VERTICES];
// the answer of the last use
static int s_answer;

// the use `use` of a read of the text at the line `line`, with the number `at`
static ReddoSkeletonVertexRead used(void (*use)(const Reddo2dSkeleton *skeleton, void *context), unsigned int line,
                                    unsigned int at)
{
    ReddoSkeletonVertexRead read = {.use = use, .line = line, .at = at, .run = {.owner = g_view_owner}};
    s_write.made = 0;
    s_answer = 0;
    read.run.key = s_text;
    read.run.lines = text_lines;
    (void)EMBED_CALL(reddo_skeleton_run.read, ReddoSkeletonRunCfg, .text = s_text, .length = EMBED_SIZEOF(s_text) - 1u,
                     .use = reddo_skeleton_vertex_text_read, .context = &read, .owner = g_view_owner);
    return read;
}

// 1 where the `bytes` bytes at `text` have `said` in them
static int holds(const char *text, embed_word bytes, const char *said)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = said, .cap = 1024u);
    return EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = text, .cap = bytes, .other = said, .other_len = length) !=
           EMBED_NULL;
}

// 1 where the write replaces the lines from `first` to `last` from 0, and has `said` in it
static int writes(unsigned long long first, unsigned long long last, const char *said)
{
    return s_write.made && s_write.differs && (s_write.first == first) && (s_write.last == last) &&
           holds(s_write.put, (embed_word)s_write.length, said);
}

static void stated(const Reddo2dSkeleton *skeleton, void *context)
{
    const ReddoSkeletonVertexRead *const read = (const ReddoSkeletonVertexRead *)context;
    s_answer = EMBED_CALL(reddo_skeleton_vertex_text.stated, ReddoSkeletonVertexTextCfg, .read = read,
                          .skeleton_read = skeleton, .change = read->at, .write_out = &s_write);
}

// the vertices of the mesh taken, and a copy of them with the first one moved 1 across
static int vertices_moved(const Reddo2dSkeleton *skeleton, Reddo2dPose *pose)
{
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = pose, .skin = REDDO2D_NONE,
               .every_bone = 1);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = pose);
    const int taken = EMBED_CALL(reddo2d_edit.vertices_taken, Reddo2dEditCfg, .pose_read = pose, .slot = 0u,
                                 .vertices_out = &s_taken);
    s_made = s_taken;
    s_made.number[0] += 1.0f;
    for (unsigned int at = 0u; at < s_taken.vertices; at += 1u)
    {
        s_sources[at] = at;
    }
    return taken;
}

// The block of the mesh put with a moved vertex, and with a transform where the number of the read is 1
static void put(const Reddo2dSkeleton *skeleton, void *context)
{
    static const float s_transform[3] = {30.0f, 2.0f, 1.0f};
    const ReddoSkeletonVertexRead *const read = (const ReddoSkeletonVertexRead *)context;
    Reddo2dPose *const pose = g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(Reddo2dPose), g_view_owner);
    const Reddo2dEditCfg values = {.transform_read = s_transform};
    if ((pose != EMBED_NULL) && vertices_moved(skeleton, pose))
    {
        s_answer = EMBED_CALL(reddo_skeleton_vertex_text.put, ReddoSkeletonVertexTextCfg, .read = read,
                              .skeleton_read = skeleton, .vertices_read = &s_made, .line = read->line,
                              .head = (read->at == 1u) ? reddo2d_edit_mesh.transformed : EMBED_NULL,
                              .values_read = &values, .write_out = &s_write);
    }
    if (pose != EMBED_NULL)
    {
        g_platform_guard->buf_release(pose, g_view_owner);
    }
}

// the moved vertices carried onto the run of the read, or the vertices as they are where the number of the read is 1
static void carried(const Reddo2dSkeleton *skeleton, void *context)
{
    ReddoSkeletonVertexRead *const read = (ReddoSkeletonVertexRead *)context;
    Reddo2dPose *const pose = g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(Reddo2dPose), g_view_owner);
    if (pose == EMBED_NULL)
    {
        return;
    }
    if (vertices_moved(skeleton, pose))
    {
        const Reddo2dEditCfg change = {.skeleton_read = skeleton,
                                       .pose_read = pose,
                                       .attachment = s_taken.attachment,
                                       .vertices_from_read = &s_taken,
                                       .vertices_read = (read->at == 1u) ? &s_taken : &s_made,
                                       .sources_read = s_sources};
        EMBED_CALL(reddo_skeleton_vertex_text.carried, ReddoSkeletonVertexTextCfg, .read_out = read,
                   .values_read = &change);
        s_answer = read->run.cell != EMBED_NULL;
    }
    // a run that stands after the pose in the pool goes back first
    if ((read->run.cell != EMBED_NULL) && (read->run.line != 0u))
    {
        check_that(holds(read->run.cell, read->run.bytes, "1 0"), "the run has the moved vertex");
    }
    EMBED_CALL(reddo_skeleton_run.ended, ReddoSkeletonRunCfg, .run = &read->run);
    if (read->run.cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(read->run.cell, g_view_owner);
        read->run.cell = EMBED_NULL;
    }
    g_platform_guard->buf_release(pose, g_view_owner);
}

static void statements_checked(void)
{
    (void)used(stated, MESH_LINE, REDDO_SKELETON_MESH_WIRES);
    check_that(s_answer && writes(5ULL, 5ULL, "wireframe true"), "Wireframe turns on in the statement of the mesh");
    (void)used(stated, LINKED_LINE, REDDO_SKELETON_MESH_INHERITS);
    check_that(s_answer && writes(10ULL, 10ULL, "timelines "), "Inherit timelines turns in that of a linked mesh");
    (void)used(stated, MESH_LINE, REDDO_SKELETON_MESH_INHERITS);
    check_that(!s_answer && !s_write.made, "a mesh takes no Inherit timelines");
    (void)used(stated, LINKED_LINE, REDDO_SKELETON_MESH_WIRES);
    check_that(!s_answer && !s_write.made, "a linked mesh takes no Wireframe");
    (void)used(stated, 3u, REDDO_SKELETON_MESH_WIRES);
    check_that(!s_answer && !s_write.made, "a bone takes no change of a mesh");
}

static void blocks_checked(void)
{
    (void)used(put, MESH_LINE, 0u);
    check_that(s_answer && writes(5ULL, 9ULL, "1 0"), "the block of the mesh takes its new vertices");
    (void)used(put, MESH_LINE, 1u);
    check_that(s_answer && writes(5ULL, 9ULL, "rotation 30") && holds(s_write.put, (embed_word)s_write.length, "1 0"),
               "a head goes onto the first line of the block");
    ReddoSkeletonVertexRead read = used(carried, MESH_LINE, 0u);
    check_that(s_answer && (read.run.line == MESH_LINE), "a change with its keys goes onto the run of the read");
    read = used(carried, MESH_LINE, 1u);
    check_that(s_answer && (read.run.line == 0u), "the same vertices change nothing");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    statements_checked();
    blocks_checked();
    return check_ended();
}
