// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_session_test.c: the check of the open sprites, their history, their ranges and the play of their frames
// (studio.c)
#include "studio_draws.h"

static int opened(const char *path, const char *name)
{
    return studio_opened(&s_studio, pixel_sprite_plain(2u, 1u, PIXEL_RGB, 1u), path, name);
}

static void documents_checked(void)
{
    begun(2u, 1u, STUDIO_PENCIL);
    const StudioDoc *doc = studio_doc(&s_studio);
    check_text(doc->name, pixel_length(doc->name), "check", "a sprite with no file has the name of the call");
    check_that(!studio_changed(doc), "and it is not changed");
    check_that(opened("folder/hero.rpx", "unused"), "a sprite of a file opens");
    doc = studio_doc(&s_studio);
    check_text(doc->name, pixel_length(doc->name), "hero.rpx", "and it has the name of its file");
    check_that((s_studio.docs == 2u) && (s_studio.active == 1u) && !studio_changed(doc), "the new sprite is active");
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    check_that(studio_changed(doc), "a stroke changes it");
    (void)studio_walked(&s_studio, -1);
    check_that(!studio_changed(doc), "and an undo takes the change back");
    s_studio.active = 0u;
    studio_closed(&s_studio, 9u);
    check_that(s_studio.docs == 2u, "a place with no sprite closes none");
    studio_closed(&s_studio, 1u);
    check_that((s_studio.docs == 1u) && (s_studio.active == 0u), "a sprite after the active one closes");
    (void)opened("", "other");
    studio_closed(&s_studio, 0u);
    check_that((s_studio.docs == 1u) && (s_studio.active == 0u), "one before it closes too, and the active one stays");
    int more = 1;
    while (more && (s_studio.docs < STUDIO_DOCS))
    {
        more = opened("", "more");
    }
    check_that(more && !opened("", "past"), "the session has a most of open sprites");
    refusal_checked(STUDIO_SAY_DOCS, "and it says so");
    check_that(!studio_opened(&s_studio, EMBED_NULL, "", ""), "no sprite does not open");
    while (s_studio.docs != 0u)
    {
        studio_closed(&s_studio, s_studio.docs - 1u);
    }
    check_that((studio_edit(&s_studio, STUDIO_EDIT_OPEN) == EMBED_NULL) && !studio_walked(&s_studio, 1) &&
                   (studio_range(&s_studio).kind == STUDIO_RANGE_NONE),
               "a session with no sprite has nothing to edit");
    studio_dropped(&s_studio, 1u);
    studio_goto_state(&s_studio, 0u);
    studio_settled(&s_studio);
    s_studio.failed = 0u;
}

static void history_checked(void)
{
    begun(2u, 1u, STUDIO_PENCIL);
    check_that(!studio_walked(&s_studio, -1), "the first state has no undo");
    refusal_checked(STUDIO_SAY_UNDO_NONE, "and the session says so");
    check_that(!studio_walked(&s_studio, 1), "the last state has no redo");
    refusal_checked(STUDIO_SAY_REDO_NONE, "and the session says so");
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    check_that(studio_walked(&s_studio, -1) && (s_studio.said == STUDIO_SAY_UNDO) &&
                   (s_studio.said_edit == (STUDIO_EDIT_TOOL + STUDIO_PENCIL)),
               "an undo says what it takes back");
    check_that(studio_walked(&s_studio, 1) && (s_studio.said == STUDIO_SAY_REDO), "and a redo what it puts back");
    studio_goto_state(&s_studio, 9u);
    check_that(studio_doc(&s_studio)->at == 1u, "a state that is not there changes nothing");
    studio_doc(&s_studio)->saved = 1u;
    (void)studio_walked(&s_studio, -1);
    studio_dropped(&s_studio, 1u);
    check_that((studio_doc(&s_studio)->saved == PIXEL_NONE) && (studio_doc(&s_studio)->count == 1u),
               "a saved state that goes away leaves the sprite with none");
    // each state after the bound of the history takes the place of the first one
    int edits = 1;
    studio_doc(&s_studio)->saved = 0u;
    for (unsigned int at = 0u; edits && (at < (STUDIO_STATES + 8u)); at += 1u)
    {
        edits = studio_edit(&s_studio, STUDIO_EDIT_OPEN) != EMBED_NULL;
    }
    const StudioDoc *const doc = studio_doc(&s_studio);
    check_that(edits && (doc->count <= STUDIO_STATES) && (doc->at == (doc->count - 1u)),
               "a long history keeps its last states");
    check_that((doc->saved == PIXEL_NONE) && studio_changed(doc), "and a saved state before them is gone");
}

// the stroke on a cel that reaches past the sides of the sprite
static void canvas_checked(void)
{
    begun(3u, 2u, STUDIO_PENCIL);
    PixelSprite *const sprite = studio_sprite(&s_studio);
    PixelImage *const image = pixel_image_made(5u, 1u, RED);
    pixel_cel_put(sprite, 0u, 0u, image, -1, 0);
    dragged(BUTTON_BACK, 1, 1, 1, 1, 0u);
    const PixelCel cel = pixel_cel(studio_sprite(&s_studio), 0u, 0u);
    check_that((cel.x == -1) && (cel.image->width == 5u) && (cel.image->height == 2u) &&
                   (pixel_image_at(cel.image, 0, 0, 0u) == RED) && (pixel_image_at(cel.image, 4, 0, 0u) == RED),
               "the pixels of a cel past the sides stay in it");
    rows_checked("rrr\n.b.\n", "and the stroke is there too");
    s_studio.tool = STUDIO_ERASER;
    dragged(BUTTON_FORE, 0, 0, 2, 1, 0u);
    rows_checked("...\n...\n", "the eraser takes those inside alone");
    check_that(pixel_cel(studio_sprite(&s_studio), 0u, 0u).image != EMBED_NULL, "and the cel has the others");
    begun(2u, 1u, STUDIO_PENCIL);
    dragged(BUTTON_FORE, 0, 0, 0, 0, 0u);
    s_studio.tool = STUDIO_ERASER;
    dragged(BUTTON_FORE, 0, 0, 1, 0, 0u);
    check_that(pixel_cel(studio_sprite(&s_studio), 0u, 0u).image == EMBED_NULL,
               "a cel with no pixel left has no image");
}

static int range_is(unsigned int layer_from, unsigned int layer_to, unsigned int frame_from, unsigned int frame_to)
{
    const StudioRange range = studio_range(&s_studio);
    return (range.layer_from == layer_from) && (range.layer_to == layer_to) && (range.frame_from == frame_from) &&
           (range.frame_to == frame_to);
}

static void ranges_checked(void)
{
    begun(2u, 1u, STUDIO_PENCIL);
    PixelSprite *const sprite = studio_sprite(&s_studio);
    (void)pixel_layers_opened(sprite, 1u, 2u);
    (void)pixel_frames_opened(sprite, 1u, 3u);
    StudioDoc *const doc = studio_doc(&s_studio);
    doc->layer = 1u;
    doc->frame = 2u;
    check_that(range_is(1u, 1u, 2u, 2u), "with no range a command works on the active cel");
    doc->range = (StudioRange){STUDIO_RANGE_LAYERS, 1u, 2u, 0u, 0u};
    check_that(range_is(1u, 2u, 0u, 3u), "a range of layers has each frame");
    doc->range = (StudioRange){STUDIO_RANGE_FRAMES, 0u, 0u, 1u, 2u};
    check_that(range_is(0u, 2u, 1u, 2u), "a range of frames has each layer");
    doc->range = (StudioRange){STUDIO_RANGE_CELS, 1u, 2u, 1u, 3u};
    check_that(range_is(1u, 2u, 1u, 3u), "a range of cels is a box");
    pixel_frames_closed(sprite, 2u, 2u);
    studio_settled(&s_studio);
    check_that(range_is(1u, 2u, 1u, 1u) && (doc->frame == 1u), "a range ends at the last frame that is there");
    pixel_frames_closed(sprite, 1u, 1u);
    studio_settled(&s_studio);
    check_that((doc->range.kind == STUDIO_RANGE_NONE) && (doc->frame == 0u), "and one past it is no range");
    unsigned int from = 0u;
    unsigned int to = 0u;
    check_that(!studio_colors_ranged(&s_studio, &from, &to), "a palette begins with no selected color");
    s_studio.color_from = 2u;
    s_studio.color_to = 4u;
    check_that(studio_colors_ranged(&s_studio, &from, &to) && (from == 2u) && (to == 4u), "two places select colors");
    s_studio.color_to = PIXEL_COLORS;
    check_that(!studio_colors_ranged(&s_studio, &from, &to), "places past the palette select none");
    s_studio.color_from = PIXEL_NONE;
    s_studio.color_to = PIXEL_NONE;
}

// the frames that a play of `count` steps from `frame` shows, as the digits of a number
static unsigned int played(const PixelSprite *sprite, unsigned int frame, unsigned int tag, unsigned int count)
{
    int way = 0;
    unsigned int seen = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        frame = studio_frame_next(sprite, frame, tag, &way);
        seen = (seen * 10u) + frame;
    }
    return seen;
}

static void plays_checked(void)
{
    begun(1u, 1u, STUDIO_PENCIL);
    PixelSprite *const sprite = studio_sprite(&s_studio);
    (void)pixel_frames_opened(sprite, 1u, 5u);
    check_that(studio_tag_at(sprite, 2u) == PIXEL_NONE, "a sprite with no tag has none at a frame");
    (void)pixel_tag_added(sprite, 0u, &(PixelTag){.from = 1u, .to = 4u, .direction = PIXEL_REVERSE});
    (void)pixel_tag_added(sprite, 1u, &(PixelTag){.from = 2u, .to = 4u, .direction = PIXEL_PING_PONG_REVERSE});
    (void)pixel_tag_added(sprite, 2u, &(PixelTag){.from = 3u, .to = 3u, .direction = PIXEL_FORWARD});
    (void)pixel_tag_added(sprite, 3u, &(PixelTag){.from = 1u, .to = 2u, .direction = PIXEL_FORWARD});
    check_that((studio_tag_at(sprite, 3u) == 2u) && (studio_tag_at(sprite, 4u) == 1u) &&
                   (studio_tag_at(sprite, 0u) == PIXEL_NONE),
               "the shortest tag at a frame is the one that holds it");
    check_that(played(sprite, 4u, PIXEL_NONE, 3u) == 501u, "the whole sprite goes round");
    check_that(played(sprite, 2u, 0u, 4u) == 1432u, "a reverse tag goes back and begins at its end again");
    check_that(played(sprite, 3u, 1u, 5u) == 23432u, "a ping-pong in reverse goes down first");
    check_that(played(sprite, 3u, 2u, 2u) == 33u, "a tag of one frame stays there");
    check_that(played(sprite, 2u, 3u, 3u) == 121u, "a tag that goes forward begins at its start again");
    check_that(played(sprite, 0u, 1u, 1u) == 4u, "a frame outside the tag goes to where the tag begins");
}

static void recents_checked(void)
{
    s_studio.recents = 0u;
    studio_recent_put(&s_studio, "a");
    studio_recent_put(&s_studio, "b");
    studio_recent_put(&s_studio, "c");
    check_that((s_studio.recents == 3u) && (s_studio.recent[0][0] == 'c') && (s_studio.recent[2][0] == 'a'),
               "the last path is the first of the recent ones");
    studio_recent_put(&s_studio, "a");
    check_that((s_studio.recents == 3u) && (s_studio.recent[0][0] == 'a') && (s_studio.recent[1][0] == 'c') &&
                   (s_studio.recent[2][0] == 'b'),
               "a path that comes again goes to the front");
    for (char letter = 'd'; letter <= 'z'; letter += 1)
    {
        const char path[2] = {letter, '\0'};
        studio_recent_put(&s_studio, path);
    }
    check_that((s_studio.recents == STUDIO_RECENT) && (s_studio.recent[0][0] == 'z') &&
                   (s_studio.recent[STUDIO_RECENT - 1u][0] == 'o'),
               "the oldest paths go away");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    draws_begun();
    documents_checked();
    history_checked();
    canvas_checked();
    ranges_checked();
    plays_checked();
    recents_checked();
    studio_ended(&s_studio);
    return check_ended();
}
