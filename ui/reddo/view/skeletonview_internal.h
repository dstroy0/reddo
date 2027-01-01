// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_internal.h: the layout of the skeleton editor and the helpers that its five files share. The layout and
// the input are in skeletonview.c, and the draw is in skeletonview_draw.c. The rows and the keys of the Dopesheet are
// in skeletonview_sheet.c. The Graph is in skeletonview_graph.c, and the edits of the keys of its plot are in
// skeletonview_plot.c
#ifndef GUI_WINDOW_SKELETONVIEW_INTERNAL_H
#define GUI_WINDOW_SKELETONVIEW_INTERNAL_H
#include "consoleview.h"
#include "skeletonview.h"
#include "viewpanels.h"

#include "../reddo_text.h"
#include "../skeleton/skeleton_editor.h"
#include "../skeleton/skeleton_editor_bone.h"
#include "../skeleton/skeleton_editor_keys.h"
#include "../skeleton/skeleton_editor_mesh.h"
#include "../skeleton/skeleton_editor_pane.h"
#include "../skeleton/skeleton_editor_tree.h"
#include "../skeleton/skeleton_size.h"
#include "base/arith/arith.h"
#include "graphics/raster/raster_smooth.h"
#include "window/icons.h"
#include "window/image.h"
#include "window/tree_rows.h"

_Static_assert(REDDO_SKELETONVIEW_FIELDS == REDDO_SKELETON_FIELDS, "the view has a part for each field of the bar");
_Static_assert(REDDO_SKELETONVIEW_CONTROLS == REDDO_SKELETON_EDITOR_CONTROLS,
               "the view shows each control of the playback of the editor");
_Static_assert((REDDO_SKELETONVIEW_ROWS + REDDO_SKELETON_EDITOR_TREE_ROWS < REDDO_SKELETONVIEW_SHEET) &&
                   (REDDO_SKELETONVIEW_NAMES + REDDO_SKELETON_EDITOR_SHEET_ROWS <= REDDO_SKELETONVIEW_MARKS) &&
                   (REDDO_SKELETONVIEW_MARKS + REDDO_SKELETON_EDITOR_SHEET_ROWS <= REDDO_SKELETONVIEW_KEYS) &&
                   (REDDO_SKELETONVIEW_KEYS + REDDO_SKELETON_EDITOR_SHEET_KEYS <= REDDO_SKELETONVIEW_DOTS) &&
                   (REDDO_SKELETONVIEW_DOTS + REDDO_SKELETON_GRAPH_ROWS <= REDDO_SKELETONVIEW_CURVES) &&
                   (REDDO_SKELETONVIEW_CURVES + REDDO_SKELETON_GRAPH_ROWS <= REDDO_SKELETONVIEW_PLOT) &&
                   (REDDO_SKELETONVIEW_PLOT_RULER < REDDO_SKELETONVIEW_PLOT_EDGES) &&
                   (REDDO_SKELETONVIEW_PLOT_EDGES + 2u <= REDDO_SKELETONVIEW_PLOT_BEFORE) &&
                   (REDDO_SKELETONVIEW_PLOT_BEFORE < REDDO_SKELETONVIEW_PLOT_KEYS) &&
                   (REDDO_SKELETONVIEW_PLOT_KEYS + REDDO_SKELETON_GRAPH_KEYS <= REDDO_SKELETONVIEW_PLOT_HANDLES),
               "the rows of the tree, the parts of the Dopesheet and the parts of the Graph stand apart");
_Static_assert((REDDO_SKELETONVIEW_PANE(REDDO_SKELETON_PANES) <= REDDO_SKELETONVIEW_ROW_BUTTONS) &&
                   (REDDO_SKELETONVIEW_DUPLICATE + REDDO_SKELETONVIEW_DUPLICATE_PARTS <=
                    REDDO_SKELETONVIEW_ROW_ARROWS) &&
                   (REDDO_SKELETONVIEW_ROW_CLIPS + 0x100000u <= REDDO_SKELETONVIEW_RESIZE) &&
                   (REDDO_SKELETON_EDITOR_TREE_ROWS < 0x100000u),
               "the key buttons of the tree stand past the panes, and its arrows past the pane of Duplicate");
_Static_assert((REDDO_SKELETONVIEW_TABS == 2u) && (REDDO_SKELETON_EDITOR_GRAPH == 1u),
               "the tabs of the view are the views of the foot of the editor, in their order");
_Static_assert((REDDO_SKELETONVIEW_CURVE_WORDS == 3u) && (REDDO2D_CURVE_LINEAR == 0u) &&
                   (REDDO2D_CURVE_STEPPED == 1u) && (REDDO2D_CURVE_BEZIER == 2u),
               "the curve buttons of the Graph are the curves of a key, in their order");
_Static_assert((REDDO_SKELETONVIEW_PRESET_WORDS == REDDO2D_DOPESHEET_PRESETS) && (REDDO2D_DOPESHEET_AUTOMATIC == 0u) &&
                   (REDDO2D_DOPESHEET_SEPARATE == 1u),
               "the preset buttons of the Graph are the presets of the Dopesheet, in their order");

// The words of the toolbar, the words of the mode switch, and the names of the icons of the controls of the playback.
// Then comes the word of Auto Key. Last come the words of the tabs, the words of the Graph, its curve buttons, and its
// preset buttons
static const char *const reddo_skeletonview_words[REDDO_SKELETONVIEW_WORDS] = {
    "skeleton.toolbar.rotate", "skeleton.toolbar.translate", "skeleton.toolbar.scale", "skeleton.toolbar.shear",
    "skeleton.toolbar.local",  "skeleton.toolbar.parent",    "skeleton.toolbar.world", "skeleton.toolbar.constrained"};
// the words of the mode switch, as Spine names its modes
static const char *const reddo_skeletonview_modes[REDDO_SKELETONVIEW_MODES] = {"skeleton.toolbar.setup",
                                                                               "skeleton.toolbar.animate"};
// the icons of the controls of the playback, in the order of REDDO_SKELETON_EDITOR_FIRST and on
static const char *const reddo_skeletonview_icons[REDDO_SKELETONVIEW_CONTROLS] = {
    "first", "previous", "reverse", "play", "next", "last", "refresh"};
// the word of Auto Key, as Spine names it
static const char reddo_skeletonview_auto[] = "skeleton.toolbar.auto-key";
// the word of the Pose tool, as Spine names it
static const char reddo_skeletonview_pose[] = "skeleton.toolbar.pose";
// the icons of the tools in the main toolbar: Rotate, Translate, Scale and Shear, then Pose, Create and Weights
static const char *const reddo_skeletonview_tool_icons[REDDO_SKELETONVIEW_TOOLS] = {"rotate", "move", "scale", "shear"};
#define REDDO_SKELETONVIEW_POSE_ICON "bone_ik"
#define REDDO_SKELETONVIEW_CREATE_ICON "plus"
#define REDDO_SKELETONVIEW_WEIGHTS_ICON "colors"
// the word of the Create tool, as Spine names it
static const char reddo_skeletonview_create[] = "skeleton.toolbar.create";
// the words of Compensation, as Spine names them, in the order of the bits of REDDO2D_COMPENSATE_*
static const char *const reddo_skeletonview_compensate[REDDO_SKELETONVIEW_COMPENSATE_WORDS] = {
    "skeleton.toolbar.images", "skeleton.toolbar.bones"};
// the pink of a deformed vertex in animate mode, as in Spine
#define REDDO_SKELETONVIEW_DEFORMED 0xffff69b4u
// 1 where the bits `bits_`, EMBED_NULL for none, hold the bit of the vertex `vertex_`
#define REDDO_SKELETONVIEW_VERTEX_BIT(bits_, vertex_)                                                                  \
    (((bits_) != EMBED_NULL) && ((((bits_)[(vertex_) / 64u] >> ((vertex_) % 64u)) & 1ULL) != 0ULL))
// the word that puts regions at whole and half pixels, as Spine names it
static const char reddo_skeletonview_pixels[] = "skeleton.toolbar.pixels";
// the word of the Weights tool in the toolbar, as Spine names it
#define REDDO_SKELETONVIEW_WEIGHTS_WORD "skeleton.toolbar.weights"
// the words of the tabs of the foot, and the words of the Graph, as Spine names them
static const char *const reddo_skeletonview_tabs[REDDO_SKELETONVIEW_TABS] = {"skeleton.foot.dopesheet",
                                                                             "skeleton.foot.graph"};
static const char *const reddo_skeletonview_plot_words[REDDO_SKELETONVIEW_PLOT_WORDS] = {"skeleton.foot.frame",
                                                                                         "skeleton.foot.auto"};
// the curve buttons of the Graph, as Spine names its curves, in the order of REDDO2D_CURVE_*
static const char *const reddo_skeletonview_curve_words[REDDO_SKELETONVIEW_CURVE_WORDS] = {
    "skeleton.foot.linear", "skeleton.foot.stepped", "skeleton.foot.bezier"};
// the preset buttons of the Graph, as Spine names them, in the order of REDDO2D_DOPESHEET_AUTOMATIC and on
static const char *const reddo_skeletonview_preset_words[REDDO_SKELETONVIEW_PRESET_WORDS] = {
    "skeleton.foot.automatic", "skeleton.foot.separate", "skeleton.foot.flat",
    "skeleton.foot.bounce",    "skeleton.foot.ease-out", "skeleton.foot.ease-in"};
// the axes buttons in the order of the bits of REDDO_SKELETON_GRAPH_LEFT_RIGHT and on, then Snapping
static const char *const reddo_skeletonview_snap_words[REDDO_SKELETONVIEW_SNAP_WORDS] = {
    "skeleton.foot.left-right", "skeleton.foot.up-down", "skeleton.foot.snapping"};
// the handle modes, in the order of the modes of the editor
static const char *const reddo_skeletonview_handle_words[REDDO_SKELETONVIEW_HANDLE_WORDS] = {"skeleton.foot.value",
                                                                                             "skeleton.foot.shape"};
// the modes of the Favor slider, as Spine names them, in the order of REDDO_SKELETON_FAVOR_*
static const char *const reddo_skeletonview_favor_words[REDDO_SKELETONVIEW_FAVOR_WORDS] = {
    "skeleton.favor.favor",       "skeleton.favor.blend",         "skeleton.favor.shift",
    "skeleton.favor.linear",      "skeleton.favor.average-curve", "skeleton.favor.average-frame",
    "skeleton.favor.average-all", "skeleton.favor.default",       "skeleton.favor.setup",
    "skeleton.favor.store"};
// the words after the lock, as Spine names them
static const char *const reddo_skeletonview_lock_words[REDDO_SKELETONVIEW_LOCK_WORDS] = {
    "skeleton.foot.refresh", "skeleton.foot.select", "skeleton.foot.key-shown"};
static const char *const reddo_skeletonview_store_words[REDDO_SKELETONVIEW_STORE_WORDS] = {"skeleton.foot.store",
                                                                                           "skeleton.foot.swap"};
// the toggles of the bar of the Dopesheet, as Spine names them
static const char *const reddo_skeletonview_shift_words[REDDO_SKELETONVIEW_SHIFT_WORDS] = {
    "skeleton.foot.shift", "skeleton.foot.offset", "skeleton.foot.adjust"};
// the clipboard buttons of the bar of the Dopesheet, as Spine orders them
static const char *const reddo_skeletonview_clip_words[REDDO_SKELETONVIEW_CLIP_WORDS] = {
    "skeleton.foot.copy", "skeleton.foot.cut", "skeleton.foot.delete", "skeleton.foot.paste"};
// the buttons of the ends of the loop range, as Spine names them
static const char *const reddo_skeletonview_loop_words[REDDO_SKELETONVIEW_LOOP_WORDS] = {"skeleton.foot.loop-start",
                                                                                         "skeleton.foot.end"};

// The view laid out: the toolbar at the foot, each of its words, and the viewport over it. Then the box of the frame
// in the viewport and the pixels of one unit of the pose. The box is empty where nothing shows a frame. Then come the
// tree at the right, the height of its row, and the first row on show.
//
// Last come the words of the mode switch at the top left of the viewport, and the Dopesheet at the foot with its
// controls. The Dopesheet is empty in setup mode.
//
// The parts of the Dopesheet end the record. They are the strip of its controls, the ruler of its frames, and the
// column of the names of its rows. Then come the room of their keys under the ruler, and the pixels of one frame of
// the ruler.
//
// The key button of each tool and Auto Key end the record. Each is empty in setup mode.
//
// The tabs of the foot follow, then Frame and Auto of the Graph. Frame and Auto are empty where the Graph is not on
// show. The Graph takes the ruler, the names and the room of the keys of the Dopesheet. Last come the strip at the foot
// of the Graph and its curve buttons, each empty where the Graph is not on show.
//
// While Sync is on, `sheet` holds the half of the foot of the tab on show. `other` holds the half of the other view,
// and it is empty while Sync is off
typedef struct
{
    Rect bar;
    // 1 where the tools of the toolbar show their text labels beside their icons
    int labels;
    Rect words[REDDO_SKELETONVIEW_WORDS];
    Rect viewport;
    Rect box;
    float units;
    Rect tree;
    int row;
    int foot_row;
    unsigned int first;
    Rect modes[REDDO_SKELETONVIEW_MODES];
    // the warning at the top right of the viewport, empty with no problem
    Rect problems;
    Rect sheet;
    Rect other;
    Rect controls[REDDO_SKELETONVIEW_CONTROLS];
    Rect head;
    Rect ruler;
    Rect names;
    Rect keys;
    float step;
    float from;
    Rect keying[REDDO_SKELETONVIEW_TOOLS];
    Rect automatic;
    Rect compensating[REDDO_SKELETONVIEW_COMPENSATE_WORDS];
    Rect pixels;
    Rect posing;
    Rect creating;
    Rect weighing;
    Rect tabs[REDDO_SKELETONVIEW_TABS];
    Rect plotting[REDDO_SKELETONVIEW_PLOT_WORDS];
    Rect foot;
    Rect curving[REDDO_SKELETONVIEW_CURVE_WORDS];
    Rect shaping[REDDO_SKELETONVIEW_PRESET_WORDS];
    Rect snapping[REDDO_SKELETONVIEW_SNAP_WORDS];
    Rect handling[REDDO_SKELETONVIEW_HANDLE_WORDS];
    Rect storing[REDDO_SKELETONVIEW_STORE_WORDS];
    Rect favoring[3];
    Rect locking[REDDO_SKELETONVIEW_LOCK_WORDS + 1u];
    Rect filtering;
    Rect shifting[REDDO_SKELETONVIEW_SHIFT_WORDS];
    Rect clipping[REDDO_SKELETONVIEW_CLIP_WORDS];
    Rect current;
    Rect fields[REDDO_SKELETON_FIELDS];
    Rect looping[REDDO_SKELETONVIEW_LOOP_WORDS];
    Rect menu;
    Rect filters[REDDO_SKELETONVIEW_FILTER_WORDS];
    Rect panes[REDDO_SKELETON_PANES][REDDO_SKELETONVIEW_PANE_PARTS];
    ReddoViewPanels panels;
    Rect inspector;
    Rect properties_bar;
    Rect properties[REDDO_SKELETONVIEW_PROPERTY_WORDS];
    Rect path_tools[REDDO_SKELETONVIEW_PATH_TOOL_WORDS];
    Rect mesh_tools[REDDO_SKELETONVIEW_MESH_TOOL_WORDS];
    Rect mesh_traces[REDDO_SKELETONVIEW_TRACE_PARTS];
    Rect duplicate_parts[REDDO_SKELETONVIEW_DUPLICATE_PARTS];
    Rect resize_parts[REDDO_SKELETONVIEW_RESIZE_PARTS];
    Rect paste_parts[REDDO_SKELETONVIEW_PASTE_PARTS];
    Rect options[REDDO_SKELETONVIEW_OPTION_PARTS];
    Rect camera[REDDO_SKELETONVIEW_CAMERA_PARTS];
    Rect bone_keys[REDDO_SKELETONVIEW_BONE_PARTS];
    Rect bone_pane[REDDO_SKELETONVIEW_BONE_PANE_PARTS];
    Rect slot_keys[REDDO_SKELETONVIEW_SLOT_PARTS];
    Rect event[REDDO_SKELETON_EVENT_FIELDS];
    Rect constraint[REDDO_SKELETON_CONSTRAINT_ROWS * REDDO_SKELETONVIEW_CONSTRAINT_PARTS];
    Rect choose[REDDO_SKELETONVIEW_CHOOSE_WORDS];
    Rect split_parts[REDDO_SKELETONVIEW_SPLIT_PARTS];
    Rect tree_buttons[REDDO_SKELETONVIEW_TREE_BUTTON_COUNT + REDDO_SKELETON_RELATED_TYPES];
    Rect tree_bar[REDDO_SKELETONVIEW_TREE_BAR_PARTS];
    Rect tree_menu;
    Rect tree_filters[REDDO_SKELETONVIEW_TREE_FILTER_WORDS];
    Rect tree_search[REDDO_SKELETONVIEW_TREE_SEARCH_PARTS];
    Rect replace_parts[REDDO_SKELETONVIEW_REPLACE_PARTS];

    Rect tree_edit_parts[REDDO_SKELETONVIEW_TREE_EDIT_PARTS];
    Rect rulers[2];
    Rect values[REDDO_SKELETON_VALUES];
    // the breadcrumbs from the selected item up, with their rows of the tree and their count
    Rect crumbs[REDDO_SKELETON_CRUMBS + 1u];
    unsigned int crumb_rows[REDDO_SKELETON_CRUMBS + 1u];
    unsigned int crumb_count;
} SkeletonviewLaid;

// A check of a dialog: its name and its part of the dialog. Then come the place of its letter in the name and the bit
// of the letter, 0 for a check with no letter (skeletonview_checks.c)
typedef struct
{
    const char *name;
    unsigned int part;
    unsigned long long letter;
    unsigned int bit;
} SkeletonviewCheck;

// the checks of a dialog and their count, and the part of its first text box, 0 for none
#define REDDO_SKELETONVIEW_CHECKS REDDO_SKELETON_EXPORT_SHOWN
typedef struct
{
    SkeletonviewCheck checks[REDDO_SKELETONVIEW_CHECKS];
    unsigned int count;
    unsigned int box;
} SkeletonviewChecks;

typedef struct
{
    const WorkCfg *work;
    int pixels;
    const ReddoSkeletonEditorShown *shown;
    ReddoSkeletonEditorShown *shown_out;
    SkeletonviewLaid *laid_out;
    const SkeletonviewLaid *laid;
    unsigned int at;
    Rect rect;
    int x;
    int y;
    const char *text;
    unsigned long long length;
    Color color;
    float place;
    // the turn of an icon in degrees
    float turn;
    int start;
    unsigned long long lit;
    const char *key;
    unsigned long long line;
    const float *from;
    const float *to;
    // the bones of a pane with a pose of its own, EMBED_NULL for those of the viewport
    const Reddo2dBakeBone *bones_read;
    // the checks of a dialog, and the rectangles of its parts
    SkeletonviewChecks *checks;
    const Rect *from_parts;
    // 1 for a name in one color, with its color tags left out
    int plain;
} SkeletonviewCtx;

// The `length` bytes of the name `text` drawn from `x` in `color`, its baseline centered in `rect`. Each color tag of
// the name colors the text after it, and shows no text. Then the width of such a name in pixels (skeletonview_name.c)
void skeletonview_name_draw(const SkeletonviewCtx *args);
int skeletonview_name_width(const SkeletonviewCtx *args);

// the check `name` at the part `part` of its dialog, put after the others of `list`. A full list takes no more
EMBED_INLINE void skeletonview_check_put(SkeletonviewChecks *list, const char *name, unsigned int part)
{
    if (list->count < REDDO_SKELETONVIEW_CHECKS)
    {
        list->checks[list->count] = (SkeletonviewCheck){.name = name, .part = part};
        list->count += 1u;
    }
}

// The button at the right end of the row `rect` of the tree, the key button of a deform or the dot of a skin. It is a
// square inside the row, in by a sixth of its height
EMBED_INLINE Rect skeletonview_row_key(const SkeletonviewCtx *args)
{
    const Rect row = args->rect;
    const int inset = row.height / 6;
    const int side = row.height - (2 * inset);
    return (Rect){row.x + row.width - side - (2 * inset), row.y + inset, side, side};
}

// The paperclip icon or the visibility dot of the row `rect` of the tree, a square at the left of the button of the row
EMBED_INLINE Rect skeletonview_row_clip(const SkeletonviewCtx *args)
{
    const Rect button = EMBED_CALL(skeletonview_row_key, SkeletonviewCtx, .rect = args->rect);
    return (Rect){button.x - button.width - (button.width / 3), button.y, button.width, button.height};
}

// `pixels` of the page at the frame's scale
EMBED_INLINE int skeletonview_scaled(const SkeletonviewCtx *args)
{
    return EMBED_CALL(window_frame_pixels.scale, FramePixelsCfg, .pixels = args->pixels,
                      .scale = args->work->frame->scale);
}

// An image of the skeleton drawn by `draw`, with the settings Smoothing, Anisotropic filtering and Keep edges. With
// Pixel grid on, each pixel of the image shows as it is
EMBED_INLINE void skeletonview_image_draw(WindowImageCfg draw)
{
    const int grid =
        EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_PIXEL_GRID);
    draw.smoothing = grid ? 0u
                          : RASTER_SMOOTHED(EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg,
                                                       .at = REDDO_SKELETON_SIZE_SMOOTHING));
    draw.means =
        EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_ANISOTROPIC);
    draw.keeps_edges =
        EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_EDGES);
    window_image.draw(&draw);
}

// the setting Bone scale, 1 at 100 percent
EMBED_INLINE float skeletonview_bone_scale(void)
{
    // a percent of a few hundred is exact in a float
    return (float)EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_BONE) / 100.0f;
}

// `pixels` of a bone in the viewport, at the frame's scale and at Bone scale. The answer is 1 at least
EMBED_INLINE int skeletonview_bone_scaled(const SkeletonviewCtx *args)
{
    const int whole = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = args->pixels);
    // a few pixels at four times their size stay far inside an int
    const int sized = (int)(((float)whole * skeletonview_bone_scale()) + 0.5f);
    return (sized > 0) ? sized : 1;
}

// the text size of the toolbar at the frame's scale
EMBED_INLINE unsigned int skeletonview_size(const SkeletonviewCtx *args)
{
    // a text size is far inside an int and stays positive at any scale
    return (unsigned int)EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work,
                                    .pixels = (int)REDDO_SKELETONVIEW_TEXT_SIZE);
}

// The most bytes of a word of the view, those of the longest name of a skeleton
#define SKELETONVIEW_WORD_BYTES REDDO2D_CHAIN_BYTES

// the bytes of the word `text`, SKELETONVIEW_WORD_BYTES at most
EMBED_INLINE unsigned long long skeletonview_word_length(const SkeletonviewCtx *args)
{
    return cellul.len(&(CatenaFinitaCfg){.src = args->text, .cap = SKELETONVIEW_WORD_BYTES});
}

// `rect` filled with `color`, no further than the view
EMBED_INLINE void skeletonview_fill(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = work->raster,
               .rect = EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = args->rect, .other = work->rect),
               .color = args->color);
}

// the way that a depth of the tree steps in, by Tree indentation
EMBED_INLINE int skeletonview_indent(const SkeletonviewCtx *args)
{
    // an indentation is a few pixels, far inside an int
    return EMBED_CALL(
        skeletonview_scaled, SkeletonviewCtx, .work = args->work,
        .pixels = (int)EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_INDENT));
}

// The box of the arrow of the row `rect` of the tree at the depth `at`, as the tree of tabvla steps it in
// (ui/gui/src/explorer.c). The name of the row starts at its right
EMBED_INLINE Rect skeletonview_row_arrow(const SkeletonviewCtx *args)
{
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = TREE_ROW_PAD);
    const int guide = EMBED_CALL(skeletonview_indent, SkeletonviewCtx, .work = args->work);
    const int twisty =
        EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = REDDO_SKELETONVIEW_TWISTY);
    // a depth is REDDO_SKELETON_EDITOR_TREE_DEEPEST at most
    return (Rect){args->rect.x + pad + ((int)args->at * guide), args->rect.y, twisty, args->rect.height};
}

// `rect` filled with the surface color inside a line of the line color, as a menu or a pane stands over the view
EMBED_INLINE void skeletonview_panel_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const Palette *const palette = work->palette;
    const Rect edge = args->rect;
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = edge, .color = palette->surface);
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = (Rect){edge.x, edge.y, edge.width, 1},
               .color = palette->line);
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work,
               .rect = (Rect){edge.x, edge.y + edge.height - 1, edge.width, 1}, .color = palette->line);
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = (Rect){edge.x, edge.y, 1, edge.height},
               .color = palette->line);
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work,
               .rect = (Rect){edge.x + edge.width - 1, edge.y, 1, edge.height}, .color = palette->line);
}

// `length` bytes of `text` drawn from `x` in the interface face, its baseline centered in `rect`
EMBED_INLINE void skeletonview_text(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const unsigned int size = EMBED_CALL(skeletonview_size, SkeletonviewCtx, .work = work);
    (void)EMBED_CALL(glyphs_face_size.text_draw, GlyphsFaceSizeCfg, .raster = work->raster, .face = FACE_HEAD,
                     .size = size, .x_f32 = (float)args->x,
                     .y = EMBED_CALL(glyphs_face.baseline, GlyphsFaceCfg, .face = FACE_HEAD, .size = size,
                                     .top = args->rect.y, .pixel_height = args->rect.height),
                     .text = args->text, .length = args->length, .color = args->color,
                     .clip =
                         EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = args->rect, .other = work->rect));
}

// Flip Viewport of Spine: 1 while the viewport shows the pose from its other side (skeletonview_flip.c). The view draws
// the pose as it does with no flip, and then turns its pixels over. The words over the pose stay as they are
int skeletonview_flip_on(void);
void skeletonview_flip_draw(const SkeletonviewCtx *args);
// the pixel `x` of the viewport, or the pixel that the flip puts there
EMBED_INLINE int skeletonview_flip_x(const SkeletonviewLaid *laid, int x)
{
    return skeletonview_flip_on() ? ((2 * laid->viewport.x) + laid->viewport.width - 1 - x) : x;
}

// The place x, y of the view in the units of the pose, and the reach of a press in those units. The reach of a press on
// a bone grows with Bone scale
typedef struct
{
    float x;
    float y;
    float grip;
    float bone_grip;
} SkeletonviewPlace;

EMBED_INLINE SkeletonviewPlace skeletonview_place(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const SkeletonviewLaid *const laid = args->laid;
    const float units = (laid->units > 0.0f) ? laid->units : 1.0f;
    // a place in the view and a reach are a few thousand pixels, far inside a float
    const float grip =
        (float)EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_GRIP) /
        units;
    const float bones = skeletonview_bone_scale();
    return (SkeletonviewPlace){(float)(skeletonview_flip_x(laid, work->x) - laid->box.x) / units,
                               (float)(work->y - laid->box.y) / units, grip, grip * ((bones > 1.0f) ? bones : 1.0f)};
}

// the place `place` of the pose in the pixels of the viewport, `start` the edge of the box
EMBED_INLINE int skeletonview_placed(const SkeletonviewCtx *args)
{
    // a place near the frame at its zoom is a few thousand pixels, far inside an int
    return args->start + (int)arith_round_f32(args->place * args->laid->units);
}

// The key button `rect` of the state `at`, REDDO_SKELETON_EDITOR_KEY_*: a square of half its side in its middle. It is
// green for no key, red for a key, and yellow for a change that no key holds. A button with no lit bone stands in the
// line color
EMBED_INLINE void skeletonview_key_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const Palette *const palette = work->palette;
    const Color colors[4] = {palette->line, palette->dot_up, palette->dot_failed, palette->dot_stopping};
    const int side = args->rect.width / 2;
    const int inset = (args->rect.width - side) / 2;
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work,
               .rect = (Rect){args->rect.x + inset, args->rect.y + inset, side, side}, .color = colors[args->at & 3u]);
}

// The box of a number or a text `rect` on the well's ground inside a line, with the `length` bytes at `text`. A box
// that is open, for `lit` 1, has a caret after its text, and shows the end of a text that is wider than the box. The
// text of an open box stands on the ground of the selection while it is whole as the selection
EMBED_INLINE void skeletonview_box_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const Palette *const palette = work->palette;
    const Rect rect = args->rect;
    if (rect.width <= 0)
    {
        return;
    }
    const int pad =
        EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD) / 2;
    const float wide = (EMBED_CALL(window_glyphs.ready, GlyphsCfg) && (args->length != 0ULL))
                           ? EMBED_CALL(glyphs_face_size.text_width, GlyphsFaceSizeCfg, .face = FACE_HEAD,
                                        .size = EMBED_CALL(skeletonview_size, SkeletonviewCtx, .work = work),
                                        .text = args->text, .length = args->length)
                           : 0.0f;
    // the width of a few digits is a few dozen pixels, far inside an int
    const int across = (int)arith_ceil_f32(wide);
    const Rect inside = {rect.x + 1, rect.y + 1, rect.width - 2, rect.height - 2};
    const int past = (across + (2 * pad)) - rect.width;
    const int left = rect.x + pad - (((args->lit != 0ULL) && (past > 0)) ? past : 0);
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = rect, .color = palette->line);
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = inside, .color = palette->well);
    if ((args->lit != 0ULL) && args->shown->field_selected && (args->length != 0ULL))
    {
        EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work,
                   .rect = EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = inside,
                                      .other = {left, inside.y, across, inside.height}),
                   .color = palette->selection);
    }
    EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = work, .rect = rect, .x = left, .text = args->text,
               .length = args->length, .color = palette->text);
    if (args->lit != 0ULL)
    {
        EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work,
                   .rect = (Rect){left + across, rect.y + pad, 1, rect.height - (2 * pad)}, .color = palette->text);
    }
}

// the width of the word `text` with its padding at each side
EMBED_INLINE int skeletonview_word_width(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    return EMBED_CALL(skeletonview_name_width, SkeletonviewCtx, .work = work, .text = args->text,
                      .length = EMBED_CALL(skeletonview_word_length, SkeletonviewCtx, .text = args->text)) +
           (2 * pad);
}

// a word on the ground of the selection where it is `lit`, and in the text color. Else in the second text color on no
// ground
EMBED_INLINE void skeletonview_word_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const Palette *const palette = work->palette;
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    if (args->lit != 0ULL)
    {
        EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = args->rect, .color = palette->selection);
    }
    EMBED_CALL(skeletonview_name_draw, SkeletonviewCtx, .work = work, .rect = args->rect, .x = args->rect.x + pad,
               .text = args->text, .length = EMBED_CALL(skeletonview_word_length, SkeletonviewCtx, .text = args->text),
               .color = (args->lit != 0ULL) ? palette->text : palette->text_2);
}

// The icon `text` drawn in the middle of the control `rect`, on the ground of the selection where it is `lit`. An empty
// `rect` draws nothing
EMBED_INLINE void skeletonview_control_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const Palette *const palette = work->palette;
    if (EMBED_CALL(glass_raster_rect.rect_empty, RasterRectCfg, .rect = args->rect))
    {
        return;
    }
    if (args->lit != 0ULL)
    {
        EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = args->rect, .color = palette->selection);
    }
    // an icon's side is far inside an int and stays positive at any scale
    const unsigned int icon = (unsigned int)EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work,
                                                       .pixels = (int)REDDO_SKELETONVIEW_ICON);
    const RasterMask *const mask_bits = (EMBED_CALL(window_icons.ready, IconsCfg))
                                            ? EMBED_CALL(window_icons.icon, IconsCfg, .name = args->text, .size = icon,
                                                         .stroke = ICON_STROKE * (float)icon / ICON_UNITS)
                                            : EMBED_NULL;
    if (mask_bits != EMBED_NULL)
    {
        // the icon's side is far inside what an int represents
        EMBED_CALL(raster_xy_color.mask_bits, RasterXYColorCfg, .raster = work->raster, .mask_bits = mask_bits,
                   .x = args->rect.x + ((args->rect.width - (int)icon) / 2),
                   .y = args->rect.y + ((args->rect.height - (int)icon) / 2),
                   .color = (args->lit != 0ULL) ? palette->text : palette->text_2, .clip = work->rect);
    }
}

// the cursor of the text of the view `key` put on the line `line`, from 1
EMBED_INLINE void skeletonview_cursor_put(const SkeletonviewCtx *args)
{
    (void)EMBED_CALL(reddo_text.placed, ReddoTextCfg, .key = args->key, .from = {args->line - 1ULL, 0ULL});
}

// the most pixels from the plot of the Graph that a place goes before it stops, far inside an int
#define SKELETONVIEW_PLOT_FAR 100000.0f

// the place across the plot of the Graph of the frame `place`
EMBED_INLINE int skeletonview_plot_x(const SkeletonviewCtx *args)
{
    const Rect plot = args->laid->keys;
    const float *const box = args->shown->plot;
    const float across = (box[2] > 0.0f) ? box[2] : 1.0f;
    const float x = (float)plot.x + (((args->place - box[0]) / across) * (float)plot.width);
    // a place past the plot stops SKELETONVIEW_PLOT_FAR pixels from it, far inside an int
    return (int)arith_round_f32(arith_min_f32(arith_max_f32(x, -SKELETONVIEW_PLOT_FAR), SKELETONVIEW_PLOT_FAR));
}

// the place down the plot of the Graph of the value `place`
EMBED_INLINE int skeletonview_plot_y(const SkeletonviewCtx *args)
{
    const Rect plot = args->laid->keys;
    const float *const box = args->shown->plot;
    const float up = (box[3] > 0.0f) ? box[3] : 1.0f;
    const float y = (float)(plot.y + plot.height) - (((args->place - box[1]) / up) * (float)plot.height);
    // a place past the plot stops SKELETONVIEW_PLOT_FAR pixels from it, far inside an int
    return (int)arith_round_f32(arith_min_f32(arith_max_f32(y, -SKELETONVIEW_PLOT_FAR), SKELETONVIEW_PLOT_FAR));
}

// the square of the distance in pixels from the pointer of `work` to the line between the places `from` and `to`
EMBED_INLINE float skeletonview_line_far(const WorkCfg *work, const float *from, const float *to)
{
    const float across = to[0] - from[0];
    const float down = to[1] - from[1];
    // a place of the pointer is a few thousand pixels, which a float holds
    const float over_x = (float)work->x - from[0];
    const float over_y = (float)work->y - from[1];
    const float length = (across * across) + (down * down);
    const float share =
        arith_clamp_f32(((over_x * across) + (over_y * down)) / ((length > 0.0f) ? length : 1.0f), 0.0f, 1.0f);
    const float far_x = over_x - (share * across);
    const float far_y = over_y - (share * down);
    return (far_x * far_x) + (far_y * far_y);
}

// the line from the frame and value `from` to `to` of the plot of the Graph, in `color`, clipped to the plot
EMBED_INLINE void skeletonview_plot_line_draw(const SkeletonviewCtx *args)
{
    EMBED_CALL(raster_color_x_0.line, RasterColorX0Cfg, .raster = args->work->raster,
               .x0 = EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                                .place = args->from[0]),
               .y0 = EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                                .place = args->from[1]),
               .x1 = EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                                .place = args->to[0]),
               .y1 = EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                                .place = args->to[1]),
               .color = args->color, .clip = args->laid->keys);
}

// A square of `pixels` pixels in the middle of the frame and the value `to` of the plot of the Graph, in `color`
EMBED_INLINE void skeletonview_plot_square_draw(const SkeletonviewCtx *args)
{
    const int x = EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                             .place = args->to[0]);
    const int y = EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                             .place = args->to[1]);
    const int side = args->pixels;
    EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = args->work->raster,
               .rect = EMBED_CALL(raster_one.rect_intersect, RasterOneCfg,
                                  .one = (Rect){x - (side / 2), y - (side / 2), side, side}, .other = args->laid->keys),
               .color = args->color);
}

// The arrow under frame 0 of the plot of the Graph: a square at the foot of the plot, at the right of frame 0. It
// is empty where it does not stand inside the plot
EMBED_INLINE Rect skeletonview_before_rect(const SkeletonviewCtx *args)
{
    const Rect plot = args->laid->keys;
    const int side =
        EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = (int)REDDO_SKELETONVIEW_ICON);
    const int x =
        EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = args->shown, .laid = args->laid, .place = 0.0f) + 1;
    const int inside = (x >= plot.x) && (x + side <= plot.x + plot.width) && (plot.height > side);
    return inside ? (Rect){x, plot.y + plot.height - side, side, side} : (Rect){0, 0, 0, 0};
}

// the frame of the plot of the Graph at the place `x`, and the value at the place `y`
typedef struct
{
    float frame;
    float value;
} SkeletonviewPlotPlace;

EMBED_INLINE SkeletonviewPlotPlace skeletonview_plot_place(const SkeletonviewCtx *args)
{
    const Rect plot = args->laid->keys;
    const float *const box = args->shown->plot;
    // a place in the view is a few thousand pixels, far inside a float
    const float across = (float)((plot.width > 0) ? plot.width : 1);
    const float down = (float)((plot.height > 0) ? plot.height : 1);
    return (SkeletonviewPlotPlace){box[0] + (((float)(args->x - plot.x) / across) * box[2]),
                                   box[1] + (((float)(plot.y + plot.height - args->y) / down) * box[3])};
}

// The words of the toolbar and of the mode switch laid out in a row. In animate mode a square key button follows each
// tool, and Auto Key follows the axes. The controls of the playback are squares in a row at the left of the
// Dopesheet. Each of those is empty in setup mode (skeletonview_buttons.c)
void skeletonview_rows_laid(const SkeletonviewCtx *args);
// The buttons of the strip at the foot of the Graph laid out in `laid_out`, from the left of the strip. Each is empty
// where the strip is not on show (skeletonview_buttons.c)
void skeletonview_strip_laid(const SkeletonviewCtx *args);
// 1 where `work` is on an edge of a kept box of the Dopesheet, with the edge put (skeletonview_boxes.c)
int skeletonview_boxes_hit(const SkeletonviewCtx *args);
// the kept boxes of the Dopesheet drawn, each with a bar at its left and its right edge (skeletonview_boxes.c)
void skeletonview_boxes_draw(const SkeletonviewCtx *args);
// The press of `work` in the viewport: on a bone, or in empty space with the Pose tool (skeletonview_bones.c)
unsigned int skeletonview_viewport_press(const SkeletonviewCtx *args);
// A double press in the viewport. With Ctrl on a deformed vertex of the selection in animate mode, it selects each
// deformed vertex. On another vertex it selects each undeformed one. Else it ends the selection. The answer is one of
// WORK_* (skeletonview_bones.c)
unsigned int skeletonview_viewport_twice(const SkeletonviewCtx *args);
// A press of the middle button in the viewport begins a box, also over a bone or an attachment. WORK_PASSED off the
// viewport (skeletonview_bones.c)
unsigned int skeletonview_viewport_boxed(const SkeletonviewCtx *args);
// 1 where a box of the bones follows the pointer of `work` (skeletonview_bones.c)
int skeletonview_bones_swept(const SkeletonviewCtx *args);
// The outlines of the frame on show drawn over it, each in the color of its attachment. The vertices of the selected
// outline draw over it (skeletonview_outlines.c)
void skeletonview_outlines_draw(const SkeletonviewCtx *args);
// 1 where the selection of `shown` has the attachment of the `slot` `at` (skeletonview_outlines.c)
int skeletonview_slot_picked(const SkeletonviewCtx *args);
// The line from the place `x0`, `y0` to the place `x1`, `y1` of the frame, in the color `color`
// (skeletonview_outlines.c)
void skeletonview_frame_line(const SkeletonviewCtx *args, float x0, float y0, float x1, float y1, Color color);
// The mark of the vertex `vertex` of `places`, a square `half` pixels to each side of it, in the color `color`
// (skeletonview_outlines.c)
void skeletonview_frame_mark(const SkeletonviewCtx *args, const float *places, unsigned int vertex, int half,
                             Color color);
// The words of Edit Mesh laid at the top of the viewport while it is on, and drawn. The options stand under the tools
// (skeletonview_mesh.c)
void skeletonview_mesh_laid(const SkeletonviewCtx *args);
void skeletonview_mesh_draw(const SkeletonviewCtx *args);
// The mesh of the outline `at` of the frame drawn over it: the selected mesh, or a mesh with Wireframe on
// (skeletonview_mesh.c)
void skeletonview_wire_draw(const SkeletonviewCtx *args, unsigned int at);
// the mesh of Edit Mesh drawn over the frame (skeletonview_mesh.c)
void skeletonview_mesh_edges_draw(const SkeletonviewCtx *args);
// A press on a word of Edit Mesh. WORK_PASSED for a press on another part (skeletonview_mesh.c)
unsigned int skeletonview_mesh_press(const SkeletonviewCtx *args);
// A press in the viewport while Edit Mesh is on. A press that finds nothing begins a box (skeletonview_mesh.c)
unsigned int skeletonview_mesh_viewport_press(const SkeletonviewCtx *args);
// The settings of Trace laid under the words of Edit Mesh while it is on, and drawn (skeletonview_trace.c)
void skeletonview_trace_laid(const SkeletonviewCtx *args);
void skeletonview_trace_draw(const SkeletonviewCtx *args);
// A press on a setting of Trace or on Refresh, and the move of the setting that a drag holds. WORK_PASSED for a press
// on another part, and for a move where the drag holds no setting (skeletonview_trace.c)
unsigned int skeletonview_trace_press(const SkeletonviewCtx *args);
unsigned int skeletonview_trace_dragged(const SkeletonviewCtx *args);

// A slider: its row, and the `length` bytes of its word and its value at `text`. Then comes the share of its value from
// 0 to 1, and 1 while a drag holds it. A slider whose number takes a typed text has the editor on show and its
// field. `word` counts the bytes before the number. `shown` is EMBED_NULL for another slider
typedef struct
{
    Rect rect;
    const char *text;
    embed_word length;
    float share;
    int held;
    const ReddoSkeletonEditorShown *shown;
    embed_word word;
    unsigned int field;
} SkeletonviewSlider;
// the share of the slider in the row `rect` at the place `x` across, from 0 to 1 (skeletonview_slider.c)
float skeletonview_slider_share(Rect rect, int x);
// A slider drawn: its text at the left half of its row, and its line with its knob at the right half. The knob is lit
// while a drag holds it. A row with no width draws nothing (skeletonview_slider.c)
void skeletonview_slider_draw(const WorkCfg *work, const SkeletonviewSlider *slider);
// The properties of the selected path laid at the foot of the tree, which gives up their room. Another selection lays
// none
void skeletonview_properties_laid(const SkeletonviewCtx *args);
// the properties of the selected path drawn, each lit while it is on
void skeletonview_properties_draw(const SkeletonviewCtx *args);
// A press on a property of the selected path turns it. WORK_PASSED for a press on another part
unsigned int skeletonview_properties_press(const SkeletonviewCtx *args);
// A press on the button `at` at the right of a row of the tree. It turns the key of a deform or the visibility dot of a
// skin. The skin icon of Spine picks the row of its record under the active skin
unsigned int skeletonview_row_button_press(const SkeletonviewCtx *args);
// The press on the row `at` of the tree. Set Parent and Add to Skin take it while one of them is on. Else it picks the
// row and puts the cursor on its statement
unsigned int skeletonview_row_press(const SkeletonviewCtx *args);
// The press on a name of the Dopesheet or of the Graph, whose item has its statement at the line `line`. It is the
// press on the row of the item in the tree, and Ctrl puts the item into the selection or out of it. The line 0 is
// Draw Order. WORK_PASSED where no row has the line (skeletonview_item.c)
unsigned int skeletonview_item_press(const SkeletonviewCtx *args);
// The press on the name of the row `at` of the view at the foot, whose item has its statement at the line `line`. The
// name of a bone holds its row for a drag, and its release selects the bone. Each other name selects its item at once
unsigned int skeletonview_item_held(const SkeletonviewCtx *args);
// The row of the hold moved with the pointer. 1, or 0 with no hold
int skeletonview_item_dragged(const SkeletonviewCtx *args);
// The end of the hold. A row that did not move selects its bone, as `skeletonview_item_press` does
void skeletonview_item_released(const SkeletonviewCtx *args);
// What a click in empty room of the view at the foot does at its release. It puts the frame under it on show in the
// Dopesheet or in the Graph, and it can end the selection of the keys
#define SKELETONVIEW_CLICK_SHEET 1u
#define SKELETONVIEW_CLICK_PLOT 2u
#define SKELETONVIEW_CLICK_DROPS 4u
// a press in empty room, whose release with no drag does the bits `does`, SKELETONVIEW_CLICK_* (skeletonview_click.c)
void skeletonview_click_held(const SkeletonviewCtx *args, unsigned int does);
// 1 while the press is still a click. A move past a few pixels makes it a drag
int skeletonview_click_still(const SkeletonviewCtx *args);
// the end of the press: a click does what its press asked for
void skeletonview_click_released(const SkeletonviewCtx *args);
// The press of the middle button on the row `at` of the tree. On a folder it selects the records in it, and a double
// press selects those of its folders too. WORK_PASSED for another row (skeletonview_outlines.c)
unsigned int skeletonview_row_middle_press(const SkeletonviewCtx *args);
// The tree shows the row of the bone at the cursor of the text `key`. A press in the viewport does this, as the
// Hierarchy of Unity shows a pick of the Scene. The closed rows over it open, and the tree scrolls to it where it is
// out of view (skeletonview_bones.c)
void skeletonview_row_revealed(const SkeletonviewCtx *args);
// The tree scrolled by the rows of the wheel, no further than its last row at its foot (skeletonview_bones.c)
void skeletonview_tree_scrolled(const SkeletonviewCtx *args);
// The bone or the vertex of the press dragged to the pointer. WORK_EDITED where its statement takes new values, else
// WORK_TAKEN (skeletonview_bones.c)
unsigned int skeletonview_bone_dragged(const SkeletonviewCtx *args);
// the paperclip icon `at` of REDDO_SKELETON_TREE_CLIP_* drawn in `rect` (skeletonview_outlines.c)
void skeletonview_clip_draw(const SkeletonviewCtx *args);
// the button `at` of REDDO_SKELETON_TREE_DOT_* drawn in `rect` at the right of a row of the tree
void skeletonview_dot_draw(const SkeletonviewCtx *args);
// What stands before the name of the row `at` of the tree, drawn at `x` in the second text color. A placeholder has the
// skin icon. The name of the skin of the row comes next with a slash after it, as Spine draws the path of a name. Then
// comes an ellipsis for the start of the name that Hide skin names leaves out. The answer is the place where the name
// of the row starts (skeletonview_outlines.c)
int skeletonview_row_skin_draw(const SkeletonviewCtx *args);
// The breadcrumbs of the selected item laid under the mode switch, after the mesh tools. Then come the search for the
// one under the pointer, which puts the part of its name tag, and their draw (skeletonview_crumbs.c)
void skeletonview_crumbs_laid(const SkeletonviewCtx *args);
int skeletonview_crumbs_hit(const SkeletonviewCtx *args);
void skeletonview_crumbs_draw(const SkeletonviewCtx *args);
// the tools of Edit Path laid at the top of the viewport while Edit Path is on (skeletonview_paths.c)
void skeletonview_paths_laid(const SkeletonviewCtx *args);
// the tools of Edit Path drawn while it is on, with the tool lit
void skeletonview_paths_draw(const SkeletonviewCtx *args);
// A press on a tool of Edit Path picks it. WORK_PASSED for a press on another part
unsigned int skeletonview_paths_press(const SkeletonviewCtx *args);
// A press in the viewport while Edit Path is on. It goes to the tool, and a press that finds nothing begins a box
unsigned int skeletonview_paths_viewport_press(const SkeletonviewCtx *args);
// the box of the bones drawn over the viewport, while a drag holds it (skeletonview_bones.c)
void skeletonview_bones_box_draw(const SkeletonviewCtx *args);
// The floating panes laid out in `laid_out`, each part empty where its pane is not open. Then comes the frame of the
// pane `at` for a content of the size of `rect`, with its ground, its title and its close mark put. That call answers
// with the place of the content (skeletonview_panes.c)
void skeletonview_panes_laid(const SkeletonviewCtx *args);
Rect skeletonview_pane_framed(const SkeletonviewCtx *args);
// The other calls of the floating panes. They find the part of a pane under the pointer, and take a press, a right
// press, the wheel and a move. The last draws the panes over each other part of the view but the Preferences. The press
// and the
// right press answer WORK_PASSED off the panes, and the others answer 1 where a pane has them (skeletonview_panes.c)
int skeletonview_panes_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_panes_press(const SkeletonviewCtx *args);
unsigned int skeletonview_panes_right_press(const SkeletonviewCtx *args);
int skeletonview_panes_wheel(const SkeletonviewCtx *args);
int skeletonview_panes_dragged(const SkeletonviewCtx *args);
void skeletonview_panes_draw(const SkeletonviewCtx *args);
// The dialogs that are no floating pane, with their numbers after those of the panes. Then the count of them all
#define REDDO_SKELETONVIEW_DIALOG_SPLIT REDDO_SKELETON_PANES
#define REDDO_SKELETONVIEW_DIALOG_REPLACE (REDDO_SKELETON_PANES + 1u)
#define REDDO_SKELETONVIEW_DIALOGS (REDDO_SKELETON_PANES + 2u)
// The key of `work` given to the dialog in front, WORK_PASSED for a key that is none of its own. Then a line under the
// letter of each check of the dialog `at`, whose parts are at `from_parts` (skeletonview_checks.c)
unsigned int skeletonview_checks_key(const SkeletonviewCtx *args);
void skeletonview_checks_draw(const SkeletonviewCtx *args);
// The checks of a dialog put into `checks`, with its first text box. Those of Export and of Pack Settings come first,
// then those of the texture pane `at`, of Split and of Find and replace. The last call puts the checks of the `count`
// settings `rows`, whose first part is `first`
void skeletonview_export_checks(const SkeletonviewCtx *args);
void skeletonview_pack_checks(const SkeletonviewCtx *args);
void skeletonview_texture_checks(const SkeletonviewCtx *args);
void skeletonview_split_checks(const SkeletonviewCtx *args);
void skeletonview_replace_checks(const SkeletonviewCtx *args);
void skeletonview_setting_checks(SkeletonviewChecks *list, const unsigned int *rows, unsigned int count,
                                 unsigned int first);
// The content of the open Mesh Tools laid out in `laid_out`. Then come the press on its part `at`, a drag of its
// sliders, and its draw (skeletonview_soft.c)
void skeletonview_soft_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_soft_press(const SkeletonviewCtx *args);
int skeletonview_soft_dragged(const SkeletonviewCtx *args);
void skeletonview_soft_draw(const SkeletonviewCtx *args);
// The content of the open Animations pane laid out in `laid_out`. Then come the press and the right press on its part
// `at`, the wheel over it, and its draw (skeletonview_lists.c)
void skeletonview_animations_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_animations_press(const SkeletonviewCtx *args);
unsigned int skeletonview_animations_right_press(const SkeletonviewCtx *args);
int skeletonview_animations_wheel(const SkeletonviewCtx *args);
void skeletonview_animations_draw(const SkeletonviewCtx *args);
// The same calls of the Skins pane, and the drag of a pinned skin among the pins (skeletonview_lists.c)
void skeletonview_skins_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_skins_press(const SkeletonviewCtx *args);
unsigned int skeletonview_skins_right_press(const SkeletonviewCtx *args);
int skeletonview_skins_wheel(const SkeletonviewCtx *args);
int skeletonview_skins_dragged(const SkeletonviewCtx *args);
void skeletonview_skins_draw(const SkeletonviewCtx *args);
// The content of the open Playback pane laid out in `laid_out`. Then come the press on its part `at`, a drag of its
// sliders, and its draw (skeletonview_playback.c)
void skeletonview_playback_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_playback_press(const SkeletonviewCtx *args);
int skeletonview_playback_dragged(const SkeletonviewCtx *args);
void skeletonview_playback_draw(const SkeletonviewCtx *args);
// The content of the open Color pane laid out in `laid_out`. Then come the press on its part `at`, a drag of its
// color and its draw. The press and the drag answer with WORK_* (skeletonview_tint.c)
void skeletonview_tint_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_tint_press(const SkeletonviewCtx *args);
unsigned int skeletonview_tint_moved(const SkeletonviewCtx *args);
void skeletonview_tint_draw(const SkeletonviewCtx *args);
// The open Export pane laid out in `laid_out` (skeletonview_export.c), a press on its part `at`, and its draw. Then
// come a press of the right button, the wheel, and a drag that the press holds. They go to the preview panel
// (skeletonview_export_preview.c)
void skeletonview_export_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_export_press(const SkeletonviewCtx *args);
void skeletonview_export_draw(const SkeletonviewCtx *args);
unsigned int skeletonview_export_right_press(const SkeletonviewCtx *args);
int skeletonview_export_wheel(const SkeletonviewCtx *args);
int skeletonview_export_dragged(const SkeletonviewCtx *args);
// The list of the names under the open field Animation or Skin of the Export pane, laid out in `laid_out`. Then come a
// press on its entry `at`, the wheel over it, and its draw. `started` puts the active name into a field with no text
// (skeletonview_export_names.c)
void skeletonview_export_names_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_export_names_press(const SkeletonviewCtx *args);
int skeletonview_export_names_wheel(const SkeletonviewCtx *args);
void skeletonview_export_names_started(const SkeletonviewCtx *args);
void skeletonview_export_names_draw(const SkeletonviewCtx *args);
// The number `at` of the settings put at the place of the pointer on its slider. Then come a press on the setting `at`
// of Export or of the texture packer, and its value drawn in `rect` (skeletonview_export.c)
void skeletonview_export_slid(const SkeletonviewCtx *args);
void skeletonview_setting_press(const SkeletonviewCtx *args);
void skeletonview_setting_draw(const SkeletonviewCtx *args);
// The width of the preview panel and its least height, 0 where it does not show. Then come its parts laid out inside
// `rect`, a press on its part `at`, REDDO_SKELETONVIEW_EXPORT_PREVIEW_*, and its draw (skeletonview_export_preview.c)
int skeletonview_export_preview_width(const SkeletonviewCtx *args);
int skeletonview_export_preview_height(const SkeletonviewCtx *args);
void skeletonview_export_preview_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_export_preview_press(const SkeletonviewCtx *args);
void skeletonview_export_preview_draw(const SkeletonviewCtx *args);
// The open Pack Settings pane laid out in `laid_out` (skeletonview_pack.c), a press on its part `at`, and its draw
void skeletonview_pack_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_pack_press(const SkeletonviewCtx *args);
void skeletonview_pack_draw(const SkeletonviewCtx *args);
// The Pack Settings pane opened over the settings of Export for an `at` of 0, and over those of the Texture Packer for
// 1. An open pane with those settings closes
void skeletonview_pack_turned(const SkeletonviewCtx *args);
// the box `rect` with `text`, or with the typed text of the field `at` while it is open
void skeletonview_typed_draw(const SkeletonviewCtx *args);
// The refusal of the last task in the row under the row `rect`, where it is of the dialog `at`
void skeletonview_refusal_draw(const SkeletonviewCtx *args);
// the Texture Packer pane, the Texture Unpacker pane and the Import PSD pane (skeletonview_texture.c)
void skeletonview_packer_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_packer_press(const SkeletonviewCtx *args);
void skeletonview_packer_draw(const SkeletonviewCtx *args);
void skeletonview_unpacker_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_unpacker_press(const SkeletonviewCtx *args);
void skeletonview_unpacker_draw(const SkeletonviewCtx *args);
void skeletonview_psd_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_psd_press(const SkeletonviewCtx *args);
void skeletonview_psd_draw(const SkeletonviewCtx *args);
// The open Timeline pane laid out in `laid_out` (skeletonview_timeline.c). Then come a press on its part `at`, and a
// press of the right button. The wheel, a drag that the press holds, and the draw follow
void skeletonview_timeline_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_timeline_press(const SkeletonviewCtx *args);
unsigned int skeletonview_timeline_right_press(const SkeletonviewCtx *args);
int skeletonview_timeline_wheel(const SkeletonviewCtx *args);
int skeletonview_timeline_dragged(const SkeletonviewCtx *args);
void skeletonview_timeline_draw(const SkeletonviewCtx *args);
// The parts that the Timeline pane and the Audio pane share, in the pane `at` (skeletonview_timeline.c). The first call
// lays them in the content `rect`: the controls at its top, the slider at its foot, and the ruler at the right. The
// next gives the ruler as that of a Dopesheet with no rows, into `laid_out`
void skeletonview_ruled_laid(const SkeletonviewCtx *args);
void skeletonview_ruled_port(const SkeletonviewCtx *args);
// A press on the part `at` of the pane `lit`. A press of the right button, the wheel and a drag in the pane `at` follow
unsigned int skeletonview_ruled_press(const SkeletonviewCtx *args);
unsigned int skeletonview_ruled_right_press(const SkeletonviewCtx *args);
int skeletonview_ruled_wheel(const SkeletonviewCtx *args);
int skeletonview_ruled_dragged(const SkeletonviewCtx *args);
// the parts drawn, with the ticks of the ruler in its top `pixels` pixels
void skeletonview_ruled_draw(const SkeletonviewCtx *args);
// The open Audio pane laid out in `laid_out` (skeletonview_audio.c). Then come a press on its part `at`, and a press of
// the right button. The wheel, a drag that the press holds, and the draw follow
void skeletonview_audio_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_audio_press(const SkeletonviewCtx *args);
unsigned int skeletonview_audio_right_press(const SkeletonviewCtx *args);
int skeletonview_audio_wheel(const SkeletonviewCtx *args);
int skeletonview_audio_dragged(const SkeletonviewCtx *args);
void skeletonview_audio_draw(const SkeletonviewCtx *args);
// a move of the pointer in a scrub on the ruler of the Dopesheet or of the Graph: 1, or 0 with no such scrub
int skeletonview_timeline_scrubbed(const SkeletonviewCtx *args);
// The marks of the keys on the ruler of `laid`, as in Spine. An orange diamond stands at each frame with a key, and an
// orange line at the last key. `placed` gives the pixel of the frame `at` across the ruler
void skeletonview_timeline_marks_draw(const SkeletonviewCtx *args, int (*placed)(const SkeletonviewCtx *args));
// The open Outline pane laid out in `laid_out` (skeletonview_outline.c). Then come a press on its part `at`, a press of
// the right button and the wheel. The drag of its slider or of its frame and its draw follow
void skeletonview_outline_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_outline_press(const SkeletonviewCtx *args);
unsigned int skeletonview_outline_right_press(const SkeletonviewCtx *args);
int skeletonview_outline_wheel(const SkeletonviewCtx *args);
int skeletonview_outline_dragged(const SkeletonviewCtx *args);
void skeletonview_outline_draw(const SkeletonviewCtx *args);
// The frame on show drawn in the box of `laid`, with the ghosts under it and over it where `at` is 1
// (skeletonview_draw.c)
void skeletonview_frame_draw(const SkeletonviewCtx *args);
// The open Metrics pane laid out in `laid_out`, a press on it, which does nothing, and its draw
// (skeletonview_metrics.c)
void skeletonview_metrics_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_metrics_press(const SkeletonviewCtx *args);
void skeletonview_metrics_draw(const SkeletonviewCtx *args);
// The open Problems pane laid out in `laid_out`. Then come the press on its part `at`, the wheel, and its draw
// (skeletonview_problems.c)
void skeletonview_problems_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_problems_press(const SkeletonviewCtx *args);
int skeletonview_problems_wheel(const SkeletonviewCtx *args);
void skeletonview_problems_draw(const SkeletonviewCtx *args);
// The icon of the constraint of the kind `at` at `x` of the row `rect`, or a warning for another record. The answer is
// the place after it (skeletonview_row_icon.c)
int skeletonview_record_icon_draw(const SkeletonviewCtx *args);
// The content of the open `Ghosting` pane laid out in `laid_out`. Then come the press on its part `at`, a drag of its
// sliders, and its draw (skeletonview_ghosts.c). The word of the way `way` of the select `look` follows. The last call
// draws the ghosts in the viewport, with `at` 0 under the skeleton and with `at` 1 over it
void skeletonview_ghosts_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_ghosts_press(const SkeletonviewCtx *args);
int skeletonview_ghosts_dragged(const SkeletonviewCtx *args);
void skeletonview_ghosts_draw(const SkeletonviewCtx *args);
const char *skeletonview_ghosts_way(unsigned int look, unsigned int way);
void skeletonview_ghosts_layer_draw(const SkeletonviewCtx *args);
// The rings of the size and of the feather in the viewport, while a drag holds a slider of Mesh Tools. Then comes the
// color of the vertex `at` of the selection. Its share of the soft selection puts it between dark blue and cyan, and a
// vertex with no share is gray. With the soft selection off the answer is `plain` (skeletonview_soft.c)
void skeletonview_soft_rings_draw(const SkeletonviewCtx *args);
Color skeletonview_soft_color(const SkeletonviewCtx *args, Color plain);
// a ring in the viewport round `middle` with the radius `radius` in the frame (skeletonview_soft.c)
void skeletonview_ring_draw(const SkeletonviewCtx *args, const float *middle, float radius, Color color);
// the content of the open Preview laid out in `laid_out` (skeletonview_preview.c)
void skeletonview_preview_laid(const SkeletonviewCtx *args);
// the press of `work` on the part `at` of the Preview, WORK_TAKEN (skeletonview_preview.c)
unsigned int skeletonview_preview_press(const SkeletonviewCtx *args);
// The right press of `work` on the part `at` of the Preview. WORK_CURSOR on an animation, else WORK_TAKEN
// (skeletonview_preview.c)
unsigned int skeletonview_preview_right_press(const SkeletonviewCtx *args);
// a press of the middle button on the part `at` of the Preview, WORK_PASSED off its track buttons
unsigned int skeletonview_preview_middle_press(const SkeletonviewCtx *args);
// 1 where the wheel of `work` turns over the list of animations of the Preview, which then scrolls
// (skeletonview_preview.c)
int skeletonview_preview_wheel(const SkeletonviewCtx *args);
// 1 where a drag of a slider of the Preview moved with the pointer of `work` (skeletonview_preview.c)
int skeletonview_preview_dragged(const SkeletonviewCtx *args);
// the content of the open Preview drawn (skeletonview_preview.c)
void skeletonview_preview_draw(const SkeletonviewCtx *args);
// The selection of a bone ended, as Space, Escape and a double press in the viewport of Spine end it. The cursor of the
// text goes to the statement of the active animation, or to the first line in setup mode (skeletonview_keys.c)
unsigned int skeletonview_deselected(const SkeletonviewCtx *args);
// The selection of `shown` ended, with the cursor of the text on that same statement (skeletonview_keys.c)
unsigned int skeletonview_selection_ended(const SkeletonviewCtx *args);
// The press of `work` on a button of the strip of the Graph given to the editor. A press on another part gives
// WORK_PASSED (skeletonview_buttons.c)
unsigned int skeletonview_strip_press(const SkeletonviewCtx *args);
// Delete and Backspace delete the selected keys of the Dopesheet. Ctrl+A selects the keys of the Dopesheet, or of the
// Graph where it is on show. Ctrl+Shift+L is Key shown. Ctrl+C, Ctrl+X and Ctrl+V are Copy, Cut and Paste of the
// keys. Escape stays over the view, and each other key passes on (skeletonview_keys.c)
unsigned int skeletonview_key(const WorkCfg *args);
// K keys each change that no key holds, as the hotkey of Spine does. The view takes other typed text and does
// nothing (skeletonview_keys.c)
unsigned int skeletonview_text_typed(const WorkCfg *args);
// The curve of the row `at` of the Graph in `color`, with the curve outside its keys as Repeat shows it
// (skeletonview_repeat.c)
void skeletonview_repeat_draw(const SkeletonviewCtx *args);
// The filter button laid before the lock, and the menu of the filters over the viewport while it is open. The lock
// moves after the button (skeletonview_filter.c)
void skeletonview_filter_laid(const SkeletonviewCtx *args);
// 1 where `work` is on the open menu of the filters, with its part put (skeletonview_filter.c)
int skeletonview_filter_hit(const SkeletonviewCtx *args);
// The press of `work` on the filter button or on its menu. A press elsewhere closes the menu and gives WORK_PASSED
// (skeletonview_filter.c)
unsigned int skeletonview_filter_press(const SkeletonviewCtx *args);
// the filter button drawn, and the menu of the filters over the rest where it is open (skeletonview_filter.c)
void skeletonview_filter_draw(const SkeletonviewCtx *args);
// the pane of Duplicate laid out where it is open, in the middle of the viewport (skeletonview_duplicate.c)
void skeletonview_duplicate_laid(const SkeletonviewCtx *args);
// 1 where `work` is on the open pane of Duplicate, with its part put (skeletonview_duplicate.c)
int skeletonview_duplicate_hit(const SkeletonviewCtx *args);
// The press of `work` on a part of the pane of Duplicate: an option turned, the new skin made, or the pane closed.
// WORK_PASSED for another part (skeletonview_duplicate.c)
unsigned int skeletonview_duplicate_press(const SkeletonviewCtx *args);
// The key of `work` on the open pane of Duplicate: Enter is OK, and Escape is Cancel. WORK_PASSED for another key and
// for a closed pane (skeletonview_duplicate.c)
unsigned int skeletonview_duplicate_key(const SkeletonviewCtx *args);
// the pane of Duplicate drawn over each other part of the view, where it is open (skeletonview_duplicate.c)
void skeletonview_duplicate_draw(const SkeletonviewCtx *args);
// The width of a number field of the transform tools, where the words of the toolbar leave `pixels` across. `laid` has
// the widths of those words and of their key buttons. 0 where the fields have no room (skeletonview_values.c)
int skeletonview_values_width(const SkeletonviewCtx *args);
// the width of the fields of the tool `at`, where each is `pixels` wide (skeletonview_values.c)
int skeletonview_values_column(const SkeletonviewCtx *args);
// the number fields laid out under the words of their tools, each `pixels` wide (skeletonview_values.c)
void skeletonview_values_laid(const SkeletonviewCtx *args);
// the number fields drawn (skeletonview_values.c)
void skeletonview_values_draw(const SkeletonviewCtx *args);
// The press, the drag and the wheel of `work` on a number field. WORK_PASSED for another part, for a move while no
// press holds a field, and for the wheel elsewhere (skeletonview_values.c)
unsigned int skeletonview_values_press(const SkeletonviewCtx *args);
unsigned int skeletonview_values_dragged(const SkeletonviewCtx *args);
unsigned int skeletonview_values_wheel(const SkeletonviewCtx *args);
// The handle of the tool whose end is under the pointer of `work`, 1 for X and 2 for Y, or 0. Then the handles drawn
// over the bones (skeletonview_handles.c)
unsigned int skeletonview_handle_found(const SkeletonviewCtx *args);
void skeletonview_handles_draw(const SkeletonviewCtx *args);
// The place of the pointer in the pixels of the window, and 1 where it is on the viewport
typedef struct
{
    int x;
    int y;
    int inside;
} SkeletonviewPointer;

// The box of the frame in the viewport. With no zoom picked, it stands at the largest whole zoom that fits, and
// REDDO_SKELETONVIEW_ZOOM at most. A frame larger than the viewport shrinks to fit it (skeletonview_camera.c). The next
// calls are there too. `at` is the camera, REDDO_SKELETON_CAMERA_*
void skeletonview_camera_boxed(const SkeletonviewCtx *args);
// The share of a slider from 0 to 1 at the zoom `units`. A zoom between two of the table stands between their places
float skeletonview_camera_share(float units);
// The zoom of the camera `at` from the pointer on its slider `rect`, which the next moves hold. Then comes 1 while a
// press holds the slider of the camera `at`
void skeletonview_camera_slid(const SkeletonviewCtx *args);
int skeletonview_camera_slides(unsigned int at);
// the camera `at` put at the zoom 100% where `start` is 1, else at the zoom that fits the skeleton
void skeletonview_camera_buttoned(const SkeletonviewCtx *args);
// the panel of the zoom laid out at the foot of the viewport, on its left, after the panel of the viewport options
void skeletonview_camera_laid(const SkeletonviewCtx *args);
int skeletonview_camera_hit(const SkeletonviewCtx *args);
// the answer of a press on a part of the panel, or WORK_PASSED
unsigned int skeletonview_camera_press(const SkeletonviewCtx *args);
// the wheel over the viewport as a zoom round the pointer: 1, or 0 with the pointer off the viewport
int skeletonview_camera_wheel(const SkeletonviewCtx *args);
// A press of the left button on the viewport while J or U is down, which holds a pan or a zoom. 1, or 0 with none of
// the two keys down
int skeletonview_camera_key_press(const SkeletonviewCtx *args);
// a press of the right button on the viewport, which its next moves turn into a pan, and into a zoom with Ctrl
void skeletonview_camera_right_press(const SkeletonviewCtx *args);
// a press of the middle button on the viewport, which holds a pan where Middle mouse pans is on
void skeletonview_camera_middle_press(const SkeletonviewCtx *args);
// a move with a button down: 1 where the camera holds the press
int skeletonview_camera_moved(const SkeletonviewCtx *args);
// the end of the press: 1 where it was a click of the right button with no pan
int skeletonview_camera_released(void);
// 1 while J is down
int skeletonview_camera_pan_key(void);
// The pan of the tree, of the view at the foot or of a pane begun. The pointer of `work` is on the part `index` of it.
// 1, or 0 where nothing there pans. Then come its move, which answers 1 while it holds, and its end, which answers 1
// where there was one (skeletonview_pan.c)
int skeletonview_pan_begun(const SkeletonviewCtx *args);
int skeletonview_pan_moved(const SkeletonviewCtx *args);
int skeletonview_pan_released(void);
// the pointer moved with no button down, which pans or zooms while the key of a move is down
void skeletonview_camera_pointed(const SkeletonviewCtx *args, int inside);
SkeletonviewPointer skeletonview_camera_pointer(void);
// 1 while the key of a move pans or zooms with no button down
int skeletonview_camera_moves(void);
// the selection in the middle of the viewport, or the whole frame with no selection. `lit` is the line of the cursor
void skeletonview_camera_framed(const SkeletonviewCtx *args);
void skeletonview_camera_draw(const SkeletonviewCtx *args);
// the rulers laid out at the edges of the viewport, which gives them their room, and drawn (skeletonview_rulers.c)
void skeletonview_rulers_laid(const SkeletonviewCtx *args);
void skeletonview_rulers_draw(const SkeletonviewCtx *args);
// the background of the viewport drawn: its color, its checkers, its gradient, and the lines of the origin of the world
void skeletonview_ground_draw(const SkeletonviewCtx *args);
// The height of the rows of the properties of a bone in the Inspector, 0 where none shows (skeletonview_bone_keys.c).
// The next four lay them out, find the part under the pointer, take a press, and draw them. They are in that file too
int skeletonview_bone_keys_height(const SkeletonviewCtx *args);
void skeletonview_bone_keys_laid(const SkeletonviewCtx *args);
int skeletonview_bone_keys_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_bone_keys_press(const SkeletonviewCtx *args);
void skeletonview_bone_keys_draw(const SkeletonviewCtx *args);
// The height of the rows of the properties of a `slot` in the Inspector, 0 where none shows (skeletonview_slot_keys.c).
// The next four lay them out, find the part under the pointer, take a press, and draw them. Then come the word of the
// blend `at`, and the color `color` with the alpha `at` over the squares of a clear ground in `rect`
int skeletonview_slot_keys_height(const SkeletonviewCtx *args);
void skeletonview_slot_keys_laid(const SkeletonviewCtx *args);
int skeletonview_slot_keys_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_slot_keys_press(const SkeletonviewCtx *args);
void skeletonview_slot_keys_draw(const SkeletonviewCtx *args);
const char *skeletonview_slot_blend(const SkeletonviewCtx *args);
// The height of the rows of the properties of an event in the Inspector, 0 where none shows (skeletonview_event.c).
// The next four lay them out, find the field under the pointer, take a press, and draw them. The last one draws the
// names of the events that a playback meets
int skeletonview_event_height(const SkeletonviewCtx *args);
void skeletonview_event_laid(const SkeletonviewCtx *args);
int skeletonview_event_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_event_press(const SkeletonviewCtx *args);
void skeletonview_event_draw(const SkeletonviewCtx *args);
void skeletonview_event_names_draw(const SkeletonviewCtx *args);
// the toast at the foot of the viewport drawn
void skeletonview_toast_draw(const SkeletonviewCtx *args);

// The height of the lines of a constraint in the Inspector, 0 where none shows (skeletonview_constraint.c). The next
// five lay the rows out, give the part under the pointer, press it, move the lines for the wheel, and draw them
int skeletonview_constraint_height(const SkeletonviewCtx *args);
void skeletonview_constraint_laid(const SkeletonviewCtx *args);
// The line of the grid of a transform constraint at the row `at`, laid on the line `rect` from the place `start` on.
// The press of its part `part` comes next, and then its drawing (skeletonview_grid.c)
void skeletonview_grid_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_grid_press(const SkeletonviewCtx *args, unsigned int part);
void skeletonview_grid_draw(const SkeletonviewCtx *args);
// the wires of the grid, and the one that a drag holds (skeletonview_grid.c)
void skeletonview_grid_wires_draw(const SkeletonviewCtx *args);
// A move of the pointer while a press holds a wire of the grid. The wire ends at the first node of the other half. With
// no wire it gives WORK_PASSED. The release of the press comes next (skeletonview_grid.c)
unsigned int skeletonview_grid_moved(const SkeletonviewCtx *args);
void skeletonview_grid_released(const SkeletonviewCtx *args);
// The pointer over the grid with no press, where `on` is 1. The wire under it shows its scale (skeletonview_grid.c)
void skeletonview_grid_pointed(const SkeletonviewCtx *args, int on);
// the wire under the pointer, or REDDO2D_NONE
unsigned int skeletonview_grid_wire_pointed(void);
int skeletonview_constraint_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_constraint_press(const SkeletonviewCtx *args);
int skeletonview_constraint_wheel(const SkeletonviewCtx *args);
void skeletonview_constraint_draw(const SkeletonviewCtx *args);

// The words of a new constraint laid out under the other properties (skeletonview_choose.c). The next calls give the
// word under the pointer, press it and draw the words. While the choose mode is on, one of them takes a press on the
// row `at` of the tree, and one a press in the viewport. Each gives WORK_PASSED while the mode is off
void skeletonview_choose_laid(const SkeletonviewCtx *args);
int skeletonview_choose_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_choose_press(const SkeletonviewCtx *args);
unsigned int skeletonview_choose_row_press(const SkeletonviewCtx *args);
unsigned int skeletonview_choose_viewport_press(const SkeletonviewCtx *args);
void skeletonview_choose_draw(const SkeletonviewCtx *args);

// The icon of a constraint and the warning in the row `at` of the tree, whose place is `rect`, drawn from `x` on
// (skeletonview_row_icon.c). The answer is the place after them
int skeletonview_row_icon_draw(const SkeletonviewCtx *args);
// The icon of a row of the Dopesheet or of the Graph, whose place is `rect`, drawn from `x` on
// (skeletonview_row_icon.c). A row with keys of one type has the icon of the type in the color of its keys. The row of
// a bone, which `target` gives, has the icon of the bone. The answer is the place after the icon, or `x` for a row with
// no icon
int skeletonview_item_icon_draw(const SkeletonviewCtx *args, unsigned int target, unsigned int type);
// The color of a key of the type `type`, one of REDDO_SKELETON_KEY_*, in the scheme `palette`
// (skeletonview_key_color.c)
Color skeletonview_key_color(const Palette *palette, unsigned int type);

// The position handles of the selected path drawn (skeletonview_position.c). The next one takes a press in the viewport
// that is on a handle, and gives WORK_PASSED for each other press
void skeletonview_position_draw(const SkeletonviewCtx *args);
// the lines of the range of the selected constraint (skeletonview_position.c)
void skeletonview_ranges_draw(const SkeletonviewCtx *args);
unsigned int skeletonview_position_press(const SkeletonviewCtx *args);

// The annotations of the row `at` of the tree, whose place is `rect`, drawn (skeletonview_notes.c). The next calls
// give the one under the pointer, and press it
void skeletonview_notes_draw(const SkeletonviewCtx *args);
// the pointer with no press on the part `index` of `work`, which lights each annotation of the same constraint
void skeletonview_notes_pointed(const SkeletonviewCtx *args);
// the constraint of the annotation under the pointer, or REDDO2D_NONE
unsigned int skeletonview_notes_lit(void);
int skeletonview_notes_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_notes_press(const SkeletonviewCtx *args);

// The shape of the bone `at` in the color `color`, hollow with `lit` 1 (skeletonview_bone_shape.c)
void skeletonview_bone_shape_draw(const SkeletonviewCtx *args);
// The mark at the origin of the bone `at`: its icon `text` at the scale `place` and the turn `turn`. A bone with no
// icon and no length has a crosshair there (skeletonview_bone_shape.c)
void skeletonview_bone_mark_draw(const SkeletonviewCtx *args);
// the word `text` of a property that takes no change drawn in `rect`, on the idle selection where it is `lit`
// (skeletonview_slot_keys.c)
void skeletonview_word_locked_draw(const SkeletonviewCtx *args);
// The record of a bone, a `slot` or an attachment whose statement is at the line `line` picked in the tree of `shown`
// (skeletonview_bones.c)
void skeletonview_line_picked(const SkeletonviewCtx *args);
void skeletonview_clear_draw(const SkeletonviewCtx *args);
// The open pane of the Inspector laid out (skeletonview_bone_pane.c). The next five find its part under the pointer,
// take a press, a move and a key, and draw it. They are in that file too
void skeletonview_bone_pane_laid(const SkeletonviewCtx *args);
int skeletonview_bone_pane_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_bone_pane_press(const SkeletonviewCtx *args);
// the press on the button of Icon, whose drag turns the icon
void skeletonview_bone_icon_held(const SkeletonviewCtx *args);
unsigned int skeletonview_bone_pane_moved(const SkeletonviewCtx *args);
unsigned int skeletonview_bone_pane_key(const SkeletonviewCtx *args);
void skeletonview_bone_pane_draw(const SkeletonviewCtx *args);
// The pane and the buttons of Duplicate, Rename and Delete of the tree laid out (skeletonview_tree_edit.c). The next
// calls are in that file too. The first four find a part under the pointer, take a press and a key while the pane is
// open, and draw. `begun` opens the pane of the edit `at` of REDDO_SKELETON_TREE_*, and makes a duplicate with no
// option at once. `hotkey` begins the edit of a key with no pane open
void skeletonview_tree_edit_laid(const SkeletonviewCtx *args);
int skeletonview_tree_edit_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_tree_edit_press(const SkeletonviewCtx *args);
unsigned int skeletonview_tree_edit_key(const SkeletonviewCtx *args);
void skeletonview_tree_edit_draw(const SkeletonviewCtx *args);
unsigned int skeletonview_tree_edit_begun(const SkeletonviewCtx *args);
unsigned int skeletonview_tree_edit_hotkey(const SkeletonviewCtx *args);
// The buttons at the top of the tree laid out (skeletonview_tree_bar.c). The next four find a button under the pointer,
// take a press of the left or of the right button, and take a key. The right button also opens or closes a row with
// each row under it. Then comes the draw of the buttons. They are in that file too
void skeletonview_tree_bar_laid(const SkeletonviewCtx *args);
int skeletonview_tree_bar_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_tree_bar_press(const SkeletonviewCtx *args);
unsigned int skeletonview_tree_bar_right_press(const SkeletonviewCtx *args);
unsigned int skeletonview_tree_bar_key(const SkeletonviewCtx *args);
void skeletonview_tree_bar_draw(const SkeletonviewCtx *args);
// the row of the cursor shown as skeletonview_row_revealed shows it, while Auto scroll is on (skeletonview_tree_bar.c)
void skeletonview_row_followed(const SkeletonviewCtx *args);
// The row of the tree under the pointer given to the image preview (skeletonview_picture.c). `at` is 1 where a part
// over the tree has the pointer. Then comes the draw of the image beside its row
void skeletonview_picture_pointed(const SkeletonviewCtx *args);
void skeletonview_picture_draw(const SkeletonviewCtx *args);
// The pane of Find and replace laid out (skeletonview_replace.c). The next two find its part under the pointer and
// take a press. The two after them take a key while the pane is open, and turn the wheel over its matches. Last comes
// the draw
void skeletonview_replace_laid(const SkeletonviewCtx *args);
int skeletonview_replace_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_replace_press(const SkeletonviewCtx *args);
unsigned int skeletonview_replace_key(const SkeletonviewCtx *args);
int skeletonview_replace_wheel(const SkeletonviewCtx *args);
void skeletonview_replace_draw(const SkeletonviewCtx *args);
// The content of the open Weights pane laid out (skeletonview_weights.c). The other calls of the pane are in that file
// too. They take a press and a right press on its part `at`, the wheel, a move and the release, and draw it. The
// move answers 1 where a drag of the pane has it
void skeletonview_weights_laid(const SkeletonviewCtx *args);
unsigned int skeletonview_weights_press(const SkeletonviewCtx *args);
unsigned int skeletonview_weights_right_press(const SkeletonviewCtx *args);
int skeletonview_weights_wheel(const SkeletonviewCtx *args);
int skeletonview_weights_dragged(const SkeletonviewCtx *args);
void skeletonview_weights_released(const SkeletonviewCtx *args);
void skeletonview_weights_draw(const SkeletonviewCtx *args);
// The press of Bind or of Weld on the statement at the line `line` from 1. WORK_PASSED while no such press is due
unsigned int skeletonview_weights_line_press(const SkeletonviewCtx *args);
// The bone or the attachment at the line `line` from 1 as the selection of the tree and the viewport. Then comes the
// color of the bone `bone` of the list (skeletonview_weights.c)
void skeletonview_weights_line_shown(const SkeletonviewCtx *args);
Color skeletonview_weights_color(unsigned int bone);
// The Weights tool in the viewport (skeletonview_weights_tool.c). First come its press, a move of its stroke and its
// release. A press or a move that is not its own answers WORK_PASSED. Then come its keys, the overlay under the
// outlines, and the pies with the ring of the brush
unsigned int skeletonview_weights_tool_press(const SkeletonviewCtx *args);
unsigned int skeletonview_weights_stroked(const SkeletonviewCtx *args);
void skeletonview_weights_clicked(const SkeletonviewCtx *args);
unsigned int skeletonview_weights_key(const SkeletonviewCtx *args);
void skeletonview_weights_overlay_draw(const SkeletonviewCtx *args);
void skeletonview_weights_pies_draw(const SkeletonviewCtx *args);
// The search box over the tree laid out (skeletonview_search.c). The next two find its part under the pointer and take
// a press. `key` takes the keys of the open box and F3, and `hotkey` opens the box at Enter. Last comes the draw
void skeletonview_search_laid(const SkeletonviewCtx *args);
int skeletonview_search_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_search_press(const SkeletonviewCtx *args);
unsigned int skeletonview_search_key(const SkeletonviewCtx *args);
unsigned int skeletonview_search_hotkey(const SkeletonviewCtx *args);
void skeletonview_search_draw(const SkeletonviewCtx *args);
// a press on the row `at` of the tree by a key, with the rows over it opened and the row scrolled into view
unsigned int skeletonview_row_taken(const SkeletonviewCtx *args);
// The menu of the filters of the tree laid out (skeletonview_tree_filter.c). The next two find its part under the
// pointer and take a press, and a press outside closes the menu. Then the tree follows the selection after a change of
// the filters. `slot` gives the row of the `slot` of the attachment at the line `line` where the filters take the
// attachment out, or REDDO2D_NONE. Last comes the draw
void skeletonview_tree_filter_laid(const SkeletonviewCtx *args);
int skeletonview_tree_filter_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_tree_filter_press(const SkeletonviewCtx *args);
void skeletonview_tree_filtered(const SkeletonviewCtx *args);
unsigned int skeletonview_tree_filter_slot(const SkeletonviewCtx *args);
void skeletonview_tree_filter_draw(const SkeletonviewCtx *args);
// The time and the scroll of a drag in the tree (skeletonview_tree_drag.c). The first two begin it at a press on a row,
// and end it. The next one is 1 once the drag can begin. `followed` takes each move,
// with whether the drag began in `at`, and in `start` whether the pointer went far enough. It scrolls the tree. The
// last one gives the drag its last place again after the rows changed
void skeletonview_tree_drag_begun(void);
void skeletonview_tree_drag_ended(void);
int skeletonview_tree_drag_ready(void);
void skeletonview_tree_drag_followed(const SkeletonviewCtx *args);
void skeletonview_tree_drag_again(const SkeletonviewCtx *args);
// The place of a press with the button of `work` kept, for Select All. The tree and the viewport count as one place,
// and the view at the foot as another (skeletonview_keys.c)
void skeletonview_keys_pressed(const SkeletonviewCtx *args);
// The pane of Split of a bone laid out (skeletonview_split.c). The next five find its part under the pointer, take a
// press, a move and a key, and draw it. They are in that file too
void skeletonview_split_laid(const SkeletonviewCtx *args);
int skeletonview_split_hit(const SkeletonviewCtx *args);
unsigned int skeletonview_split_press(const SkeletonviewCtx *args);
unsigned int skeletonview_split_moved(const SkeletonviewCtx *args);
unsigned int skeletonview_split_key(const SkeletonviewCtx *args);
void skeletonview_split_draw(const SkeletonviewCtx *args);
// the ends of the new bones across each bone that the open pane of Split splits (skeletonview_split.c)
void skeletonview_split_marks_draw(const SkeletonviewCtx *args);
// A press on the row `at` of a `slot` under Draw Order, which begins a drag to its new place. The next two end the drag
// and take a move of it, and the release puts the `slot` there. The last two answer 1 where the drag has the pointer.
// Then come the draw of the line at the new place, and a key of the draw order (skeletonview_draw_order.c)
void skeletonview_drawn_pressed(const SkeletonviewCtx *args);
void skeletonview_drawn_dropped(void);
int skeletonview_drawn_moved(const SkeletonviewCtx *args);
int skeletonview_drawn_released(void);
void skeletonview_drawn_draw(const SkeletonviewCtx *args);
unsigned int skeletonview_drawn_key(const SkeletonviewCtx *args);
// A press on the row `at` of a bone or an attachment, which begins a drag of it onto another row. `lit` is the
// identity of the row for a press in the Skins pane, and else 0. A bone takes a new parent, and an attachment gives its
// transform. Each other press ends that drag.
//
// The next two take a move and the release, and answer 1 where the drag has it. Then comes a press in the viewport
// while Set Parent is on. Last comes the draw of the row of the new parent (skeletonview_parent.c)
void skeletonview_parent_pressed(const SkeletonviewCtx *args);
void skeletonview_parent_dropped(void);
// The row that takes the drop of the drag of a bone, an attachment, a skin or a folder, REDDO2D_NONE for none. The next
// one is the skin that takes a constraint of a drag (skeletonview_draw_order.c)
unsigned int skeletonview_parent_over(void);
unsigned int skeletonview_drawn_over(void);
// the frame of a drop round `rect`
void skeletonview_drop_draw(const SkeletonviewCtx *args);
// The row of the tree of the name under the pointer in the open Skins pane. The count of the rows stands for no name in
// it, and REDDO2D_NONE for a pointer out of it. Then comes the row `at` selected in the tree (skeletonview_lists.c)
unsigned int skeletonview_list_row(const SkeletonviewCtx *args);
unsigned int skeletonview_list_picked(const SkeletonviewCtx *args);
int skeletonview_parent_moved(const SkeletonviewCtx *args);
int skeletonview_parent_released(const SkeletonviewCtx *args);
unsigned int skeletonview_parent_viewport_press(const SkeletonviewCtx *args);
void skeletonview_parent_draw(const SkeletonviewCtx *args);
// the row of the tree under the pointer, and the count of the rows for none
unsigned int skeletonview_pointer_row(const SkeletonviewCtx *args);
// the row under the pointer that links with the row `at` of a drag, of which one is a skin. REDDO2D_NONE for none
unsigned int skeletonview_skin_row_found(const SkeletonviewCtx *args);
// the frame round the row `at` of the tree, as the row of a drop has it. REDDO2D_NONE draws nothing
void skeletonview_row_frame_draw(const SkeletonviewCtx *args);
// The place of the row `at` among the rows of the tree on show. A row that is not on show has the place of the next
// one after it
EMBED_INLINE unsigned int skeletonview_row_place(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    unsigned int found = shown->seen;
    unsigned int before = 0u;
    for (unsigned int place = shown->seen; place > 0u; place -= 1u)
    {
        found = (shown->tree_seen[place - 1u] == args->at) ? (place - 1u) : found;
        before += (shown->tree_seen[place - 1u] < args->at) ? 1u : 0u;
    }
    return (found < shown->seen) ? found : before;
}

// the row at the place `at` among the rows of the tree on show, from the first row in view
EMBED_INLINE Rect skeletonview_row_rect(const SkeletonviewCtx *args)
{
    const SkeletonviewLaid *const laid = args->laid;
    // a tree holds a few thousand rows at most, and the place of a row is far inside an int
    const int down = ((int)args->at - (int)laid->first) * laid->row;
    return (Rect){laid->tree.x, laid->tree.y + down, laid->tree.width, laid->row};
}
// the icon `text` of a bone in the middle of `rect` in the color `color` (skeletonview_bone_pane.c)
void skeletonview_bone_icon_draw(const SkeletonviewCtx *args);

// The panel of the viewport options laid out at the foot of the viewport (skeletonview_options.c). The next three are
// in that file too
void skeletonview_options_laid(const SkeletonviewCtx *args);
// 1 where `work` is on the panel of the options or on a name tag, with its part put
int skeletonview_options_hit(const SkeletonviewCtx *args);
// the press of `work` on a viewport option or on a name tag, WORK_PASSED for another part
unsigned int skeletonview_options_press(const SkeletonviewCtx *args);
// the name tags drawn over the bones, and then the panel of the options
void skeletonview_options_draw(const SkeletonviewCtx *args);
// The pane of the paste laid out while it shows, in the middle of the viewport (skeletonview_paste.c). The next four
// are in that file too
void skeletonview_paste_laid(const SkeletonviewCtx *args);
// 1 where `work` is on the pane of the paste, with its part put
int skeletonview_paste_hit(const SkeletonviewCtx *args);
// The press of `work` on the pane of the paste: World or Local. WORK_PASSED for another part
unsigned int skeletonview_paste_press(const SkeletonviewCtx *args);
// The key of `work`: Escape on the pane of the paste, and Ctrl+C and Ctrl+V on the selection. WORK_PASSED for another
// key, and for a paste of keys
unsigned int skeletonview_paste_key(const SkeletonviewCtx *args);
// the pane of the paste drawn over each other part of the view while it shows
void skeletonview_paste_draw(const SkeletonviewCtx *args);
// the pane of the image resize laid out while it shows, in the middle of the viewport (skeletonview_resize.c)
void skeletonview_resize_laid(const SkeletonviewCtx *args);
// 1 where `work` is on the pane of the image resize, with its part put (skeletonview_resize.c)
int skeletonview_resize_hit(const SkeletonviewCtx *args);
// The press of `work` on the pane of the image resize: Yes or No. WORK_PASSED for another part
// (skeletonview_resize.c)
unsigned int skeletonview_resize_press(const SkeletonviewCtx *args);
// The key of `work` while the pane of the image resize shows: Enter is Yes, and Escape is No. WORK_PASSED for another
// key, and while no pane shows (skeletonview_resize.c)
unsigned int skeletonview_resize_key(const SkeletonviewCtx *args);
// the pane of the image resize drawn over each other part of the view while it shows (skeletonview_resize.c)
void skeletonview_resize_draw(const SkeletonviewCtx *args);
// The place of the pointer of `work` on the Favor slider of `laid`, -1 at its left end and 1 at its right end. A
// place past an end goes past -1 or 1 (skeletonview_buttons.c)
float skeletonview_favor_place(const SkeletonviewCtx *args);

// what the model shows into `shown_out`, and the view laid out from it (skeletonview.c)
void skeletonview_read(const SkeletonviewCtx *args);
// The part at the place of `work` into its `index_out`, from what skeletonview_read gave. Thus one read serves each
// place while no input comes. 1, or 0 for none (skeletonview.c)
int skeletonview_found(const SkeletonviewCtx *args);
// The view laid out in the panels, from the zoom and what the model shows. The tree fills the Hierarchy. In animate
// mode the Dopesheet fills the Animation panel. The toolbar stands at the foot of the Scene (skeletonview.c)
void skeletonview_laid(const SkeletonviewCtx *args);
// `shown` with the other tab into `shown_out`, and the view laid out from it. While Sync is on, its foot is the other
// half (skeletonview_sheet_view.c)
void skeletonview_other_read(const SkeletonviewCtx *args);
// While Sync is on, a press or a wheel in the other half of the foot puts its tab on show first
// (skeletonview_sheet_view.c)
void skeletonview_half_taken(const SkeletonviewCtx *args);
// the view drawn (skeletonview_draw.c)
void skeletonview_drawn(const WorkCfg *args);
// The parts of the Dopesheet laid out in `laid_out` from its rectangle and the frames that `shown` gives
// (skeletonview_sheet.c)
void skeletonview_sheet_laid(const SkeletonviewCtx *args);
// The number of what a press at the place of `work` finds in the Dopesheet, into its `index_out`. 1, or 0 where the
// place is outside the rows and the ruler (skeletonview_sheet.c)
int skeletonview_sheet_hit(const SkeletonviewCtx *args);
// The press on the part of the Dopesheet at the index of `work` used. The answer is that of the work host, and
// WORK_PASSED where the index is outside the Dopesheet (skeletonview_sheet.c)
unsigned int skeletonview_sheet_press(const SkeletonviewCtx *args);
// the wheel over the rows of the Dopesheet scrolls them. 1, or 0 where the place is outside them (skeletonview_sheet.c)
int skeletonview_sheet_wheel(const SkeletonviewCtx *args);
// The middle of the column of the frame `at` of the ruler of the Dopesheet, in pixels. It lies outside the ruler where
// the column is not on show (skeletonview_sheet_view.c)
int skeletonview_sheet_frame_x(const SkeletonviewCtx *args);
// the same of the place `place` in frames, which can stand between two frames (skeletonview_sheet_view.c)
int skeletonview_sheet_place_x(const SkeletonviewCtx *args);
// the column of the Dopesheet under the place `x`, with its fraction (skeletonview_sheet_view.c)
float skeletonview_sheet_column(const SkeletonviewCtx *args);
// A press of the right button on the ruler, the names or the keys of the Dopesheet holds them for a pan. On the name of
// a bone it expands or collapses the bone. WORK_PASSED elsewhere (skeletonview_sheet_view.c)
unsigned int skeletonview_sheet_right_press(const SkeletonviewCtx *args);
// The pointer of `work` pans the Dopesheet of the hold. 1, or 0 with no hold (skeletonview_sheet_view.c)
int skeletonview_sheet_dragged(const SkeletonviewCtx *args);
// The ruler of the Dopesheet: a tick at each frame on show where the columns have room for it. The number of each frame
// at a step of the ruler stands over its tick (skeletonview_sheet_view.c)
void skeletonview_sheet_ruler_draw(const SkeletonviewCtx *args);
// the frames between two numbers of the ruler of `laid` (skeletonview_sheet_view.c)
unsigned int skeletonview_sheet_step(const SkeletonviewCtx *args);
// A move of the pointer while a press on the Dopesheet holds: a drag of keys or of a box. WORK_EDITED where the
// text changed, WORK_CURSOR where the box moved, and else WORK_PASSED (skeletonview_sheet.c)
unsigned int skeletonview_sheet_swept(const SkeletonviewCtx *args);
// The ruler, the names and the keys of the Dopesheet drawn. The rows whose statement holds the line `lit` of the cursor
// stand on the ground of the selection (skeletonview_sheet.c)
void skeletonview_sheet_rows_draw(const SkeletonviewCtx *args);
// The number of what a press at the place of `work` finds in the Graph, into its `index_out`. 1, or 0 where the place
// is outside the names, the plot and its ruler (skeletonview_graph.c)
int skeletonview_graph_hit(const SkeletonviewCtx *args);
// The press on the part of the Graph at the index of `work` used. The answer is that of the work host, and
// WORK_PASSED where the index is outside the Graph (skeletonview_graph.c)
unsigned int skeletonview_graph_press(const SkeletonviewCtx *args);
// The wheel over the plot zooms it, and the wheel over the names scrolls them. 1, or 0 where the place is outside
// them (skeletonview_graph.c)
int skeletonview_graph_wheel(const SkeletonviewCtx *args);
// A press of the right button on the plot holds it for a drag, and the view takes it. WORK_PASSED elsewhere
// (skeletonview_graph.c)
unsigned int skeletonview_graph_right_press(const SkeletonviewCtx *args);
// A move while the plot holds pans it with the pointer, and with Alt down zooms each axis apart. 1, or 0 where the
// plot does not hold (skeletonview_graph.c)
int skeletonview_graph_dragged(const SkeletonviewCtx *args);
// The ruler, the names and the plot of the Graph drawn. The rows whose line is the line `lit` of the cursor stand on
// the ground of the selection (skeletonview_graph.c)
void skeletonview_graph_draw(const SkeletonviewCtx *args);
// The key of a curve on show whose square holds the place of `work`, into its `index_out`. Else a handle, and else an
// edge of the box of the selected keys. 1, or 0 where none does (skeletonview_plot.c)
int skeletonview_plot_hit(const SkeletonviewCtx *args);
// The press on a key of the plot or on its empty room used. The answer is that of the work host, and WORK_PASSED
// where the index is neither (skeletonview_plot.c)
unsigned int skeletonview_plot_press(const SkeletonviewCtx *args);
// A move of the pointer while a press on the plot holds: a drag of keys or of a box. WORK_EDITED where the text
// changed, WORK_CURSOR where the box moved, and else WORK_PASSED (skeletonview_plot.c)
unsigned int skeletonview_plot_moved(const SkeletonviewCtx *args);
// The box of a drag in the plot, as an outline of the link color from its corners. With no drag of a box, the box of
// the selected keys where they stand at more than one frame (skeletonview_plot.c)
void skeletonview_plot_box_draw(const SkeletonviewCtx *args);
// The curve on show under the pointer of `work` given to the editor, or none where `at` is 0 for a pointer off the plot
// (skeletonview_plot.c)
void skeletonview_plot_pointed(const SkeletonviewCtx *args);
// The name of the curve under the pointer, beside it. While a drag moves keys, a ring stands where the pressed key was
// (skeletonview_plot.c)
void skeletonview_plot_marks_draw(const SkeletonviewCtx *args);

#endif
