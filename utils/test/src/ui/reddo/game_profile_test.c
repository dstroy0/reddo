// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_profile_test.c: the 2D profiler of the game editor, on a tree of its own. A room of 320 by 180 has a global
// light and a hero that moves across with a spot light. A crate casts the box of its mask.
//
// Play makes the world step on its clock, Pause holds it, and Step moves it by one step. Play again puts back the world
// as it begins.
//
// The command reddo-profiler opens the profiler in place of the keys, and the world steps on its clock. Each frame
// gives its times and its counts: two lamps, the four sides of the crate and the commands. The time of a frame holds
// the times of its steps. The chart draws a bar for each frame, and the bars of a count that stays fill half of it. One
// slow frame does not move its scale.
//
// The light batches and the profiler are never open together. The command again closes the profiler, and the room shows
// the world as it begins
#include "../../../../../ui/reddo/game/game_profile.h"
#include "../../../../../ui/reddo/reddo.c"
#include "../../../../../ui/reddo/reddo_text.h"
#include "../../../../../ui/reddo/view/viewpanels.h"
#include "../../check/check.h"
#include "game_pool_check.h"
#include "window/block.h"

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

// the rows of the check: the first time, the first and the last time of a step, and each count
#define ROW_FRAME 0u
#define ROW_PHYSICS 1u
#define ROW_FIELD 4u
#define ROW_VOLUME 6u
#define ROW_LAMPS 7u
#define ROW_EDGES 8u
#define ROW_COMMANDS 9u
#define ROW_SPRITES 10u
#define ROWS 18u

// the frames that the check waits for, and the most waits of WAIT_MS that it takes for them
#define FRAMES 3u
#define WAITS 400u
#define WAIT_MS 5ULL

// the pixels of a row of the frame that the check keeps at most
#define PIXELS 2048u

static char s_root[PATH_MAX_LEN];
static Color s_begun[PIXELS];
static Color s_moved[PIXELS];

static const char s_game[] = "game profile\n"
                             "view 320 180\n"
                             "atlas dot dot.skeleton\n"
                             "light sun global color ffffff intensity 0.5\n"
                             "light lantern spot outer_radius 60\n"
                             "object hero sprite_index dot.dot.move light lantern hspeed 2\n"
                             "object crate sprite_index dot.dot.move shadow_caster collider_2d\n"
                             "instance hero 140 90\n"
                             "instance crate 172 100\n";

// the skeleton of the hero and of the crate: a red square of eight units round its root, and an animation that holds
// it still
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

// the file `relative` of the tree written with `text`
static void file_written(const char *relative, const char *text)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = relative, .joined = path);
    check_that(EMBED_CALL(query_path_bytes_size_internal.file_write, QueryPathBytesSizeCtx, .path = path, .bytes = text,
                          .size = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = 1ULL << 20u})),
               relative);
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

// what the editor shows for the Scene of the view of `frame`
static void shown_read(const WindowFrame *frame, ReddoGameEditorShown *shown)
{
    const WorkCfg work = {.frame = frame, .rect = frame->editor};
    (void)gameview_laid(&work, shown);
}

// the row of the frame of `shown` through the middle of the hero, into the PIXELS of `pixels`
static int middle_read(const ReddoGameEditorShown *shown, Color *pixels)
{
    // the view of the game stands inside the frame, and thus its place and its sides are not negative
    return ((unsigned int)shown->view.width <= PIXELS) &&
           reddo_game_editor_row(&(WindowImageRowCfg){.x = (unsigned int)shown->view.x,
                                                      .y = (unsigned int)shown->view.y + (90u * shown->scale),
                                                      .width = (unsigned int)shown->view.width,
                                                      .out = pixels});
}

// whether the row `index` is one of the profiler, with the name `key` and a value that begins with `value`
static int row_is(unsigned int index, const char *key, const char *value)
{
    ReddoGameEditorRow row;
    return EMBED_CALL(reddo_game_editor.inspected, ReddoGameEditorCfg, .index = index, .row_out = &row) &&
           (row.kind == REDDO_GAME_EDITOR_ROW_PROFILE) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = row.key, .other = key, .cap = REDDO_GAME_EDITOR_VALUE_BYTES) &&
           EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = row.value, .cap = REDDO_GAME_EDITOR_VALUE_BYTES,
                      .other = value);
}

// the value of the last frame of the row `index`, which a press selects and a second press lets go
static unsigned long long last_value(const WindowFrame *frame, unsigned int index)
{
    unsigned long long value = 0ULL;
    ReddoGameEditorShown shown;
    check_that(EMBED_CALL(reddo_game_editor.row_pressed, ReddoGameEditorCfg, .index = index) != 0,
               "a press on a row of the profiler selects it");
    shown_read(frame, &shown);
    const int given =
        (shown.profile_row == index) && (shown.samples > 0u) &&
        EMBED_CALL(reddo_game_editor.sample, ReddoGameEditorCfg, .index = shown.samples - 1u, .sample_out = &value) &&
        ((value == 0ULL) || (shown.sample_top != 0ULL));
    check_that(given, "the chart takes the values of the selected row");
    (void)EMBED_CALL(reddo_game_editor.row_pressed, ReddoGameEditorCfg, .index = index);
    return value;
}

// the command `name` of reddo run, as the strip, a key or the door runs it
static int command_run(const char *name)
{
    return EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = &s_reddo, .text = name);
}

// The steps of the editor of the view `key` until the profiler keeps FRAMES frames, with what it then shows
static void frames_waited(const WindowFrame *frame, const char *key, const char *path, ReddoGameEditorShown *shown)
{
    for (unsigned int wait = 0u; (wait < WAITS) && (shown->samples < FRAMES); wait += 1u)
    {
        platform_paused(WAIT_MS);
        if (EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path))
        {
            shown_read(frame, shown);
        }
    }
}

// the names, the counts and the times of the rows of the profiler
static void rows_checked(const WindowFrame *frame)
{
    check_that(row_is(ROW_FRAME, "Frame", "") && row_is(ROW_PHYSICS, "Physics", "") && row_is(2u, "Gather", "") &&
                   row_is(3u, "Planes", "") && row_is(ROW_FIELD, "Field", "") && row_is(5u, "Color", "") &&
                   row_is(ROW_VOLUME, "Volume", ""),
               "the profiler gives the time of the frame and of each step of it");
    check_that(row_is(ROW_LAMPS, "Lamps", "2 / 2") && row_is(ROW_EDGES, "Edges", "4 / 4") &&
                   row_is(ROW_COMMANDS, "Commands", ""),
               "the profiler counts the two lamps, the four edges of the crate and the commands");
    check_that(row_is(ROW_SPRITES, "Sprite Count", "1 / 1") && row_is(ROW_SPRITES + 1u, "SpriteAtlas Count", "1 / 1"),
               "the 2D module counts the sprites and the atlases that the game loads");
    check_that(row_is(ROW_SPRITES + 2u, "Sprites rendered", "1 / 1") &&
                   row_is(ROW_SPRITES + 3u, "SpriteAtlases rendered", "1 / 1"),
               "the hero and the crate draw one sprite from one atlas");
    check_that(row_is(ROW_SPRITES + 4u, "Tilemaps rendered", "0 / 0") &&
                   row_is(ROW_SPRITES + 5u, "Normal Textures", "0 / 0"),
               "a game with no map and no normals has none");
    check_that(row_is(ROW_SPRITES + 6u, "Light Textures", "1 / 1") &&
                   row_is(ROW_SPRITES + 7u, "Shadow Textures", "1 / 1"),
               "one layer draws, in one blend style, under one lamp with shadows");
    unsigned long long steps = 0ULL;
    for (unsigned int row = ROW_PHYSICS; row <= ROW_VOLUME; row += 1u)
    {
        steps += last_value(frame, row);
    }
    check_that((steps > 0ULL) && (last_value(frame, ROW_FRAME) >= steps),
               "the time of a frame holds the times of its steps");
    check_that(last_value(frame, ROW_FIELD) > 0ULL, "a lamp that moves makes its light again, and that takes time");
}

// The top of the chart as frames of `value` go into the ring, one at a time
static unsigned long long top_after(Reddo2dProfile *frames, GameProfileRing *ring, unsigned long long top,
                                    unsigned long long value, unsigned int count)
{
    unsigned long long held = top;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        frames[ring->next].ns[ROW_FRAME] = value;
        ring->next = (ring->next + 1u) % REDDO_GAME_EDITOR_SAMPLES;
        ring->count += (ring->count < REDDO_GAME_EDITOR_SAMPLES) ? 1u : 0u;
        held = game_profile_top(held, game_profile_typical(ring, ROW_FRAME));
    }
    return held;
}

// The scale of the chart holds still through slow frames, and follows a game that turns slow or quick
static void scale_checked(void)
{
    static Reddo2dProfile s_frames[REDDO_GAME_EDITOR_SAMPLES];
    GameProfileRing ring = {.frame = s_frames};
    check_that((game_profile_typical(&ring, ROW_FRAME) == 0ULL) && (game_profile_top(0ULL, 0ULL) == 0ULL),
               "a ring with no frame has no scale");
    const unsigned long long steady = top_after(s_frames, &ring, 0ULL, 600000ULL, REDDO_GAME_EDITOR_SAMPLES);
    check_that(steady == 1200000ULL, "a typical frame fills half of the chart");
    unsigned long long top = top_after(s_frames, &ring, steady, 9000000ULL, 1u);
    check_that(top == steady, "a slow frame that comes in leaves the scale");
    top = top_after(s_frames, &ring, top, 600000ULL, REDDO_GAME_EDITOR_SAMPLES);
    check_that(top == steady, "a slow frame that goes out leaves the scale");
    top = top_after(s_frames, &ring, top, 800000ULL, REDDO_GAME_EDITOR_SAMPLES);
    top = top_after(s_frames, &ring, top, 400000ULL, REDDO_GAME_EDITOR_SAMPLES);
    check_that(top == steady, "a game a little slower or quicker leaves the scale");
    top = top_after(s_frames, &ring, top, 6000000ULL, REDDO_GAME_EDITOR_SAMPLES);
    check_that(top == 12000000ULL, "a game that turns slow takes a new scale");
    top = top_after(s_frames, &ring, top, 600000ULL, REDDO_GAME_EDITOR_SAMPLES);
    check_that(top == steady, "a game that turns quick takes its scale back");
    top = top_after(s_frames, &ring, 0ULL, 0ULL, REDDO_GAME_EDITOR_SAMPLES);
    top = top_after(s_frames, &ring, top, 500000ULL, 1u);
    check_that(top == 1000000ULL, "a step that few frames have takes its scale from them");
}

// The chart of the commands drawn in the view. Their count stays, and thus each bar fills half of the chart
static void chart_checked(Work *work, const WindowFrame *frame, Raster *raster, const Palette *palette)
{
    ReddoGameEditorShown shown;
    (void)EMBED_CALL(reddo_game_editor.row_pressed, ReddoGameEditorCfg, .index = ROW_COMMANDS);
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = work, .frame = frame, .raster = raster, .palette = palette);
    shown_read(frame, &shown);
    // the frame covers the Scene, and each place of the check lies inside the raster
    const int left = panel_body(frame, REDDO_PANEL_SCENE).x;
    const int top = panel_body(frame, REDDO_PANEL_SCENE).y;
    const int right = left + (int)shown.width - 1;
    const int foot = top + (int)shown.height - 1;
    // a row inside the bar, near its head, and a row over the bar
    const int head = foot - ((int)shown.height / 8) + 3;
    const int over = foot - ((int)shown.height / 8) - 3;
    const Color first = raster->pixels[((unsigned int)head * raster->width) + (unsigned int)right];
    const Color last = raster->pixels[((unsigned int)foot * raster->width) + (unsigned int)right];
    const Color above = raster->pixels[((unsigned int)over * raster->width) + (unsigned int)right];
    const Color empty = raster->pixels[((unsigned int)foot * raster->width) + (unsigned int)left];
    check_that((first == palette->link) && (last == palette->link) && (above == palette->well) &&
                   (empty == palette->well),
               "the chart stands at the foot of the frame, with the last frame at its right");
    (void)EMBED_CALL(reddo_game_editor.row_pressed, ReddoGameEditorCfg, .index = ROW_COMMANDS);
}

// The steps of the editor of the view `key` until the world moves, with what it then shows. 1 where it moved
static int world_moves(const WindowFrame *frame, const char *key, const char *path, ReddoGameEditorShown *shown)
{
    int moved = 0;
    for (unsigned int wait = 0u; (wait < WAITS) && !moved; wait += 1u)
    {
        platform_paused(WAIT_MS);
        moved = EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path);
    }
    shown_read(frame, shown);
    return moved;
}

// 1 where the middle row of the frame is not that of the world as it begins
static int middle_moved(const ReddoGameEditorShown *shown)
{
    return middle_read(shown, s_moved) &&
           (memor.cmp(&(MemoriaCfg){.src = s_begun,
                                    .other = s_moved,
                                    .bytes = (unsigned int)shown->view.width * EMBED_SIZEOF(Color)}) != 0);
}

// Play, Pause and Step of a game, with the world as it begins before and after
static void play_checked(const WindowFrame *frame, const char *key, const char *path)
{
    ReddoGameEditorShown shown;
    check_that((command_run("reddo-step") == 1) &&
                   !EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL),
               "with no play, Step owes no step");
    check_that((command_run("reddo-play") == 1) &&
                   EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL),
               "Play plays the game");
    (void)EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path);
    // The frame stands between the last two steps, and after one step it can still show the start. After two it cannot
    const int moved = world_moves(frame, key, path, &shown) && world_moves(frame, key, path, &shown);
    check_that(moved && (shown.playing != 0u) && (shown.profiling == 0u) && middle_moved(&shown),
               "the world of a game that plays moves, with no profiler");
    ReddoGameEditorHandle hero = {0};
    (void)EMBED_CALL(reddo_game_editor.handle, ReddoGameEditorCfg, .index = 0u, .handle_out = &hero);
    check_that(EMBED_CALL(reddo_game_editor.pressed, ReddoGameEditorCfg, .x = hero.x, .y = hero.y),
               "a press on the frame takes the handle at its place in the world");
    reddo_game_editor.released(&(ReddoGameEditorCfg){.key = key});
    // a press on the corner of the frame, far from each handle, selects the room again
    (void)EMBED_CALL(reddo_game_editor.pressed, ReddoGameEditorCfg, .x = 0, .y = 0);
    reddo_game_editor.released(&(ReddoGameEditorCfg){.key = key});
    check_that((command_run("reddo-pause") == 1) &&
                   EMBED_CALL(reddo_game_play.playing, ReddoGameEditorCfg, .key = EMBED_NULL) &&
                   !EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL),
               "Pause holds the play");
    platform_paused(50ULL);
    check_that(!EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path),
               "the world stays still while the pause is on");
    check_that((command_run("reddo-step") == 1) &&
                   EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path) &&
                   !EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path),
               "Step moves the world by one step, and the pause stays on");
    check_that((command_run("reddo-pause") == 1) && world_moves(frame, key, path, &shown),
               "Pause again lets the world go on");
    check_that((command_run("reddo-profiler") == 1) && (command_run("reddo-profiler") == 1) &&
                   EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL),
               "the profiler opened and closed while the game plays leaves the play");
    check_that((command_run("reddo-play") == 1) &&
                   !EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL) &&
                   EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path),
               "Play again ends the play, and the world begins again");
    shown_read(frame, &shown);
    check_that((shown.playing == 0u) && !middle_moved(&shown), "the editor shows the world as it begins");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_that(EMBED_CALL(window_block_size.init, BlockSizeCfg, .pages = window_block_pages(),
                          .width = CHECK_MONITOR_WIDTH, .height = CHECK_MONITOR_HEIGHT),
               "the block is reserved for the monitor");
    char error_text[ERR_MSG_MAX_LEN];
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
    WindowFrame frame = {0};
    EMBED_CALL(frame_scale.layout, FrameScaleCfg, .frame = &frame, .width = 1440u, .height = 920u, .scale = 100);
    Raster raster;
    check_that(EMBED_CALL(block_raster.init, BlockRasterCfg, .raster = &raster, .width = 1440u, .height = 920u),
               "the raster is taken");
    check_folder("game_profile_tree", s_root);
    char room[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room", .joined = room);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = room);
    file_written("room/profile.game", s_game);
    file_written("room/dot.skeleton", s_skeleton);
    char key[NAME_MAX_LEN];
    check_that(EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = s_root, .path = "room/profile.game", .key_out = key,
                          .err_msg = &why),
               "the view of the game opens");
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room/profile.game", .joined = path);
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = key) &&
                   EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path),
               "the editor opens and reads the game");
    Work work;
    EMBED_CALL(window_work.init, WorkCfg, .work = &work);
    EMBED_CALL(window_work.open, WorkCfg, .work = &work, .table = reddo_gameview_work_table(), .frame = &frame);
    // the first draw gives the frame the color of its ground
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = &work, .frame = &frame, .raster = &raster, .palette = palette);
    ReddoGameEditorShown shown;
    shown_read(&frame, &shown);
    const unsigned int keys = shown.rows;
    check_that((shown.framed != 0u) && (shown.profiling == 0u) && middle_read(&shown, s_begun),
               "the editor shows the world as it begins, with no profiler");
    platform_paused(50ULL);
    check_that(!EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path) &&
                   !EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL),
               "the world stays still while no profiler is open");
    s_reddo.game = 1;
    play_checked(&frame, key, path);
    check_that(command_run("reddo-profiler") == 1, "the command opens the profiler");
    // the start of the chrome gives the strip its panes, and this check starts none
    s_reddo.chrome.side_menu.panes = &s_reddo_panes;
    EMBED_CALL(reddo_tools_lit, ReddoCfg, .reddo = &s_reddo);
    check_that((s_reddo.chrome.side_menu.window_lit == (1u << REDDO_GAME_TOOL_PROFILER)) &&
                   EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL),
               "the strip lights the tool while the profiler is open, and each refresh can owe a step");
    shown_read(&frame, &shown);
    check_that((shown.profiling != 0u) && (shown.rows == ROWS) && (shown.samples == 0u) &&
                   (shown.profile_row == REDDO_GAME_EDITOR_NONE),
               "the profiler opens with a row for each time and each count, and no frame");
    frames_waited(&frame, key, path, &shown);
    check_that((shown.samples >= FRAMES) && middle_read(&shown, s_moved) &&
                   (memor.cmp(&(MemoriaCfg){.src = s_begun,
                                            .other = s_moved,
                                            .bytes = (unsigned int)shown.view.width * EMBED_SIZEOF(Color)}) != 0),
               "the world steps while the profiler is open, and each frame is kept");
    rows_checked(&frame);
    scale_checked();
    chart_checked(&work, &frame, &raster, palette);
    // the scale is far inside an int
    check_that(!EMBED_CALL(reddo_game_editor.pressed, ReddoGameEditorCfg, .x = shown.view.x + (172 * (int)shown.scale),
                           .y = shown.view.y + (100 * (int)shown.scale)),
               "a press on the frame takes no handle while the profiler is open");
    check_that(command_run("reddo-batching") == 1, "the command opens the light batches");
    shown_read(&frame, &shown);
    check_that((shown.batching != 0u) && (shown.profiling == 0u) &&
                   !EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL),
               "the light batches close the profiler");
    check_that(command_run("reddo-profiler") == 1, "the command opens the profiler again");
    shown_read(&frame, &shown);
    check_that((shown.batching == 0u) && (shown.profiling != 0u) && (shown.samples == 0u),
               "the profiler closes the light batches, and begins with no frame");
    frames_waited(&frame, key, path, &shown);
    check_that(command_run("reddo-profiler") == 1, "the command again closes the profiler");
    check_that(EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path),
               "the game begins again");
    shown_read(&frame, &shown);
    check_that((shown.profiling == 0u) && (shown.rows == keys) && middle_read(&shown, s_moved) &&
                   (memor.cmp(&(MemoriaCfg){.src = s_begun,
                                            .other = s_moved,
                                            .bytes = (unsigned int)shown.view.width * EMBED_SIZEOF(Color)}) == 0),
               "the editor shows the keys again and the world as it begins");
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = key);
    return check_ended();
}
