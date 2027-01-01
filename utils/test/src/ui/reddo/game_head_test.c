// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_head_test.c: the rows of the head of a game in the game editor, on a tree of its own. The game gives blend
// style 1 and the HDR emulation scale, and no other head statement.
//
// With no selection, the inspector shows the rows of the line of each given head statement. It shows one empty row for
// each head statement that no line gives. Enter on such a row writes its line after the statement `game`, and one undo
// takes the line back. The last row is the Current Pixel Ratio, which takes no edit
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/game/game_hierarchy.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_text.h"
#include "../../../../../ui/reddo/view/gameview.h"
#include "../../../../../ui/reddo/view/viewpanels.h"
#include "../../check/check.h"
#include "game_pool_check.h"
#include "program/command_line/commands.h"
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

static char s_root[PATH_MAX_LEN];

// a room of 32 by 24 under a white global light, with blend style 1 and an HDR emulation scale of 2
static const char s_game[] = "game head\n"
                             "view 32 24\n"
                             "blend_style 1 additive\n"
                             "hdr_emulation_scale 2\n"
                             "light sun global color ffffff intensity 1\n";

// the file `relative` of the tree written with `text`
static void file_written(const char *relative, const char *text)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = relative, .joined = path);
    check_that(EMBED_CALL(query_path_bytes_size_internal.file_write, QueryPathBytesSizeCtx, .path = path, .bytes = text,
                          .size = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = 1ULL << 20u})),
               relative);
}

// the editor of the view `key` stepped. 1 where the frame or the refusal changed
static int editor_stepped(const char *key)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room/head.game", .joined = path);
    return EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path);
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

// what the editor shows for the room of the frame of the view of `frame`
static void shown_read(const WindowFrame *frame, ReddoGameEditorShown *shown)
{
    const WorkCfg work = {.frame = frame, .rect = frame->editor};
    (void)gameview_laid(&work, shown);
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

// whether the text of the view `key` holds `lines`. The text clears first. Thus no text of an earlier read stays past
// the end of this one
static int view_holds(const char *key, const char *lines)
{
    char text[1024];
    memor.set(&(MemoriaCfg){.dst = text, .val = 0, .bytes = EMBED_SIZEOF(text)});
    (void)EMBED_CALL(reddo_text.whole, ReddoTextCfg, .key = key, .each = text_copied, .context = text);
    const embed_word length = cellul.len(&(CatenaFinitaCfg){.src = lines, .cap = EMBED_SIZEOF(text)});
    return cellul.has(&(CatenaFinitaCfg){
        .src = text, .cap = EMBED_SIZEOF(text), .other = lines, .other_cap = length + 1u, .other_len = length});
}

// One undo of the view `key`. 1 where the view took it
static int undone(const char *key)
{
    char why[ERR_MSG_MAX_LEN];
    VerbaLinea err_msg = mmgr_line_over(why, EMBED_SIZEOF(why));
    return EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = key, .name = "undo", .err_msg = &err_msg);
}

// whether the row `index` of the inspector has the key `name` and the value `value`, and whether the line gives it
static int row_holds(unsigned int index, const char *name, const char *value, unsigned int given)
{
    ReddoGameEditorRow row;
    const embed_word length = cellul.len(&(CatenaFinitaCfg){.src = value, .cap = REDDO_GAME_EDITOR_VALUE_BYTES});
    return EMBED_CALL(reddo_game_editor.inspected, ReddoGameEditorCfg, .index = index, .row_out = &row) &&
           cellul.eq(&(CatenaFinitaCfg){.src = row.key, .other = name, .cap = REDDO_GAME_EDITOR_VALUE_BYTES}) &&
           (row.length == length) && (row.given == given) &&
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

// The rows of the head before an edit. Blend style 1 shows the four keys of its line, and the HDR emulation scale
// shows its one key. Each other head statement shows one empty row
static void head_checked(const WindowFrame *frame)
{
    ReddoGameEditorShown shown;
    shown_read(frame, &shown);
    check_that((shown.selected == REDDO_GAME_EDITOR_NONE) && (shown.rows == 13u),
               "with no selection the inspector shows the rows of the head");
    check_that(row_holds(0u, "blend_style 0", "", 0u) && row_holds(5u, "blend_style 2", "", 0u) &&
                   row_holds(6u, "blend_style 3", "", 0u) && row_holds(8u, "light_render_scale", "", 0u),
               "a head statement that no line gives shows one empty row");
    check_that(row_holds(1u, "index", "1", 1u) && row_holds(2u, "mode", "additive", 1u) &&
                   row_holds(3u, "mask", "", 0u) && row_holds(4u, "inverted", "", 0u),
               "a given blend style shows the keys of its line");
    check_that(row_holds(7u, "scale", "2", 1u), "the given HDR emulation scale shows its value");
    check_that(row_holds(9u, "crop_frame", "", 0u) && row_holds(10u, "grid_snapping", "", 0u) &&
                   row_holds(11u, "filter_mode", "", 0u),
               "the statements of the camera come after the light render scale");
    char scale[16];
    VerbaLinea text = mmgr_line_over(scale, EMBED_SIZEOF(scale));
    mmgr_line_decimal(&text, shown.scale, 1u);
    (void)mmgr_line_finish(&text);
    check_that((shown.scale > 1u) && row_holds(12u, "Current Pixel Ratio", scale, 0u),
               "the Current Pixel Ratio is the whole scale of the frame");
}

// Enter on the row of the crop writes its line. The line then has a section with the word of the statement as its head,
// and its mode as its one row
static void crop_checked(Work *work, const WindowFrame *frame, const char *key)
{
    row_pressed(work, frame, 9u);
    (void)text_sent(work, frame, "letterbox");
    check_that((key_sent(work, frame, "Enter") == (int)WORK_EDITED) &&
                   view_holds(key, "game head\ncrop_frame letterbox\nview 32 24\n") && editor_stepped(key),
               "Enter on the row of the crop writes its line");
    ReddoGameEditorShown shown;
    shown_read(frame, &shown);
    check_that((shown.rows == 13u) && row_holds(9u, "mode", "letterbox", 1u), "the given crop shows its mode");
    ReddoGameSectionLine line = {0};
    const unsigned int at = line_of(9u);
    check_that((at > 0u) &&
                   EMBED_CALL(reddo_game_sections.line, ReddoGameSectionsCfg, .at = at - 1u, .line_out = &line) &&
                   (line.head == 1u) && (line.length == 10u) &&
                   (memor.cmp(&(MemoriaCfg){.src = line.text, .other = "crop_frame", .bytes = 10u}) == 0),
               "the head of its section is the word of the statement alone");
    check_that(undone(key) && editor_stepped(key), "one undo takes the crop back");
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
    WindowFrame frame = {0};
    EMBED_CALL(frame_scale.layout, FrameScaleCfg, .frame = &frame, .width = 1440u, .height = 920u, .scale = 100);
    check_folder("game_head_tree", s_root);
    char room[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room", .joined = room);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = room);
    file_written("room/head.game", s_game);
    char key[NAME_MAX_LEN];
    char why_open_text[ERR_MSG_MAX_LEN];
    VerbaLinea why_open = mmgr_line_over(why_open_text, EMBED_SIZEOF(why_open_text));
    check_that(EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = s_root, .path = "room/head.game", .key_out = key,
                          .err_msg = &why_open),
               "the view of the game opens");
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = key) && editor_stepped(key),
               "the editor opens and reads the game");
    Work work;
    EMBED_CALL(window_work.init, WorkCfg, .work = &work);
    EMBED_CALL(window_work.open, WorkCfg, .work = &work, .table = reddo_gameview_work_table(), .frame = &frame);
    head_checked(&frame);
    row_pressed(&work, &frame, 5u);
    (void)text_sent(&work, &frame, "multiply");
    check_that((key_sent(&work, &frame, "Enter") == (int)WORK_EDITED) &&
                   view_holds(key, "game head\nblend_style 2 multiply\nview 32 24\n"),
               "Enter on the row of a blend style that no line gives writes its line after the statement game");
    ReddoGameEditorShown shown;
    check_that(editor_stepped(key), "the step reads the new blend style");
    shown_read(&frame, &shown);
    check_that((shown.rows == 16u) && row_holds(5u, "index", "2", 1u) && row_holds(6u, "mode", "multiply", 1u),
               "the new blend style shows the keys of its line");
    check_that(undone(key) && view_holds(key, "game head\nview 32 24\n") && editor_stepped(key),
               "one undo takes the line back");
    head_checked(&frame);
    crop_checked(&work, &frame, key);
    row_pressed(&work, &frame, 12u);
    shown_read(&frame, &shown);
    check_that((shown.editing == REDDO_GAME_EDITOR_NONE) && !text_sent(&work, &frame, "2"),
               "the Current Pixel Ratio takes no edit");
    row_pressed(&work, &frame, 8u);
    check_that(key_sent(&work, &frame, "Enter") == (int)WORK_TAKEN,
               "an empty field on a head statement that no line gives writes nothing");
    (void)key_sent(&work, &frame, "Escape");
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = key);
    shown_read(&frame, &shown);
    check_that(shown.rows == 0u, "a close clears the rows of the head");
    return check_ended();
}
