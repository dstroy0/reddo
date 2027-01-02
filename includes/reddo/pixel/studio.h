// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio.h: the session of the pixel studio with no window. It has the open sprites with their history, and the tools.
// The window, the command line and the check drive it by the same calls. An edit makes a new state of the history
// first, and then changes the sprite of that state
#ifndef REDDO_PIXEL_STUDIO_H
#define REDDO_PIXEL_STUDIO_H
#include "pixel.h"

#define STUDIO_DOCS 24u
#define STUDIO_PATH 1024u
#define STUDIO_STATES 1024u
#define STUDIO_POINTS 4096u
#define STUDIO_VALUE 512u
#define STUDIO_BRUSHES 10u
#define STUDIO_RECENT 12u

// What the session says, and the names of the states of the history. The window gives the message of each number. A
// state that a tool made has the name of the tool
#define STUDIO_NONE 0xffffffffu
#define STUDIO_SAY_MEMORY 0u
#define STUDIO_SAY_DOCS 1u
#define STUDIO_SAY_UNDO_NONE 2u
#define STUDIO_SAY_REDO_NONE 3u
#define STUDIO_SAY_UNDO 4u
#define STUDIO_SAY_REDO 5u
#define STUDIO_SAY_LAYER_NONE 6u
#define STUDIO_SAY_LAYER_GROUP 7u
#define STUDIO_SAY_LAYER_HIDDEN 8u
#define STUDIO_SAY_LAYER_LOCKED 9u
#define STUDIO_SAY_LAYER_EMPTY 10u
#define STUDIO_SAY_CEL_EMPTY 11u
#define STUDIO_SAY_COPY_NONE 12u
#define STUDIO_SAY_CLIPBOARD_EMPTY 13u
#define STUDIO_SAY_SPRITE_NONE 14u
#define STUDIO_SAY_WORDS 15u
#define STUDIO_SAY_NUMBER 16u
#define STUDIO_SAY_FILE_UNREAD 17u
#define STUDIO_SAY_FILE_UNWRITTEN 18u
#define STUDIO_SAY_PATH_NONE 19u
#define STUDIO_SAY_SELECTION_NONE 20u
#define STUDIO_SAY_LAYER_UNKNOWN 21u
#define STUDIO_SAY_LAYER_TYPE 22u
#define STUDIO_SAY_FRAME_LAST 23u
#define STUDIO_SAY_TAG_UNKNOWN 24u
#define STUDIO_SAY_SLICE_UNKNOWN 25u
#define STUDIO_SAY_PALETTE_UNKNOWN 26u
#define STUDIO_SAY_COLOR 27u
#define STUDIO_SAY_SAVED 28u
#define STUDIO_SAY_COMMAND_NONE 29u
#define STUDIO_SAY_KEY_NONE 30u
#define STUDIO_SAY_MACRO_RECORDS 31u
#define STUDIO_SAY_MACRO_RECORDED 32u
#define STUDIO_SAY_MACRO_FULL 33u
#define STUDIO_SAY_MACRO_NONE 34u
#define STUDIO_SAY_MACRO_UNKNOWN 35u
#define STUDIO_SAY_MACRO_BUSY 36u
#define STUDIO_SAY_WINDOW_NONE 37u
#define STUDIO_SAY_UNSAVED 38u
#define STUDIO_SAY_BRUSH_NONE 39u
#define STUDIO_SAY_FONT_UNREAD 40u
#define STUDIO_SAY_TEXT_EMPTY 41u
#define STUDIO_SAY_LOOP_SET 42u
#define STUDIO_SAY_CELS_UNFIT 43u
#define STUDIO_SAY_BRUSH_SAVED 44u
#define STUDIO_SAY_BRUSH_EMPTY 45u
#define STUDIO_SAY_CLEAR_NONE 46u
#define STUDIO_SAY_TUTORIAL_NONE 47u
#define STUDIO_SAYS 48u
#define STUDIO_EDIT_OPEN 0u
#define STUDIO_EDIT_PASTE 1u
#define STUDIO_EDIT_TRANSFORM 2u
#define STUDIO_EDIT_DESELECT 3u
#define STUDIO_EDIT_SELECT 4u
#define STUDIO_EDIT_MOVE_CEL 5u
#define STUDIO_EDIT_MOVE_SLICE 6u
#define STUDIO_EDIT_NEW_SLICE 7u
#define STUDIO_EDIT_TOOL 8u
// a command made the state, and the number after this one is its place among the commands of the program
#define STUDIO_EDIT_RUN 64u

// ---- the documents ----

typedef struct
{
    PixelSprite *sprite;
    unsigned int layer;
    unsigned int frame;
    unsigned long long bytes;
    unsigned int label;
} StudioState;

// what the range of the timeline holds
#define STUDIO_RANGE_NONE 0u
#define STUDIO_RANGE_LAYERS 1u
#define STUDIO_RANGE_FRAMES 2u
#define STUDIO_RANGE_CELS 3u

typedef struct
{
    unsigned int kind;
    unsigned int layer_from;
    unsigned int layer_to;
    unsigned int frame_from;
    unsigned int frame_to;
} StudioRange;

// An open sprite. `at` is the state that shows, and `saved` the one that its file has, PIXEL_NONE for none. The window
// alone uses the zoom and the scroll
typedef struct
{
    char path[STUDIO_PATH];
    char name[PIXEL_TEXT];
    StudioState *state;
    unsigned int count;
    unsigned int at;
    unsigned int saved;
    unsigned int number;
    unsigned int layer;
    unsigned int frame;
    StudioRange range;
    unsigned int symmetry;
    int axis_x;
    int axis_y;
    unsigned int tiled;
    unsigned int tile_edit;
    unsigned int tile_how;
    embed_u32 tile;
    PixelImage *mask_before;
    float zoom;
    float scroll_x;
    float scroll_y;
    unsigned int placed;
} StudioDoc;

// ---- the tools ----

#define STUDIO_MARQUEE 0u
#define STUDIO_MARQUEE_ELLIPSE 1u
#define STUDIO_LASSO 2u
#define STUDIO_LASSO_POLYGON 3u
#define STUDIO_WAND 4u
#define STUDIO_PENCIL 5u
#define STUDIO_SPRAY 6u
#define STUDIO_ERASER 7u
#define STUDIO_EYEDROPPER 8u
#define STUDIO_ZOOM 9u
#define STUDIO_HAND 10u
#define STUDIO_MOVE 11u
#define STUDIO_SLICE 12u
#define STUDIO_BUCKET 13u
#define STUDIO_GRADIENT 14u
#define STUDIO_LINE 15u
#define STUDIO_CURVE 16u
#define STUDIO_RECTANGLE 17u
#define STUDIO_RECTANGLE_FILLED 18u
#define STUDIO_ELLIPSE 19u
#define STUDIO_ELLIPSE_FILLED 20u
#define STUDIO_CONTOUR 21u
#define STUDIO_POLYGON 22u
#define STUDIO_BLUR 23u
#define STUDIO_JUMBLE 24u
#define STUDIO_TEXT 25u
#define STUDIO_TOOLS 26u

#define STUDIO_DYNAMIC_SIZE 1u
#define STUDIO_DYNAMIC_ANGLE 2u

// the fonts of a text: a family of the system, or the file `font`
#define STUDIO_FACE_SANS 0u
#define STUDIO_FACE_MONO 1u
#define STUDIO_FACE_FILE 2u

// the options of a text. A text with `smooth` 0 has whole pixels alone
typedef struct
{
    unsigned int size;
    unsigned int face;
    unsigned int bold;
    unsigned int italic;
    unsigned int smooth;
    char font[STUDIO_PATH];
} StudioText;

// the options of a tool, each tool with its own
typedef struct
{
    PixelBrush brush;
    unsigned int ink;
    unsigned int opacity;
    unsigned int pixel_perfect;
    unsigned int tolerance;
    unsigned int contiguous;
    unsigned int diagonal;
    unsigned int stop_grid;
    unsigned int refer_all;
    unsigned int gradient;
    unsigned int dither;
    unsigned int select_how;
    unsigned int radius;
    unsigned int spray_width;
    unsigned int spray_speed;
    unsigned int stabilizer;
    unsigned int dynamics;
    unsigned int dynamic_least;
    unsigned int sample_all;
} StudioOptions;

// a saved brush: the brush, and the colors and the options that come back with it. An empty slot has a `used` of 0
typedef struct
{
    PixelBrush brush;
    Color fore;
    Color back;
    unsigned int ink;
    unsigned int opacity;
    unsigned int pixel_perfect;
    unsigned int used;
} StudioBrush;

// the keys that change a stroke while it runs
#define STUDIO_MOD_ALT 1u
#define STUDIO_MOD_CONTROL 2u
#define STUDIO_MOD_SHIFT 4u
#define STUDIO_MOD_SPACE 8u

// A stroke that runs. `base` is the canvas of the cel before it and `live` the canvas that shows. A stroke of tiles has
// the map of the tiles in `map`, and `cover` counts tiles. `press_x` and `press_y` are the place of the pointer at the
// press, and `strayed` is 1 after the pointer leaves it
typedef struct
{
    unsigned int active;
    unsigned int tool;
    unsigned int button;
    unsigned int how;
    unsigned int mods_used;
    unsigned int edited;
    unsigned int tiles;
    unsigned int stage;
    unsigned int count;
    unsigned int slice;
    unsigned int slice_part;
    Rect slice_box;
    float angle;
    float angle_from;
    float smooth_x;
    float smooth_y;
    float speed;
    int last_x;
    int last_y;
    int press_x;
    int press_y;
    unsigned int strayed;
    int *point;
    PixelImage *picture;
    PixelImage *base;
    PixelImage *live;
    PixelImage *map;
    PixelImage *map_live;
    PixelCover cover;
} StudioStroke;

// The pixels that float over the layer while the user moves, scales or turns them. `base` is the canvas without them.
// `pasted` pixels leave the layer whole under them, and `copied` ones among them come from the layer itself
typedef struct
{
    unsigned int active;
    unsigned int pasted;
    unsigned int copied;
    PixelImage *image;
    PixelImage *mask;
    PixelImage *base;
    PixelImage *live;
    PixelImage *mask_live;
    PixelTurn turn;
    PixelTurn first;
} StudioFloat;

#define STUDIO_CLIP_NONE 0u
#define STUDIO_CLIP_IMAGE 1u
#define STUDIO_CLIP_RANGE 2u
#define STUDIO_CLIP_COLORS 3u

// The clipboard. An image has colors. A range has the whole sprite that it comes from, whose images it shares
typedef struct
{
    unsigned int kind;
    PixelImage *image;
    PixelImage *mask;
    int x;
    int y;
    PixelSprite *sprite;
    StudioRange range;
    unsigned int colors;
    Color color[PIXEL_COLORS];
} StudioClip;

#define STUDIO_SHOW_GRID 1u
#define STUDIO_SHOW_PIXELS 2u
#define STUDIO_SHOW_ONION 4u
#define STUDIO_SHOW_SELECTION 8u
#define STUDIO_SHOW_LAYER 16u
#define STUDIO_SHOW_SLICES 32u
#define STUDIO_SHOW_BRUSH 64u
#define STUDIO_SHOW_TILES 128u
#define STUDIO_SHOW_GUIDES 256u
#define STUDIO_SHOW_SNAP 512u
#define STUDIO_SHOW_TIMELINE 1024u
#define STUDIO_SHOW_PREVIEW 2048u
#define STUDIO_SHOW_THUMBS 4096u
#define STUDIO_SHOW_EXTRAS 8192u
#define STUDIO_SHOW_ADVANCED 16384u
#define STUDIO_SHOW_ISOMETRIC 32768u
#define STUDIO_SHOW_FULL 65536u
#define STUDIO_SHOW_PALETTE 131072u

typedef struct Studio
{
    StudioDoc *doc[STUDIO_DOCS];
    unsigned int docs;
    unsigned int active;
    unsigned int numbers;
    unsigned int tool;
    unsigned int tool_before;
    StudioOptions option[STUDIO_TOOLS];
    StudioText text;
    Color fore;
    Color back;
    unsigned int color_from;
    unsigned int color_to;
    unsigned int show;
    unsigned int onion_before;
    unsigned int onion_after;
    unsigned int onion_opacity;
    unsigned int onion_tint;
    unsigned int play_all;
    unsigned int play_speed;
    StudioBrush slot[STUDIO_BRUSHES];
    StudioStroke stroke;
    StudioFloat floating;
    StudioClip clip;
    embed_u32 seed;
    unsigned int quiet;
    unsigned int failed;
    unsigned int said;
    unsigned int said_edit;
    char said_name[PIXEL_NAME];
    char export_line[STUDIO_VALUE];
    char recent[STUDIO_RECENT][STUDIO_PATH];
    unsigned int recents;
} Studio;

// ---- studio.c ----

void studio_begun(Studio *studio);
// The selected colors of the palette of the sprite, from the place `from` to the place `to`: 1, or 0 where it has none
int studio_colors_ranged(const Studio *studio, unsigned int *from, unsigned int *to);
void studio_ended(Studio *studio);
StudioDoc *studio_doc(const Studio *studio);
// the sprite that shows, or EMBED_NULL with no open sprite
PixelSprite *studio_sprite(const Studio *studio);
// a sprite opened as a document. It takes the sprite over. An empty path is a sprite with no file
int studio_opened(Studio *studio, PixelSprite *sprite, const char *path, const char *name);
void studio_closed(Studio *studio, unsigned int at);
int studio_changed(const StudioDoc *doc);
// A new state of the history with the name `label`, and its sprite to change. EMBED_NULL where the pool has no cell
PixelSprite *studio_edit(Studio *studio, unsigned int label);
// the states after `count` states dropped, as a preview that ends does
void studio_dropped(Studio *studio, unsigned int count);
int studio_walked(Studio *studio, int by);
void studio_goto_state(Studio *studio, unsigned int at);
// the active layer, the active frame and the range put back inside the sprite
void studio_settled(Studio *studio);
// one of STUDIO_SAY_*, with the name that it is about, or EMBED_NULL
void studio_say(Studio *studio, unsigned int say, const char *name);
int studio_refused(Studio *studio, unsigned int say, const char *name);
// whether the active layer takes pixels. It says why it does not
int studio_paintable(Studio *studio);
// the layers and the frames that a command works on: the range, or the active cel
StudioRange studio_range(const Studio *studio);
// whether the cel has a link to one before it in the range, whose edit changes it too
int studio_linked_before(const PixelSprite *sprite, const StudioRange *range, unsigned int layer, unsigned int frame);
// the canvas `canvas` with the size of the sprite put into the cel. It takes the canvas over
int studio_canvas_put(Studio *studio, PixelSprite *sprite, unsigned int layer, unsigned int frame, PixelImage *canvas);
void studio_recent_put(Studio *studio, const char *path);
embed_u32 studio_word(const PixelSprite *sprite, unsigned int layer, Color color);
// the word that an erased pixel of the layer takes
embed_u32 studio_empty_word(const Studio *studio, const PixelSprite *sprite, unsigned int layer);
// The frame after `frame` in the play of the frames of `tag`, PIXEL_NONE for the whole sprite. `way` has the direction
// of a ping-pong
unsigned int studio_frame_next(const PixelSprite *sprite, unsigned int frame, unsigned int tag, int *way);
unsigned int studio_tag_at(const PixelSprite *sprite, unsigned int frame);

// ---- studio_tool.c ----

void studio_tool_begun(Studio *studio);
// whether the tool selects pixels
int studio_tool_selects(unsigned int tool);
// A button pressed at the pixel x, y, moved and released. A curve, a polygon and a polygonal lasso go on after a
// release, and studio_stroke_ended ends them
void studio_pressed(Studio *studio, unsigned int button, int x, int y, unsigned int mods);
void studio_moved(Studio *studio, int x, int y, unsigned int mods);
void studio_released(Studio *studio, int x, int y, unsigned int mods);
void studio_stroke_ended(Studio *studio);
void studio_stroke_dropped(Studio *studio);
// the pixels under the brush at x, y, for the preview of the brush
int studio_brush_cover(const Studio *studio, PixelCover *cover, int x, int y);
unsigned int studio_slice_at(const PixelSprite *sprite, unsigned int frame, int x, int y);

// ---- studio_float.c ----

// the selected pixels of the layer lifted, or a copy of them; and the image of the clipboard as floating pixels
int studio_lifted(Studio *studio, int copy);
int studio_pasted(Studio *studio, int x, int y, int placed);
// The image as floating pixels with its left top at x, y. It takes the image over
int studio_image_floated(Studio *studio, PixelImage *image, int x, int y);
void studio_float_drawn(Studio *studio);
void studio_float_landed(Studio *studio);
void studio_float_dropped(Studio *studio);
void studio_clip_free(StudioClip *clip);
int studio_copied(Studio *studio, int merged);

// ---- studio_text.c ----

// The text `text` in the foreground color as floating pixels. Its first line has its left top at x, y, and a line feed
// begins the next line
int studio_text_put(Studio *studio, const char *text, int x, int y);

#endif
