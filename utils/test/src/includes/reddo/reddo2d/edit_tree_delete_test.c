// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// edit_tree_delete_test.c: the check of Delete of the nodes of the tree. One skeleton has each thing that can name
// another one. Each case deletes some nodes and puts the change into the text. The new text must read, and it must have
// nothing left that names what went
#include "../../../../../../includes/reddo/reddo2d/edit_tree.h"
#include "../../../../../../includes/reddo/reddo2d/statement.h"
#include "../../../check/check.h"
#include "edit_tree_pieces_check.h"
#include "platform/platform.h"

// the cell of the tables of the check, at the alignment of a double, and the bytes of a text
#define CHECK_CELL_DOUBLES (1u << 16u)
#define CHECK_TEXT 8192u
static double s_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dPose s_pose;
static char s_text[CHECK_TEXT];
static unsigned int s_length;
static Reddo2dEditTreeGone s_gone;
// the active skin of the deletes
static unsigned int s_current = REDDO2D_NONE;

// The hand stands under the arm. The reach and the follow go to the hand, and the spin has it as its one bone. The hold
// has the arm and the hand. The sheet has weights on the arm and the hand, and the copy is a linked mesh of it
static const char s_whole[] = "skeleton t\n"
                              "bone root\n"
                              "bone root.arm x 10 length 10\n"
                              "bone root.arm.hand x 10 length 10\n"
                              "bone root.goal x 30\n"
                              "slot root.body attachment sheet\n"
                              "slot root.arm.hand.glove attachment glove\n"
                              "slot root.hat attachment hat\n"
                              "slot root.rail attachment rail\n"
                              "ik reach bones root.arm root.arm.hand target root.goal\n"
                              "transform follow bones root.goal target root.arm.hand mixX 0\n"
                              "physics spin bone root.arm.hand\n"
                              "transform hold bones root.arm root.arm.hand target root.goal mixX 0\n"
                              "path slide bones root.goal target root.rail\n"
                              "event step\n"
                              "event shout\n"
                              "skin default\n"
                              "attachment root.body.sheet mesh hull 4 width 20 height 4\n"
                              "uvs 0 0 1 0 1 1 0 1\n"
                              "triangles 0 1 2 0 2 3\n"
                              "vertices 1 root.arm -10 0 1 1 root.arm.hand 0 0 1\n"
                              "vertices 1 root.arm.hand 0 4 1 2 root.arm -10 4 0.5 root.arm.hand -20 4 0.5\n"
                              "end\n"
                              "attachment root.body.cut clipping end root.hat\n"
                              "vertices 0 0 4 0 4 4\n"
                              "end\n"
                              "attachment root.rail.rail path\n"
                              "vertices -1 0 0 0 1 0 9 0 10 0 11 0\n"
                              "end\n"
                              "end\n"
                              "skin red bones root.arm.hand root.goal ik reach\n"
                              "attachment root.hat.hat point\n"
                              "attachment root.body.copy linkedmesh parent sheet\n"
                              "end\n"
                              "skin blue ik reach\n"
                              "attachment root.arm.hand.glove.glove point\n"
                              "end\n"
                              "animation walk start 1\n"
                              "time 0\n"
                              "root.body.deform(sheet)\n"
                              "vertices 0 1 0 1 0 1 0 1 0 1\n"
                              "root.rail.draworder(-3)\n"
                              "draworder root.hat root.rail root.body\n"
                              "event step\n"
                              "time 0.5\n"
                              "root.arm.hand.rotate(deg 20)\n"
                              "root.arm.rotate(deg 10)\n"
                              "time 1\n"
                              "root.arm.hand.rotate(deg 0)\n"
                              "root.hat.attachment(hat)\n"
                              "end\n"
                              "animation run\n"
                              "time 0\n"
                              "event shout\n"
                              "reach.mix(1 0 true false false)\n"
                              "end\n";

// the text of the check read and posed: 1 where it reads
static int taken(void)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    if ((EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = s_text, .length = s_length,
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return 0;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &s_skeleton);
    if (EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = s_text, .length = s_length,
                   .skeleton = &s_skeleton, .owner = g_view_owner, .line_out = &line) != REDDO2D_READ)
    {
        return 0;
    }
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &s_skeleton, .pose = &s_pose, .skin = 0u);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
    return 1;
}

static unsigned int length_of(const char *text)
{
    // a text of the check is under CHECK_TEXT
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

static int begun(const char *text)
{
    s_length = length_of(text);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_text, .src = text, .bytes = (embed_word)s_length + 1u);
    return taken();
}

// the byte of the line `line` of the text of the check from 1, or its length for 0
static unsigned int line_byte(unsigned int line)
{
    unsigned int at = 0u;
    for (unsigned int passed = 1u; (line != 0u) && (passed < line) && (at < s_length); passed += 1u)
    {
        at = statement_line(s_text, s_length, at).next;
    }
    return (line != 0u) ? at : s_length;
}

// the place of the thing `name` of the table of names, REDDO2D_NONE for none
static unsigned int named(const char *name)
{
    return EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = &s_skeleton, .name = name);
}

// the place of the attachment `name` as a node of the kind `kind`, REDDO2D_NONE for none
static unsigned int attached(const char *name, unsigned int kind)
{
    unsigned int found = REDDO2D_NONE;
    for (unsigned int at = 0u; at < s_skeleton.count.attachments; at += 1u)
    {
        const int same = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_skeleton.attachments[at].name, .other = name,
                                    .cap = REDDO2D_CHAIN_BYTES) != EMBED_FALSE;
        found = same ? REDDO2D_SKELETON_PLACE(kind, at) : found;
    }
    return found;
}

// The `count` nodes at `nodes` deleted from the text of the check: 1 where the change goes and the new text reads
static int deleted(const unsigned int *nodes, unsigned int count, unsigned int options)
{
    static char s_change[CHECK_TEXT];
    static char s_made[CHECK_TEXT];
    unsigned int places[2] = {0u, 0u};
    VerbaLinea out = mmgr_line_over(s_change, EMBED_SIZEOF(s_change));
    PlatformArray *const pieces = pieces_begun();
    if (!EMBED_CALL(reddo2d_edit_tree.deleted, Reddo2dEditTreeCfg, .skeleton_read = &s_skeleton, .pose_read = &s_pose,
                    .text = s_text, .length = s_length, .nodes_read = nodes, .nodes = count, .options = options,
                    .skin = s_current, .out = &out, .places_out = places, .pieces_out = pieces, .gone_out = &s_gone,
                    .owner = g_view_owner))
    {
        return 0;
    }
    const unsigned int to = line_byte(places[1]);
    VerbaLinea all = mmgr_line_over(s_made, EMBED_SIZEOF(s_made));
    (void)mmgr_line_put_n(&all, s_text, line_byte(places[0]));
    (void)mmgr_line_put_n(&all, s_change, out.at);
    (void)mmgr_line_put_n(&all, s_text + to, (embed_word)s_length - to);
    (void)mmgr_line_finish(&all);
    check_that(pieces_give(pieces, s_text, s_length, s_change, s_made),
               "the pieces of the run alone give the same text");
    check_that(pieces_follow(pieces, s_text, s_length, s_change, s_made, REDDO2D_PIECES_GO),
               "the pieces put into the skeleton give that of the new text");
    // the same delete from the lines that it asks for
    static char s_asked[CHECK_TEXT];
    static PlatformArray s_own;
    unsigned int given = 0u;
    const PiecesLines lines = {.text = s_text, .length = s_length, .given = &given};
    VerbaLinea own;
    pieces_out_begun(&own, s_asked, EMBED_SIZEOF(s_asked));
    platform_array_begun(&s_own, EMBED_SIZEOF(Reddo2dSkeletonPiece), platform_owner_place(g_view_owner),
                         PLATFORM_TIER_MOVABLE);
    check_that(EMBED_CALL(reddo2d_edit_tree.deleted, Reddo2dEditTreeCfg, .skeleton_read = &s_skeleton,
                          .pose_read = &s_pose, .lines = pieces_line_read, .context = &lines, .nodes_read = nodes,
                          .nodes = count, .options = options, .skin = s_current, .out = &own, .places_out = places,
                          .pieces_out = &s_own, .gone_out = &s_gone, .owner = g_view_owner) &&
                   pieces_same(pieces, s_change, &s_own, s_asked),
               "the delete from the lines that it asks for has the same pieces");
    platform_array_ended(&s_own);
    return begun(s_made);
}

// 1 where the text of the check holds the terminated `part`
static int said(const char *part)
{
    return EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = s_text, .cap = s_length, .other = part,
                      .other_len = length_of(part)) != EMBED_NULL;
}

static void bone_checked(void)
{
    const int ready = begun(s_whole);
    const unsigned int hand = named("root.arm.hand");
    check_that(ready && deleted(&hand, 1u, 0u) && !said("hand"), "nothing names a bone after its delete");
    check_that((s_gone.constraints == 2u) && !said("follow") && !said("spin") &&
                   said("ik reach bones root.arm target root.goal\n") &&
                   said("transform hold bones root.arm target root.goal mixX 0\n"),
               "a constraint goes with its target or its last bone, and another one loses the bone");
    check_that(said("skin red bones root.goal ik reach\n"), "a skin loses the bone from its list");
    check_that(said("triangles 0 1 2 0 2 3\n") && said("vertices 1 root.arm -10 0 1\n") &&
                   said("vertices 1 root.arm 10 0 1\n") && said("vertices 1 root.arm 10 4 1\n") &&
                   said("vertices 1 root.arm -10 4 1\n"),
               "the weights of the bone go to the other bone, and no vertex moves");
    check_that(said("time 0.5\nroot.arm.rotate(deg 10)\ntime 1\nroot.hat.attachment(hat)\n"),
               "the keys of the bone go, and those of the other bones stay");
    check_that(said("root.rail.draworder(-2)\n"), "a key of the draw order keeps the order of the other slots");
    check_that(said("skin blue ik reach\nend\n"), "a skin stays with no attachment");
}

static void slot_checked(void)
{
    (void)begun(s_whole);
    const unsigned int rail = named("root.rail");
    check_that(deleted(&rail, 1u, 0u) && !said("rail") && !said("slide") && (s_gone.constraints == 1u) &&
                   said("root.body.draworder(0)\n"),
               "a path constraint goes with the slot of its target, and the key of the draw order stays");
    check_that(said("draworder root.hat root.body\n"),
               "a key of a folder loses the slot, and the others keep their order");
    const unsigned int both[2] = {named("root.hat"), named("root.arm.hand")};
    check_that(deleted(both, 2u, 0u) && !said("hat") && said("attachment root.body.cut clipping\nvertices"),
               "a clip loses its end with the slot, and the keys of the slot go");
    check_that(said("animation walk\n") && !said("time 1\n"),
               "a time with no key goes, and so does a start past the last key");
}

static void attachment_checked(void)
{
    (void)begun(s_whole);
    const unsigned int sheet = attached("sheet", REDDO2D_NODE_ATTACHMENT);
    check_that(deleted(&sheet, 1u, 0u) && !said("sheet") && !said("deform") && (s_gone.linked_meshes == 1u) &&
                   said("slot root.body\n") && said("placeholder root.body.copy\nskin red"),
               "a linked mesh goes with its source mesh, and its name stays as a placeholder");
    (void)begun(s_whole);
    const unsigned int hat = attached("hat", REDDO2D_NODE_PLACEHOLDER);
    check_that(deleted(&hat, 1u, 0u) && !said("placeholder") && !said("root.hat.") && said("slot root.hat\n") &&
                   (s_gone.attachment_keys == 1u),
               "a placeholder goes with its attachment in each skin and with the keys that show it");
}

// Keep current attachment: the attachment of the active skin stays, and those of the other skins go
static void kept_checked(void)
{
    static const char s_skins[] = "skeleton t\nbone root\nslot root.hat attachment hat\nplaceholder root.hat.brim\n"
                                  "skin default\nend\nskin red\nattachment root.hat.hat point\nend\n"
                                  "skin blue\nattachment root.hat.hat point\nattachment root.hat.brim point\nend\n"
                                  "animation walk\ntime 0\nroot.hat.attachment(hat)\nend\n";
    const int ready = begun(s_skins);
    const unsigned int hat = attached("hat", REDDO2D_NODE_PLACEHOLDER);
    s_current = REDDO2D_SKELETON_INDEX(named("red"));
    check_that(ready && deleted(&hat, 1u, REDDO2D_DELETE_KEEP) &&
                   said("skin red\nattachment root.hat.hat point\nend\n") &&
                   said("skin blue\nattachment root.hat.brim point\nend\n") && said("root.hat.attachment(hat)\n") &&
                   said("slot root.hat attachment hat\n"),
               "the attachment of the active skin stays with its keys, and that of the other skin goes");
    (void)begun(s_skins);
    check_that(deleted(&hat, 1u, 0u) && !said("root.hat.hat") && !said("attachment(hat)"),
               "without the option, each attachment of the placeholder goes");
    s_current = REDDO2D_NONE;
}

// A list of a skin that loses its last name goes with its key, and the key `export` after it stays
static void listed_checked(void)
{
    const int ready = begun("skeleton t\nbone root\nbone root.goal x 5\nbone root.export x 7\n"
                            "skin default\nend\nskin red bones root.goal export false\nend\n");
    const unsigned int goal = named("root.goal");
    check_that(ready && deleted(&goal, 1u, 0u) && said("skin red export false\n"),
               "a skin keeps its key after a list that goes");
}

static void others_checked(void)
{
    (void)begun(s_whole);
    const unsigned int red = named("red");
    check_that(deleted(&red, 1u, 0u) && !said("red") && said("placeholder root.hat.hat\n") &&
                   said("placeholder root.body.copy\n") && said("root.hat.attachment(hat)\n"),
               "a skin goes, and its names stay as placeholders");
    (void)begun(s_whole);
    check_that(deleted(&red, 1u, REDDO2D_DELETE_PLACEHOLDERS) && !said("placeholder") && !said("hat.attachment") &&
                   (s_gone.attachment_keys == 1u),
               "a skin goes with its placeholders, and the keys that show them go");
    (void)begun(s_whole);
    const unsigned int kinds[3] = {named("reach"), named("step"), named("run")};
    check_that(deleted(kinds, 3u, 0u) && !said("reach") && !said("step") && !said("run") && !said("shout.") &&
                   said("event shout\n") && said("skin red bones root.arm.hand root.goal\n") && said("skin blue\n"),
               "nodes of different kinds go at once, and a list with no name goes with its key");
    (void)begun(s_whole);
    const unsigned int first = named("default");
    const unsigned int root = named("root");
    check_that(!deleted(&first, 1u, 0u) && !deleted(&first, 0u, 0u), "the skin default and no node are refusals");
    check_that(deleted(&root, 1u, 0u) && !said("root") && !said("reach") && (s_skeleton.count.bones == 0u),
               "the root takes each bone, slot and constraint with it");
}

// Two sliders on one bone. Their animation deforms a mesh, and a linked mesh of it in another slot. Another animation
// has keys of the mix of each slider
static const char s_slid[] = "skeleton t\n"
                             "bone root\n"
                             "bone root.arm x 10\n"
                             "bone root.knob x 30\n"
                             "slot root.arm.body attachment sheet\n"
                             "slot root.other attachment copy\n"
                             "slider dial animation bend bone root.knob property x to 0 scale 0.1\n"
                             "slider turn animation bend bone root.knob property rotate to 0 scale 0.1\n"
                             "skin default\n"
                             "attachment root.arm.body.sheet mesh hull 3 width 20 height 4\n"
                             "uvs 0 0 1 0 1 1\ntriangles 0 1 2\nvertices 0 0 20 0 20 4\nend\n"
                             "attachment root.other.copy linkedmesh parent sheet slot root.arm.body\n"
                             "end\n"
                             "animation bend\ntime 0\nroot.arm.body.deform(sheet)\nvertices 0 1 0 1 0 1\n"
                             "time 1\nroot.arm.body.deform(sheet)\nend\n"
                             "animation go\ntime 0\ndial.mix(0.5)\nturn.mix(0.25)\ntime 1\ndial.mix(1)\nend\n";

static void slid_checked(void)
{
    const int ready = begun(s_slid);
    const unsigned int body = named("root.arm.body");
    check_that(ready && deleted(&body, 1u, 0u) && !said("sheet") && !said("linkedmesh") && said("dial.mix(0.5)\n") &&
                   said("turn.mix(0.25)\n") && said("slider dial animation bend"),
               "a slot goes with the linked mesh of another slot, and the sliders keep their keys");
    (void)begun(s_slid);
    const unsigned int arm = named("root.arm");
    check_that(deleted(&arm, 1u, 0u) && !said("root.arm") && !said("linkedmesh") && said("dial.mix(1)\n"),
               "a bone goes with its slot and the linked mesh of another slot");
    (void)begun(s_slid);
    const unsigned int knob = named("root.knob");
    check_that(deleted(&knob, 1u, 0u) && !said("knob") && said("root.arm.body.deform(sheet)\n"),
               "the bone of two sliders goes, and the text still reads");
    (void)begun(s_slid);
    const unsigned int bend = named("bend");
    check_that(deleted(&bend, 1u, 0u) && !said("bend") && !said("dial") && !said("turn") && (s_gone.constraints == 2u),
               "the sliders go with the animation that they apply, and so do their keys");
}

// A delete of a bone with one key of a long animation. The keys around that key come in, and no other line of the
// animation does
static void long_checked(void)
{
    static Reddo2dPose s_still;
    Reddo2dSkeleton skeleton;
    unsigned int given = 0u;
    PiecesLines lines;
    const int ready = pieces_long_read(&skeleton, &lines, &given);
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &skeleton, .pose = &s_still, .skin = REDDO2D_NONE);
    const unsigned int node = REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_BONE, 2u);
    unsigned int places[2] = {0u, 0u};
    char change[256];
    VerbaLinea out;
    pieces_out_begun(&out, change, EMBED_SIZEOF(change));
    PlatformArray *const pieces = pieces_begun();
    check_that(ready &&
                   EMBED_CALL(reddo2d_edit_tree.deleted, Reddo2dEditTreeCfg, .skeleton_read = &skeleton,
                              .pose_read = &s_still, .lines = pieces_line_read, .context = &lines, .nodes_read = &node,
                              .nodes = 1u, .out = &out, .places_out = places, .pieces_out = pieces, .gone_out = &s_gone,
                              .owner = g_view_owner) &&
                   (pieces->count == 3ULL) && (out.at == 0u) && (given <= 6u),
               "a delete of one key of a long animation takes the lines around it alone");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    bone_checked();
    slot_checked();
    attachment_checked();
    kept_checked();
    listed_checked();
    others_checked();
    slid_checked();
    long_checked();
    check_that((s_pieces_put != 0u) && (s_pieces_left == 0u), "no delete needs a read of the whole text");
    return check_ended();
}
