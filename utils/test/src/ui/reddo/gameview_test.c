// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// gameview_test.c: the game editor of a .game on a tree of its own, open as a view of the work over its text. Before
// the first step the editor shows no frame. The step reads the text, and a second step with no change reads nothing.
//
// After the step the frame of the room stands in the middle of the view, at the largest whole scale that fits. The
// red square of the hero stands at the middle of the frame, and the well stays round the frame. A change of the text
// begins the game again. A text that the read refuses shows its refusal with its path and its line, and no frame
#include "../../../../../includes/reddo/icon/reddo_icons.h"
#include "../../../../../ui/reddo/console.h"
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/game/game_hierarchy.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_project.h"
#include "../../../../../ui/reddo/reddo_text.h"
#include "../../../../../ui/reddo/view/consoleview.h"
#include "../../../../../ui/reddo/view/gameview.h"
#include "../../../../../ui/reddo/view/gameview_camera.h"
#include "../../../../../ui/reddo/view/projectview.h"
#include "../../../../../ui/reddo/view/viewpanels.h"
#include "../../check/check.h"
#include "game_pool_check.h"
#include "program/command_line/commands.h"
#include "window/block.h"
#include "window/icons.h"
#include "window/tree_rows.h"

// The editor of the check gives no text of reddo, and thus a text is a failure
void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

// The editor of the check refuses nothing of reddo, and thus a refusal is a failure. The answer is 1, as main.c gives
// it
int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static char s_root[PATH_MAX_LEN];

// the row of the name of the object of an instance, after the words and the keys of the instance
#define HERO_ROW (3u + REDDO2D_PLACEMENT_KEYS)

// A room of 32 by 24 under a white global light. The hero stands at its middle, a red square of eight units
static const char s_game[] = "game lit\n"
                             "view 32 24\n"
                             "atlas dot dot.skeleton\n"
                             "light sun global color ffffff intensity 1\n"
                             "object hero sprite_index dot.dot.move\n"
                             "instance hero 16 12\n";

// the skeleton of the hero: a red square of eight units round its root, and an animation that holds it still
static const char s_skeleton[] = "skeleton dot\n"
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
                                 "animation move\n"
                                 "time 0\n"
                                 "root.translate(px 0 0)\n"
                                 "end\n";

// The hero under a freeform light of four points, with a caster of three points of its own
static const char s_shaped[] = "game shaped\n"
                               "view 32 24\n"
                               "atlas dot dot.skeleton\n"
                               "light glow freeform color ffffff intensity 1\n"
                               "light_point glow -4 -4\n"
                               "light_point glow 4 -4\n"
                               "light_point glow 4 4\n"
                               "light_point glow -4 4\n"
                               "object hero sprite_index dot.dot.move light glow shadow_caster shape_editor\n"
                               "caster_point hero -2 -2\n"
                               "caster_point hero 2 -2\n"
                               "caster_point hero 0 2\n"
                               "instance hero 16 12\n";

// The hero with a turn of 90 degrees and a scale of 2 across. Its light is 3 pixels across from its place, and its
// caster has three points of its own
static const char s_turned[] = "game turned\n"
                               "view 32 24\n"
                               "atlas dot dot.skeleton\n"
                               "light glow spot color ffffff intensity 1 outer_radius 8\n"
                               "object hero sprite_index dot.dot.move light glow light_x 3 image_xscale 2 "
                               "image_angle 90 shadow_caster shape_editor\n"
                               "caster_point hero -4 -4\n"
                               "caster_point hero 4 -4\n"
                               "caster_point hero 4 4\n"
                               "instance hero 16 12 name \"left arm\"\n";

// a game with a statement that the grammar does not hold, at the line 3
static const char s_bad[] = "game bad\n"
                            "view 32 24\n"
                            "wobble 3\n";

// the file `relative` of the tree written with `text`
static void file_written(const char *relative, const char *text)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = relative, .joined = path);
    check_that(EMBED_CALL(query_path_bytes_size_internal.file_write, QueryPathBytesSizeCtx, .path = path, .bytes = text,
                          .size = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = 1ULL << 20u})),
               relative);
}

// the view of the file `relative` opened, its key into `key`. EMBED_NULL where the view does not open
static const char *view_opened(const char *relative, char *key)
{
    char why_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(why_text, EMBED_SIZEOF(why_text));
    const int opened =
        EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = s_root, .path = relative, .key_out = key, .err_msg = &why);
    check_that(opened, relative);
    return opened ? key : EMBED_NULL;
}

// the editor of the view `key` of the file `relative` stepped. 1 where the frame or the refusal changed
static int editor_stepped(const char *key, const char *relative)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = relative, .joined = path);
    return EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path);
}

// the icons of the rows of the Project

// the raster cleared and the view drawn over it
static void drawn(Raster *raster, const Work *work, const WindowFrame *frame, const Palette *palette)
{
    memor.set(&(MemoriaCfg){.dst = raster->pixels,
                            .val = 0,
                            .bytes = (unsigned long long)raster->width * raster->height * EMBED_SIZEOF(Color)});
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = work, .frame = frame, .raster = raster, .palette = palette);
}

// the pixel at x, y of the raster, both inside it
static Color pixel_at(const Raster *raster, int x, int y)
{
    // the places of the check are inside the raster, and so not negative
    return raster->pixels[((unsigned int)y * raster->width) + (unsigned int)x];
}

// the body of the panel `panel` of the game view
static Rect panel_body(const WindowFrame *frame, unsigned int panel)
{
    const WorkCfg work = {.frame = frame, .rect = frame->editor};
    ReddoViewPanels laid;
    EMBED_CALL(reddo_view_panels.laid, ReddoViewPanelsCfg, .work = &work, .laid_out = &laid,
               .shows = REDDO_GAMEVIEW_PANELS);
    return laid.body[panel];
}

// the room of the frame across: the Scene inside the pad
static int room_across(const WindowFrame *frame)
{
    return panel_body(frame, REDDO_PANEL_SCENE).width - (2 * REDDO_GAMEVIEW_PAD);
}

// the room of the frame down: the Scene inside the pad
static int room_down(const WindowFrame *frame)
{
    return panel_body(frame, REDDO_PANEL_SCENE).height - (2 * REDDO_GAMEVIEW_PAD);
}

// what the editor shows for the Scene of the view of `frame`
static void shown_read(const WindowFrame *frame, ReddoGameEditorShown *shown)
{
    const WorkCfg work = {.frame = frame, .rect = frame->editor};
    (void)gameview_laid(&work, shown);
}

// the left of the view of the game that `shown` lays on the frame of the Scene
static int frame_left(const WindowFrame *frame, const ReddoGameEditorShown *shown)
{
    return panel_body(frame, REDDO_PANEL_SCENE).x + shown->view.x;
}

// the top of the view of the game that `shown` lays on the frame of the Scene
static int frame_top(const WindowFrame *frame, const ReddoGameEditorShown *shown)
{
    return panel_body(frame, REDDO_PANEL_SCENE).y + shown->view.y;
}

// The view of the game at the largest whole scale that fits the Scene, in the middle of it. The hero's red square
// stands at the middle of the view, and the well stays at the corner of the Scene
static void frame_checked(Raster *raster, const Work *work, const WindowFrame *frame, const Palette *palette)
{
    drawn(raster, work, frame, palette);
    ReddoGameEditorShown shown;
    shown_read(frame, &shown);
    const Rect rect = panel_body(frame, REDDO_PANEL_SCENE);
    // the room of the check is far inside an unsigned int
    const unsigned int across = (unsigned int)room_across(frame) / 32u;
    const unsigned int down = (unsigned int)room_down(frame) / 24u;
    const unsigned int scale = (across < down) ? across : down;
    check_that((shown.framed != 0u) && (shown.refusal_length == 0u), "the game shows a frame and no refusal");
    // the sides of a frame are far inside an int
    const int wide = 32 * (int)scale;
    const int tall = 24 * (int)scale;
    check_that((shown.view.width == wide) && (shown.view.height == tall) && ((int)shown.width == rect.width) &&
                   ((int)shown.height == rect.height),
               "the view of the game comes at the largest whole scale that fits the Scene, which the frame covers");
    const int left = shown.view.x - (rect.width - wide - shown.view.x);
    const int top = shown.view.y - (rect.height - tall - shown.view.y);
    check_that((left >= -1) && (left <= 1) && (top >= -1) && (top <= 1), "the view of the game stands in the middle");
    const Color middle =
        pixel_at(raster, frame_left(frame, &shown) + (wide / 2) + 3, frame_top(frame, &shown) + (tall / 2) + 3);
    check_that((middle != palette->well) && (middle != 0u), "the hero's square stands at the middle of the frame");
    check_that(pixel_at(raster, rect.x + 2, rect.y + 2) == palette->well, "the well stays round the frame");
    const Color line = pixel_at(raster, frame_left(frame, &shown), frame_top(frame, &shown) + tall - 5);
    check_that(
        (line == palette->mark[1]) &&
            (pixel_at(raster, frame_left(frame, &shown) + 1, frame_top(frame, &shown) + tall - 5) == palette->well) &&
            (pixel_at(raster, frame_left(frame, &shown) - 1, frame_top(frame, &shown) + tall - 5) == palette->well),
        "a green outline shows the view of the game");
    const Rect tree = panel_body(frame, REDDO_PANEL_HIERARCHY);
    const int edge = tree.x + tree.width - 2;
    check_that((pixel_at(raster, edge, tree.y + 2) == palette->selection_idle) &&
                   (pixel_at(raster, edge, tree.y + TREE_ROW_HEIGHT + 2) == palette->surface),
               "the row of the room is lit in the Hierarchy, and the next row is not");
}

// The two outlines of a game whose window shows more than its view. The area on show has a solid green outline, and the
// Reference Resolution has a dotted one inside it. A Scene that cuts the dotted side leaves each dot at its place
static void outlines_checked(Raster *raster, const WindowFrame *frame, const Palette *palette)
{
    const Rect rect = panel_body(frame, REDDO_PANEL_SCENE);
    WorkCfg work = {.frame = frame, .rect = rect, .raster = raster, .palette = palette};
    const ReddoGameEditorShown shown = {
        .view = {60, 60, 40, 40}, .visible = {40, 60, 80, 40}, .room = {20, 20, 200, 200}};
    EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = raster, .rect = rect, .color = palette->well);
    EMBED_CALL(gameview_camera.draw, GameviewCameraCfg, .work = &work, .place = rect, .shown = &shown);
    const Color green = palette->mark[1];
    unsigned int solid = 0u;
    unsigned int dotted = 0u;
    for (int at = 0; at < 38; at += 1)
    {
        solid += (pixel_at(raster, rect.x + 40, rect.y + 61 + at) == green) ? 1u : 0u;
        const Color dot = pixel_at(raster, rect.x + 60, rect.y + 60 + at);
        dotted += (dot == ((((at % 4) < 2) || (at == 0)) ? green : palette->well)) ? 1u : 0u;
    }
    check_that((solid == 38u) && (dotted == 38u),
               "the area on show has a solid green outline, and the Reference Resolution has a dotted one");
    work.rect = (Rect){rect.x, rect.y + 71, rect.width, rect.height - 71};
    EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = raster, .rect = rect, .color = palette->well);
    EMBED_CALL(gameview_camera.draw, GameviewCameraCfg, .work = &work, .place = rect, .shown = &shown);
    check_that((pixel_at(raster, rect.x + 60, rect.y + 70) == palette->well) &&
                   (pixel_at(raster, rect.x + 60, rect.y + 71) == palette->well) &&
                   (pixel_at(raster, rect.x + 60, rect.y + 72) == green) &&
                   (pixel_at(raster, rect.x + 60, rect.y + 73) == green) &&
                   (pixel_at(raster, rect.x + 60, rect.y + 74) == palette->well),
               "a cut leaves each dot at its place");
}

// one number of each pixel of `raster`
static unsigned long long raster_digest(const Raster *raster)
{
    unsigned long long digest = 14695981039346656037ULL;
    const unsigned long long pixels = (unsigned long long)raster->width * raster->height;
    for (unsigned long long at = 0ULL; at < pixels; at += 1ULL)
    {
        digest = (digest ^ raster->pixels[at]) * 1099511628211ULL;
    }
    return digest;
}

// The rows of the Hierarchy that a pointer leaves and enters. The box of each one draws alone, and the picture is then
// that of a whole draw
static void hovered_checked(Raster *raster, Work *work, const WindowFrame *frame, const Palette *palette)
{
    const WorkCfg at = {.work_read = work, .frame = frame, .rect = frame->editor};
    const Rect tree = panel_body(frame, REDDO_PANEL_HIERARCHY);
    const Rect first = gameview_row_box(&at, 1u);
    const Rect second = gameview_row_box(&at, 2u);
    check_that((first.y == tree.y) && (second.y == (first.y + first.height)) && (second.width == tree.width) &&
                   (gameview_row_box(&at, 0u).height == 0),
               "each row on show has its box, and no row has none");
    EMBED_CALL(window_work.pointed, WorkCfg, .work = work, .frame = frame, .x = first.x + 4, .y = first.y + 4);
    drawn(raster, work, frame, palette);
    const unsigned long long before = raster_digest(raster);
    EMBED_CALL(window_work.pointed, WorkCfg, .work = work, .frame = frame, .x = second.x + 4, .y = second.y + 4);
    // the pixels of the draw before stay, as the window has them
    raster->clip = first;
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = work, .frame = frame, .raster = raster, .palette = palette);
    raster->clip = second;
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = work, .frame = frame, .raster = raster, .palette = palette);
    raster->clip = (Rect){0, 0, 0, 0};
    const unsigned long long parts = raster_digest(raster);
    drawn(raster, work, frame, palette);
    check_that((parts != before) && (parts == raster_digest(raster)),
               "the two rows of a move of the pointer draw alone as a whole draw does");
    EMBED_CALL(window_work.pointed, WorkCfg, .work = work, .frame = frame, .x = -1, .y = -1);
}

// the text of a view copied into the text of the context, cut at its room
static void text_copied(const EachTextLengthCfg *args)
{
    // Explicit cast reads the context as the text of the check
    char *const out = (char *)args->context;
    const embed_word bytes = (args->length < 1023ULL) ? (embed_word)args->length : 1023u;
    memor.cpy(&(MemoriaCfg){.dst = out, .src = args->text, .bytes = bytes});
    out[bytes] = '\0';
}

// whether the text of the view `key` holds `line`. The text clears first. Thus no text of an earlier read stays past
// the end of this one
static int view_holds(const char *key, const char *line)
{
    char text[1024];
    memor.set(&(MemoriaCfg){.dst = text, .val = 0, .bytes = EMBED_SIZEOF(text)});
    (void)EMBED_CALL(reddo_text.whole, ReddoTextCfg, .key = key, .each = text_copied, .context = text);
    const embed_word length = cellul.len(&(CatenaFinitaCfg){.src = line, .cap = EMBED_SIZEOF(text)});
    return cellul.has(&(CatenaFinitaCfg){
        .src = text, .cap = EMBED_SIZEOF(text), .other = line, .other_cap = length + 1u, .other_len = length});
}

// One undo of the view `key`. 1 where the view took it
static int undone(const char *key)
{
    char why[ERR_MSG_MAX_LEN];
    VerbaLinea err_msg = mmgr_line_over(why, EMBED_SIZEOF(why));
    return EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = key, .name = "undo", .err_msg = &err_msg);
}

// The press on the hero's handle selects it, and a drag writes the new place of the instance into its statement. One
// pixel of the game is `scale` pixels of the window. One undo takes back the whole drag, and a press on no handle
// selects nothing
static void drag_checked(Work *work, const WindowFrame *frame, const char *key)
{
    ReddoGameEditorShown shown;
    shown_read(frame, &shown);
    // the sides and the scale of the frame are far inside an int
    const int scale = (int)shown.scale;
    const int x = frame_left(frame, &shown) + (16 * scale);
    const int y = frame_top(frame, &shown) + (12 * scale);
    ReddoGameEditorHandle handle;
    check_that((shown.handles == 1u) && (shown.selected == REDDO_GAME_EDITOR_NONE) &&
                   EMBED_CALL(reddo_game_editor.handle, ReddoGameEditorCfg, .index = 0u, .handle_out = &handle) &&
                   (handle.line == 6u) && (handle.lit == 0u),
               "the hero has one handle, on its statement at the line 6, and none is selected");
    const unsigned int index = EMBED_CALL(window_work.hit, WorkCfg, .work_read = work, .frame = frame, .x = x, .y = y);
    check_that(index == 0u, "the frame takes a press");
    check_that(EMBED_CALL(window_work.press, WorkCfg, .work = work, .frame = frame, .index = index, .x = x, .y = y) ==
                   (int)WORK_TAKEN,
               "a press on the frame is taken");
    shown_read(frame, &shown);
    check_that(shown.selected == 0u, "a press on the hero's handle selects it");
    check_that(EMBED_CALL(window_work.moved, WorkCfg, .work = work, .frame = frame, .x = x, .y = y) == WORK_TAKEN,
               "a drag that does not move writes nothing");
    check_that((EMBED_CALL(window_work.moved, WorkCfg, .work = work, .frame = frame, .x = x + (3 * scale),
                           .y = y - (2 * scale)) == WORK_EDITED) &&
                   view_holds(key, "instance hero 19 10\n"),
               "a drag writes the new place of the instance in its statement");
    check_that(editor_stepped(key, "room/lit.game"), "the step reads the moved game");
    check_that((EMBED_CALL(window_work.moved, WorkCfg, .work = work, .frame = frame, .x = x + (5 * scale) + 1,
                           .y = y - (2 * scale)) == WORK_EDITED) &&
                   view_holds(key, "instance hero 21 10\n"),
               "a later move writes the place again, from the place at the press");
    EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame, .x = x, .y = y);
    check_that(undone(key) && view_holds(key, "instance hero 16 12\n"), "one undo takes back the whole drag");
    check_that(editor_stepped(key, "room/lit.game"), "the step reads the game as it was");
    (void)EMBED_CALL(window_work.press, WorkCfg, .work = work, .frame = frame, .index = index, .x = x - (10 * scale),
                     .y = y);
    shown_read(frame, &shown);
    check_that((shown.selected == REDDO_GAME_EDITOR_NONE) && (shown.rows == (REDDO2D_HEAD_GAME + 1u)),
               "a press on no handle selects nothing, and the inspector shows a row for each head statement");
    EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame, .x = x, .y = y);
    // the image of the hero goes four units from its handle, and a corner of it is past the reach of the handle
    const int corner_x = x + (3 * scale);
    const int corner_y = y + (3 * scale);
    (void)EMBED_CALL(window_work.press, WorkCfg, .work = work, .frame = frame, .index = index, .x = corner_x,
                     .y = corner_y);
    shown_read(frame, &shown);
    const int waits = shown.selected == REDDO_GAME_EDITOR_NONE;
    EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame, .x = corner_x, .y = corner_y);
    shown_read(frame, &shown);
    check_that(waits && (shown.selected == 0u) && view_holds(key, "instance hero 16 12\n"),
               "a press on the image of the hero selects it at the release");
    (void)EMBED_CALL(window_work.press, WorkCfg, .work = work, .frame = frame, .index = index, .x = x - (10 * scale),
                     .y = y);
    EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame, .x = x - (10 * scale), .y = y);
    shown_read(frame, &shown);
    check_that(shown.selected == REDDO_GAME_EDITOR_NONE, "a press in an empty place takes the selection back");
}

// whether the row `index` of the inspector has the key `name` and the value `value`
static int row_holds(unsigned int index, const char *name, const char *value)
{
    ReddoGameEditorRow row;
    const embed_word length = cellul.len(&(CatenaFinitaCfg){.src = value, .cap = REDDO_GAME_EDITOR_VALUE_BYTES});
    return EMBED_CALL(reddo_game_editor.inspected, ReddoGameEditorCfg, .index = index, .row_out = &row) &&
           cellul.eq(&(CatenaFinitaCfg){.src = row.key, .other = name, .cap = REDDO_GAME_EDITOR_VALUE_BYTES}) &&
           (row.length == length) &&
           ((length == 0u) || (memor.cmp(&(MemoriaCfg){.src = row.value, .other = value, .bytes = length}) == 0));
}

// the key `name` sent to the view, and the answer of the view
static int key_sent(Work *work, const WindowFrame *frame, const char *name)
{
    return EMBED_CALL(window_work.key, WorkCfg, .work = work, .frame = frame, .name = name);
}

// the text `text` typed into the view, and the answer of the view
static int text_sent(Work *work, const WindowFrame *frame, const char *text)
{
    return EMBED_CALL(window_work.text, WorkCfg, .work = work, .frame = frame, .text = text,
                      .length = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = REDDO_GAME_EDITOR_VALUE_BYTES}));
}

// the line of the inspector that shows the row `row`
static unsigned int line_of(unsigned int row)
{
    ReddoGameSectionLine line;
    unsigned int at = 0u;
    while (EMBED_CALL(reddo_game_sections.line, ReddoGameSectionsCfg, .at = at, .line_out = &line) &&
           ((line.head != 0u) || (line.index != row)))
    {
        at += 1u;
    }
    return at;
}

// a press on the row `row` of the inspector, which the view shows from its first row
static void row_pressed(Work *work, const WindowFrame *frame, unsigned int row)
{
    const Rect rect = panel_body(frame, REDDO_PANEL_INSPECTOR);
    const int height = 2 * (int)REDDO_GAMEVIEW_TEXT_SIZE;
    // a row of the check is far inside an int
    const int x = rect.x + (rect.width / 2);
    const int y = rect.y + REDDO_GAMEVIEW_PAD + ((int)line_of(row) * height) + (height / 2);
    const unsigned int index = EMBED_CALL(window_work.hit, WorkCfg, .work_read = work, .frame = frame, .x = x, .y = y);
    check_that(index == (1u + row), "the row of the inspector takes a press");
    (void)EMBED_CALL(window_work.press, WorkCfg, .work = work, .frame = frame, .index = index, .x = x, .y = y);
    EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame, .x = x, .y = y);
}

// a press on the frame at `x`, `y`, let go at once where `released` is not 0
static void frame_pressed(Work *work, const WindowFrame *frame, int x, int y, int released)
{
    (void)EMBED_CALL(window_work.press, WorkCfg, .work = work, .frame = frame, .index = 0u, .x = x, .y = y);
    if (released != 0)
    {
        EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame, .x = x, .y = y);
    }
}

// The rows of the hero: the words of its instance, then the name and the keys of its object. An edit of a row writes
// its value into the text, and one undo takes it back
static void rows_checked(Work *work, const WindowFrame *frame, const char *key)
{
    ReddoGameEditorShown shown;
    shown_read(frame, &shown);
    // the sides and the scale of the frame are far inside an int
    const int scale = (int)shown.scale;
    const int x = frame_left(frame, &shown) + (16 * scale);
    const int y = frame_top(frame, &shown) + (12 * scale);
    frame_pressed(work, frame, x, y, 1);
    shown_read(frame, &shown);
    check_that((shown.selected == 0u) && (shown.rows > (HERO_ROW + 7u)) && (shown.editing == REDDO_GAME_EDITOR_NONE),
               "a press on the hero shows its rows, and no edit is open");
    check_that(row_holds(0u, "object", "hero") && row_holds(1u, "x", "16") && row_holds(2u, "y", "12"),
               "the first rows are the words of the instance");
    check_that(row_holds(HERO_ROW, "name", "hero") && row_holds(HERO_ROW + 1u, "sprite_index", "dot.dot.move") &&
                   row_holds(HERO_ROW + 7u, "light_x", ""),
               "the rows of the object follow, and a key that the line does not give is empty");
    row_pressed(work, frame, 1u);
    shown_read(frame, &shown);
    check_that((shown.editing == 1u) && (shown.field_length == 2u), "a press on a row opens its value as a field");
    check_that((key_sent(work, frame, "Backspace") == (int)WORK_TAKEN) &&
                   (key_sent(work, frame, "Backspace") == (int)WORK_TAKEN) &&
                   (text_sent(work, frame, "20") == (int)WORK_TAKEN),
               "the field takes Backspace and a typed text");
    check_that((key_sent(work, frame, "Enter") == (int)WORK_EDITED) && view_holds(key, "instance hero 20 12\n"),
               "Enter writes the field in place of the value");
    check_that(editor_stepped(key, "room/lit.game") && row_holds(1u, "x", "20"), "the step reads the new value");
    check_that(undone(key) && view_holds(key, "instance hero 16 12\n") && editor_stepped(key, "room/lit.game"),
               "one undo takes back the edit");
}

// A text with a gap is a refusal, and Escape ends the edit. A key that the line does not give goes after its last
// word, and an empty field takes the key out. An empty field on a word of the line is a refusal
static void fields_checked(Work *work, const WindowFrame *frame, const char *key)
{
    ReddoGameEditorShown shown;
    row_pressed(work, frame, 1u);
    (void)text_sent(work, frame, "1 2");
    shown_read(frame, &shown);
    check_that((shown.field_refusal != EMBED_NULL) && (shown.field_length == 2u), "a typed gap is a refusal");
    (void)key_sent(work, frame, "Escape");
    shown_read(frame, &shown);
    check_that((shown.editing == REDDO_GAME_EDITOR_NONE) && (shown.key[0] != '\0') &&
                   view_holds(key, "instance hero 16 12\n"),
               "Escape ends the edit, writes nothing, and keeps the view open");
    check_that((key_sent(work, frame, "Escape") == (int)WORK_TAKEN) &&
                   EMBED_CALL(window_work.is_open, WorkCfg, .work_read = work),
               "Escape with no edit keeps the view open");
    row_pressed(work, frame, HERO_ROW + 7u);
    (void)text_sent(work, frame, "-4");
    check_that((key_sent(work, frame, "Enter") == (int)WORK_EDITED) &&
                   view_holds(key, "object hero sprite_index dot.dot.move light_x -4\n"),
               "a key that the line does not give goes after its last word");
    check_that(editor_stepped(key, "room/lit.game") && row_holds(HERO_ROW + 7u, "light_x", "-4"),
               "the step reads the new key");
    row_pressed(work, frame, HERO_ROW + 7u);
    (void)key_sent(work, frame, "Backspace");
    (void)key_sent(work, frame, "Backspace");
    check_that((key_sent(work, frame, "Enter") == (int)WORK_EDITED) &&
                   view_holds(key, "object hero sprite_index dot.dot.move\n"),
               "an empty field takes the key and its value out");
    check_that(editor_stepped(key, "room/lit.game"), "the step reads the line without the key");
    row_pressed(work, frame, 1u);
    (void)key_sent(work, frame, "Backspace");
    (void)key_sent(work, frame, "Backspace");
    check_that(key_sent(work, frame, "Enter") == (int)WORK_TAKEN, "an empty word of the instance writes nothing");
    shown_read(frame, &shown);
    check_that((shown.field_refusal != EMBED_NULL) && view_holds(key, "instance hero 16 12\n"),
               "an empty word of the instance is a refusal");
    (void)key_sent(work, frame, "Escape");
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = key);
    shown_read(frame, &shown);
    check_that((shown.rows == 0u) && (shown.editing == REDDO_GAME_EDITOR_NONE), "a close clears the inspector");
    check_that(mmgr_owner_in_use(g_game_editor_owner) == 0u, "a close gives back each cell of the game");
}

// The light and the points of an instance with a scale and a turn stand where the scene puts them. A drag and a press
// on an edge go back through the scale and the turn to the own place of the point
static void turned_checked(Work *work, const WindowFrame *frame)
{
    char key_text[NAME_MAX_LEN];
    const char *const key = view_opened("room/turned.game", key_text);
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = key) &&
                   editor_stepped(key, "room/turned.game"),
               "the editor opens and reads the game of a turned instance");
    ReddoGameEditorShown shown;
    shown_read(frame, &shown);
    // the sides and the scale of the frame are far inside an int
    const int scale = (int)shown.scale;
    const int left = frame_left(frame, &shown);
    const int top = frame_top(frame, &shown);
    ReddoGameEditorHandle handle;
    check_that(EMBED_CALL(reddo_game_editor.handle, ReddoGameEditorCfg, .index = 0u, .handle_out = &handle) &&
                   (handle.light_x == (shown.view.x + (16 * scale))) &&
                   (handle.light_y == (shown.view.y + (6 * scale))),
               "the light of a turned instance stands at its turned and scaled place");
    frame_pressed(work, frame, left + (16 * scale), top + (12 * scale), 1);
    ReddoGameEditorPoint point;
    check_that(EMBED_CALL(reddo_game_editor.point, ReddoGameEditorCfg, .index = 1u, .point_out = &point) &&
                   (point.x == (shown.view.x + (12 * scale))) && (point.y == (shown.view.y + (4 * scale))),
               "a point of a turned instance stands at its turned and scaled place");
    frame_pressed(work, frame, left + (12 * scale), top + (4 * scale), 0);
    check_that((EMBED_CALL(window_work.moved, WorkCfg, .work = work, .frame = frame, .x = left + (13 * scale),
                           .y = top + (6 * scale)) == WORK_EDITED) &&
                   view_holds(key, "caster_point hero 3 -3\n"),
               "a drag of a point of a turned instance goes back through its scale and its turn");
    EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame, .x = left, .y = top);
    check_that(undone(key) && editor_stepped(key, "room/turned.game"), "one undo takes back the drag");
    frame_pressed(work, frame, left + (12 * scale), top + (8 * scale), 1);
    check_that(view_holds(key, "caster_point hero -4 -4\ncaster_point hero 2 -4\ncaster_point hero 4 -4\n"),
               "a press on an edge of a turned instance adds a point at its own place");
    check_that(undone(key) && editor_stepped(key, "room/turned.game"), "one undo takes back the point");
    frame_pressed(work, frame, left + (16 * scale), top + (12 * scale), 1);
    row_pressed(work, frame, 3u);
    (void)text_sent(work, frame, "2");
    check_that((key_sent(work, frame, "Enter") == (int)WORK_EDITED) &&
                   view_holds(key, "instance hero 16 12 name \"left arm\" depth 2\n"),
               "a new key goes after the quote that ends the last word");
    check_that(editor_stepped(key, "room/turned.game"), "the step reads the new key");
    row_pressed(work, frame, 3u + REDDO2D_PLACEMENT_NAME);
    (void)text_sent(work, frame, "s");
    check_that((key_sent(work, frame, "Enter") == (int)WORK_EDITED) &&
                   view_holds(key, "instance hero 16 12 name \"left arms\" depth 2\n"),
               "a value with a gap keeps its quotes");
    check_that(undone(key) && editor_stepped(key, "room/turned.game"), "one undo takes back the name");
    row_pressed(work, frame, 3u + REDDO2D_PLACEMENT_NAME);
    for (unsigned int byte = 0u; byte < 8u; byte += 1u)
    {
        (void)key_sent(work, frame, "Backspace");
    }
    check_that((key_sent(work, frame, "Enter") == (int)WORK_EDITED) && view_holds(key, "instance hero 16 12 depth 2\n"),
               "an empty field takes out a word with both its quotes");
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = key);
}

// The points of the light and the caster of the hero stand round the hero. A drag of a point writes its place, a press
// on an edge adds a point, and Delete takes a point out. A shape keeps 3 points, and undo takes back each change
static void shapes_checked(Raster *raster, Work *work, const WindowFrame *frame, const Palette *palette)
{
    char key_text[NAME_MAX_LEN];
    const char *const key = view_opened("room/shaped.game", key_text);
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = key) &&
                   editor_stepped(key, "room/shaped.game"),
               "the editor opens and reads the shaped game");
    ReddoGameEditorShown shown;
    shown_read(frame, &shown);
    // the sides and the scale of the frame are far inside an int
    const int scale = (int)shown.scale;
    const int left = frame_left(frame, &shown);
    const int top = frame_top(frame, &shown);
    frame_pressed(work, frame, left + (16 * scale), top + (12 * scale), 1);
    shown_read(frame, &shown);
    ReddoGameEditorPoint point;
    check_that((shown.points == 7u) && (shown.point == REDDO_GAME_EDITOR_NONE) &&
                   EMBED_CALL(reddo_game_editor.point, ReddoGameEditorCfg, .index = 4u, .point_out = &point) &&
                   (point.x == shown.view.x + (14 * scale)) && (point.y == shown.view.y + (10 * scale)) &&
                   (point.line == 10u) && (point.next == 5u),
               "the hero shows the 4 points of its light, then the 3 points of its caster");
    frame_pressed(work, frame, left + (12 * scale), top + (8 * scale), 0);
    shown_read(frame, &shown);
    check_that((shown.point == 0u) && row_holds(shown.rows - 2u, "x", "-4") && row_holds(shown.rows - 1u, "y", "-4"),
               "a press on a point selects it, and the rows of its line come last");
    drawn(raster, work, frame, palette);
    check_that(pixel_at(raster, left + (12 * scale) - 2, top + (8 * scale) - 2) == palette->signal,
               "the square of the selected point takes the signal color");
    check_that((EMBED_CALL(window_work.moved, WorkCfg, .work = work, .frame = frame, .x = left + (14 * scale),
                           .y = top + (9 * scale)) == WORK_EDITED) &&
                   view_holds(key, "light_point glow -2 -3\n"),
               "a drag of a point writes its new place in its line");
    EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame, .x = left, .y = top);
    check_that(undone(key) && view_holds(key, "light_point glow -4 -4\n") && editor_stepped(key, "room/shaped.game"),
               "one undo takes back the drag of the point");
    frame_pressed(work, frame, left + (18 * scale), top + (8 * scale), 1);
    check_that(view_holds(key, "light_point glow -4 -4\nlight_point glow 2 -4\nlight_point glow 4 -4\n"),
               "a press on an edge adds a point after the first point of the edge");
    check_that(editor_stepped(key, "room/shaped.game"), "the step reads the added point");
    shown_read(frame, &shown);
    check_that((shown.points == 8u) && (shown.point == 1u), "the added point is the selected point");
    check_that((key_sent(work, frame, "Delete") == (int)WORK_EDITED) &&
                   view_holds(key, "light_point glow -4 -4\nlight_point glow 4 -4\n"),
               "Delete takes the selected point out");
    check_that(editor_stepped(key, "room/shaped.game"), "the step reads the shape without the point");
    shown_read(frame, &shown);
    check_that((shown.points == 7u) && (shown.point == REDDO_GAME_EDITOR_NONE), "no point stays selected after Delete");
    frame_pressed(work, frame, left + (14 * scale), top + (10 * scale), 1);
    shown_read(frame, &shown);
    check_that((shown.point == 4u) && (key_sent(work, frame, "Delete") == (int)WORK_TAKEN) &&
                   view_holds(key, "caster_point hero -2 -2\ncaster_point hero 2 -2\n"),
               "a shape of 3 points keeps its point after Delete");
    check_that(undone(key) && undone(key) && view_holds(key, "light_point glow -4 -4\nlight_point glow 4 -4\n") &&
                   !view_holds(key, "light_point glow 0 -4\n"),
               "two undos take back the Delete and the added point");
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = key);
}

// the row `at` of the Project pressed one time
static void project_pressed(Work *work, const WindowFrame *frame, unsigned int at)
{
    (void)EMBED_CALL(window_work.press, WorkCfg, .work = work, .frame = frame, .index = REDDO_PROJECTVIEW_ROWS + at,
                     .clicks = 1u);
    EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame);
}

// The Project at the foot shows the tree with the folder of the open file open. Its rows are the folder and the five
// files in it. The file is the selected row. A press on the folder closes it and opens it again
static void project_checked(Raster *raster, Work *work, const WindowFrame *frame, const Palette *palette)
{
    EMBED_CALL(reddo_projectview_begun, WorkCfg, .root = s_root, .text = "room/lit.game");
    EMBED_CALL(reddo_view_panels.footed, ReddoViewPanelsCfg, .at = REDDO_FOOT_PROJECT);
    drawn(raster, work, frame, palette);
    ReddoProjectRow row = {.depth = 0u};
    unsigned int chosen = 0u;
    while (EMBED_CALL(reddo_project.row, ReddoProjectCfg, .at = chosen, .row_out = &row) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = row.path, .other = "room/lit.game", .cap = PATH_MAX_LEN))
    {
        chosen += 1u;
    }
    const unsigned int rows = EMBED_CALL(reddo_project.rows, ReddoProjectCfg, .at = 0u);
    check_that((rows == 6u) && (chosen < rows), "the Project shows the folder of the open file open");
    // a rectangle of three rows shows the open file last, with two rows over it
    const Rect three = {0, 0, 200, 3 * TREE_ROW_HEIGHT};
    unsigned int last = 0u;
    const int found = EMBED_CALL(reddo_projectview_hit, WorkCfg, .frame = frame, .rect = three, .x = 8,
                                 .y = (2 * TREE_ROW_HEIGHT) + 2, .index_out = &last);
    check_that(found && (last == REDDO_PROJECTVIEW_ROWS + chosen), "the Project begins at the open file");
    const Rect foot = panel_body(frame, REDDO_PANEL_FOOT);
    // the row stands in the foot, inside an int
    const int y = foot.y + ((int)chosen * TREE_ROW_HEIGHT) + 2;
    check_that(pixel_at(raster, foot.x + foot.width - 4, y) == palette->selection_idle,
               "the open file is the selected row of the Project");
    const unsigned int hit =
        EMBED_CALL(window_work.hit, WorkCfg, .work_read = work, .frame = frame, .x = foot.x + 40, .y = y);
    check_that(hit == REDDO_PROJECTVIEW_ROWS + chosen, "a place on the row gives its number");
    project_pressed(work, frame, 0u);
    check_that(EMBED_CALL(reddo_project.rows, ReddoProjectCfg, .at = 0u) == 1u, "a press on the folder closes it");
    project_pressed(work, frame, 0u);
    check_that(EMBED_CALL(reddo_project.rows, ReddoProjectCfg, .at = 0u) == rows,
               "a second press on the folder opens it");
    // the first row is the folder, and the files of it are one step deeper, in the order of their names
    ReddoProjectRow first = {.depth = 0u};
    ReddoProjectRow second = {.depth = 0u};
    const int read = EMBED_CALL(reddo_project.row, ReddoProjectCfg, .at = 0u, .row_out = &first) &&
                     EMBED_CALL(reddo_project.row, ReddoProjectCfg, .at = 1u, .row_out = &second);
    check_that(read && first.dir && first.open && (first.depth == 0u) && !second.dir && (second.depth == 1u),
               "a file stands one step under its open folder");
    check_that(read &&
                   EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = second.path, .other = "room/", .cap = PATH_MAX_LEN,
                              .other_len = 5u) &&
                   (second.name_at == 5u),
               "the name of a file is the end of its path");
    unsigned int opened = 0u;
    char folder[16];
    for (unsigned int at = 0u; at < REDDO_PROJECT_OPEN; at += 1u)
    {
        VerbaLinea line = mmgr_line_over(folder, EMBED_SIZEOF(folder));
        mmgr_line_decimal(&line, at, 1u);
        (void)mmgr_line_finish(&line);
        opened += EMBED_CALL(reddo_project.opened, ReddoProjectCfg, .path = folder, .open = 1) ? 1u : 0u;
    }
    check_that(opened == REDDO_PROJECT_OPEN - 1u, "the project refuses a folder past the most that are open");
    reddo_projectview_ended();
}

// the count of the pixels of the first row of the Console that are not its ground
static unsigned int console_pixels(const Raster *raster, const WindowFrame *frame)
{
    const Rect foot = panel_body(frame, REDDO_PANEL_FOOT);
    const Color ground = pixel_at(raster, foot.x + 1, foot.y + 1);
    unsigned int inked = 0u;
    for (int y = foot.y; y < foot.y + 20; y += 1)
    {
        for (int x = foot.x; x < foot.x + (foot.width / 2); x += 1)
        {
            inked += (pixel_at(raster, x, y) != ground) ? 1u : 0u;
        }
    }
    return inked;
}

// The Console at the foot has the refusal of the game as its one row, with its file and its line. A press on Clear
// takes the row out
static void console_checked(Raster *raster, Work *work, const WindowFrame *frame, const Palette *palette)
{
    const ReddoConsoleRow *row = EMBED_NULL;
    check_that(
        (EMBED_CALL(reddo_console.rows, ReddoConsoleCfg, .at = 0u) == 1u) &&
            EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = 0u, .row_out = &row) &&
            cellul.has(&(CatenaFinitaCfg){
                .src = row->text, .cap = row->length, .other = "bad.game:3: ", .other_cap = 13u, .other_len = 12u}),
        "the Console has the refusal of the game with its file and its line");
    check_that(console_pixels(raster, frame) != 0u, "the row of the refusal shows at the foot");
    const Rect foot = panel_body(frame, REDDO_PANEL_FOOT);
    const int x = foot.x + foot.width - 10;
    const int y = foot.y - 5;
    const unsigned int index = EMBED_CALL(window_work.hit, WorkCfg, .work_read = work, .frame = frame, .x = x, .y = y);
    check_that(index == REDDO_CONSOLEVIEW_CLEAR, "Clear stands at the right of the tabs of the foot");
    (void)EMBED_CALL(window_work.press, WorkCfg, .work = work, .frame = frame, .index = index, .x = x, .y = y);
    EMBED_CALL(window_work.released, WorkCfg, .work = work, .frame = frame);
    drawn(raster, work, frame, palette);
    check_that((EMBED_CALL(reddo_console.rows, ReddoConsoleCfg, .at = 0u) == 0u) &&
                   (console_pixels(raster, frame) == 0u),
               "a press on Clear takes out each row");
}

// a text that the read refuses shows its refusal, with the path and the line, in place of the frame
static void refusal_checked(Raster *raster, Work *work, const WindowFrame *frame, const Palette *palette)
{
    char key_text[NAME_MAX_LEN];
    const char *const key = view_opened("room/bad.game", key_text);
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = key),
               "the editor opens on the bad game");
    EMBED_CALL(reddo_console.cleared, ReddoConsoleCfg, .at = 0u);
    EMBED_CALL(reddo_view_panels.footed, ReddoViewPanelsCfg, .at = REDDO_FOOT_CONSOLE);
    check_that(editor_stepped(key, "room/bad.game"), "the step reads the bad game");
    drawn(raster, work, frame, palette);
    ReddoGameEditorShown shown;
    shown_read(frame, &shown);
    check_that(shown.framed == 0u, "a refused game shows no frame");
    check_that(cellul.has(&(CatenaFinitaCfg){.src = shown.refusal,
                                             .cap = shown.refusal_length,
                                             .other = "bad.game:3: ",
                                             .other_cap = 13u,
                                             .other_len = 12u}),
               "the refusal names the file and the line");
    console_checked(raster, work, frame, palette);
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = key);
    shown_read(frame, &shown);
    check_that((shown.key[0] == '\0') && (shown.refusal_length == 0u), "a close leaves no editor and no refusal");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_that(EMBED_CALL(window_block_size.init, BlockSizeCfg, .pages = window_block_pages(),
                          .width = CHECK_MONITOR_WIDTH, .height = CHECK_MONITOR_HEIGHT),
               "the block is reserved for the monitor");
    char error_text[1024];
    VerbaLinea why = mmgr_line_over(error_text, EMBED_SIZEOF(error_text));
    // the catalog read first, as main.c reads it
    if (!EMBED_CALL(command_line_commands.read, CommandsCfg, .err_msg = &why) ||
        !EMBED_CALL(window_glyphs.init, GlyphsCfg, .faces = window_glyph_faces(), .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        check_that(0, error_text);
        return check_ended();
    }
    const Palette *const palette = EMBED_CALL(palette_scheme.palette, PaletteCfg, .scheme = SCHEME_DARK);
    EMBED_CALL(window_icons.init, IconsCfg, .shapes = reddo_icons, .shapes_count = REDDO_ICONS_COUNT);
    WindowFrame frame = {0};
    EMBED_CALL(frame_scale.layout, FrameScaleCfg, .frame = &frame, .width = 1440u, .height = 920u, .scale = 100);
    Raster raster;
    check_that(EMBED_CALL(block_raster.init, BlockRasterCfg, .raster = &raster, .width = 1440u, .height = 920u),
               "the raster is taken");
    check_folder("gameview_tree", s_root);
    char room[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room", .joined = room);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = room);
    file_written("room/lit.game", s_game);
    file_written("room/dot.skeleton", s_skeleton);
    file_written("room/bad.game", s_bad);
    file_written("room/shaped.game", s_shaped);
    file_written("room/turned.game", s_turned);
    char key_text[NAME_MAX_LEN];
    const char *const key = view_opened("room/lit.game", key_text);
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = key), "the tab opens as a game");
    Work work;
    EMBED_CALL(window_work.init, WorkCfg, .work = &work);
    EMBED_CALL(window_work.open, WorkCfg, .work = &work, .table = reddo_gameview_work_table(), .frame = &frame);
    ReddoGameEditorShown shown;
    shown_read(&frame, &shown);
    check_that((shown.framed == 0u) && (shown.refusal_length == 0u), "before the first step the editor shows nothing");
    check_that(editor_stepped(key, "room/lit.game"), "the first step reads the game");
    check_that(!editor_stepped(key, "room/lit.game"), "a step with no change reads nothing");
    frame_checked(&raster, &work, &frame, palette);
    outlines_checked(&raster, &frame, palette);
    hovered_checked(&raster, &work, &frame, palette);
    drag_checked(&work, &frame, key);
    rows_checked(&work, &frame, key);
    fields_checked(&work, &frame, key);
    shapes_checked(&raster, &work, &frame, palette);
    turned_checked(&work, &frame);
    refusal_checked(&raster, &work, &frame, palette);
    project_checked(&raster, &work, &frame, palette);
    return check_ended();
}
