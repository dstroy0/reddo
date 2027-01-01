// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio.h: the window of the music studio. It has one project in a session (session.h), a view of it, and one of the
// layouts of layouts/.
//
// A layout is one JSON file with the menus, the keys and the places of the parts of a program that musicians know. It
// has the form of commands.json with a few members more, and the same reader takes it (studio_layout.c). It names each
// text by its id, and the texts are in messages/.
//
// Each command of the window is one row of a table (studio_command.c). The menus, the keys, the buttons, the door and
// the command line all run a command by its name
#ifndef REDDO_STUDIO_H
#define REDDO_STUDIO_H
#include "../../includes/reddo/music/midi_edit.h"
#include "../../includes/reddo/music/session.h"
#include "../../includes/reddo/window/sent.h"
#include "embed_atomic.h"
#include "program/command_line/commands.h"
#include "window/chrome.h"
#include "window/frame.h"
#include "window/input_event.h"
#include "window/menubar.h"
#include "window/palette.h"
#include "window/pointer.h"
#include "window/side_menu.h"
#include "window/system.h"
#include "window/work.h"

// the layouts, in the order of their buttons on the strip
#define STUDIO_CUBASE 0u
#define STUDIO_NUENDO 1u
#define STUDIO_REAPER 2u
#define STUDIO_LAYOUTS 3u

// the buttons of a toolbar and of a transport at most, the keys of a computer that play notes, and the bytes of a name
#define STUDIO_BUTTONS 24u
#define STUDIO_PLAYS 32u
#define STUDIO_NAME 64u
#define STUDIO_KEYS 128u
#define STUDIO_NONE 0xffffffffu

// A button: the command that it runs, and its icon
typedef struct
{
    char command[STUDIO_NAME];
    char icon[STUDIO_NAME];
} StudioButton;

// The places of a layout:
//
// - `row` is 1 for a toolbar over the whole width, and 0 for one above the tracks alone.
// - `foot` is 1 for a transport along the foot of the window, and 0 for one above the mixer.
// - `master` is 1 for the master at the right of the mixer, and 0 for the left.
// - `zooms` is 1 for a wheel that zooms in time, and 0 for one that scrolls the tracks.
// - `tall` is the height of a track, and `wide` is the width of the list of the tracks, both in pixels of the page.
// - `most` is the top of a fader in 1/100 dB.
// - `blocks` is 1 where the keyboard on the screen keeps each other command from its keys.
// - `octave` is the octave of the key 0 below the octave 0, as the programs count them from different ones.
//
// Then the buttons, and the keys of the computer that play, from a C up
typedef struct
{
    int row;
    int foot;
    int master;
    int zooms;
    int tall;
    int wide;
    int most;
    int blocks;
    int octave;
    StudioButton tool[STUDIO_BUTTONS];
    unsigned int tools;
    StudioButton transport[STUDIO_BUTTONS];
    unsigned int transports;
    char plays[STUDIO_PLAYS][STUDIO_NAME];
    unsigned int play_keys;
} StudioLayout;

// A note of a track, from one frame of the song to another one
typedef struct
{
    embed_u64 from;
    embed_u64 to;
    embed_u32 key;
} StudioNote;

// The frames of a recording that one loudness stands for
#define STUDIO_LOUD_FRAMES 256u

// A track of the view: its channel in the mix, and its notes with the lowest and the highest key. An audio track has
// its loudness in place of them, as the top 8 bits of its largest sample. `edited` is 1 where its MIDI file on the disk
// is an older version
typedef struct
{
    embed_u32 channel;
    embed_u32 kind;
    StudioNote *notes;
    embed_u32 count;
    embed_u32 low;
    embed_u32 high;
    embed_u8 *loud;
    embed_u32 louds;
    embed_u64 from;
    embed_u64 to;
    int edited;
} StudioTrack;

// the parts of a quarter note for a view
#define STUDIO_QUARTER TEMPO_QUARTER

// What a place of the window does at a press
#define SPOT_COMMAND 0u
#define SPOT_TRACK 1u
#define SPOT_MUTE 2u
#define SPOT_SOLO 3u
#define SPOT_FADER 4u
#define SPOT_PAN 5u
#define SPOT_RULER 6u
#define SPOT_EVENTS 7u
#define SPOT_SPLIT 8u
#define SPOT_KEY 9u
#define SPOT_STEPS 10u
#define STUDIO_SPOTS 2048u

// A place: its rectangle, what it does, and the channel, the key or the button that it is for
typedef struct
{
    Rect rect;
    unsigned int kind;
    unsigned int at;
    const char *command;
} StudioSpot;

// the places of one window, from its last draw
typedef struct
{
    StudioSpot spot[STUDIO_SPOTS];
    unsigned int count;
} StudioSpots;

// The places of the parts in the window, from the last draw
typedef struct
{
    Rect toolbar;
    Rect heads;
    Rect ruler;
    Rect events;
    Rect mixer;
    Rect transport;
} StudioPlaces;

// The keyboard, which floats in a window of its own: whether it shows, the first octave, and
// the velocity of its notes. Then the count of the ways by which each key is down, the key under the pointer, and the
// count of the notes struck. `sounding` is the count of the keys that are down. `holds` is 1 while the pointer is down
// on it, and `spots` are its places
typedef struct
{
    int shown;
    int octave;
    embed_u32 velocity;
    embed_u8 down[STUDIO_KEYS];
    embed_u32 pointed;
    embed_u32 struck;
    embed_u32 sounding;
    int holds;
    StudioSpots spots;
} StudioPiano;

// The step sequencer, in the place of the mixer where it shows:
//   - `size` is the steps of a quarter note, and `bar` the first bar on show, from 0.
//   - `length` is the length of a new note and `swing` that of the swing, both in percent.
//   - `top` is the highest key on show, `rows` the count of the keys and `columns` that of the steps. `fits` is 1 where
//     the next draw puts the keys of the track in the middle.
//   - `notes` are those of the file of the track, in ticks, and `known` is 1 while they are those of `channel`.
//   - `column` is the step that plays, and `cells` the place of the steps in the last draw. `names` is the width of
//     the names at their left.
//
// `struck` is the key that sounds under the pointer, or STUDIO_NONE. Then the drag: its key, its step, and the velocity
// now and at its start. `paints` is 1 for one that puts notes, and `drags` is 1 once it changed the velocity
typedef struct
{
    int shown;
    embed_u32 size;
    embed_u32 bar;
    embed_u32 length;
    embed_u32 swing;
    int top;
    int rows;
    int fits;
    embed_u32 columns;
    MidiNote *notes;
    embed_u32 count;
    embed_u32 channel;
    int known;
    embed_u32 column;
    Rect cells;
    int names;
    embed_u32 struck;
    embed_u32 held_key;
    embed_u32 held_column;
    embed_u32 level;
    embed_u32 level_from;
    int paints;
    int drags;
} StudioSteps;

// A version of a MIDI file, `length` bytes from the byte `at` of the shadow. `known` is 1 where it is there
typedef struct
{
    unsigned long long at;
    embed_u32 length;
    int known;
} StudioVersion;

// A change of the MIDI file that `channel` plays, with the file before it and after it. An Undo writes the second one,
// as the song has it up to then. The history has the changes in their order, and the first `done` of them are in the
// songs now. The versions are in `shadow`, and thus a long history takes no room of the pool.
//
// A tempo or a time signature changes each file of the project. `marks` is 1 for such a change, and its Undo
// leaves the choice of the track as it is. `joins` is 1 where it goes back with the one before. The history has room
// for a change of the file of each channel
#define STUDIO_PASTS MIX_CHANNELS
typedef struct
{
    embed_u32 channel;
    int marks;
    int joins;
    StudioVersion before;
    StudioVersion after;
} StudioPast;
typedef struct
{
    StudioPast past[STUDIO_PASTS];
    unsigned int count;
    unsigned int done;
    FilePaged shadow;
} StudioHistory;

// the two locators
#define STUDIO_LEFT 0u
#define STUDIO_RIGHT 1u
#define STUDIO_LOCATORS 2u

// The studio: its session, the path of the project, and the view of its tracks.
//
// `zoom` is the frames of the song in a pixel, and `from` the frame at the left of the events. `down` is the pixels of
// the tracks above the first one on show. `follows` is 1 for a view that follows the song. `fits` is 1 where the next
// draw shows the whole song. `channel` is the channel chosen, and `strips` the first strip of the mixer on show.
//
// `counts` is 1 where the metronome counts two bars before a record that starts the song.
//
// `recording` is 1 while the keys go into a take for the track of `record_channel`. `locator` has the frames of the
// left and of the right locator. `punches` is 1 for each of the two where a record goes in or out. It
// counts while the right one is after the left one. `cycles` is 1 where the song goes around between the two.
//
// `warned` is 1 after a close that changes with no file stopped. The next close goes on.
//
// Then the drag of the pointer: the kind of the spot, its channel, where it began, and its place in the song. `cursor`
// is the pixel of the line of the song in the last draw. `state` is the answer of the command of that name, until the
// door has it
typedef struct
{
    MusicSession session;
    char path[PATH_MAX_LEN];
    StudioLayout layout;
    unsigned int which;
    unsigned int wanted;
    StudioTrack track[MIX_CHANNELS];
    unsigned int tracks;
    embed_u64 end;
    embed_u64 zoom;
    embed_u64 from;
    int down;
    int tall;
    int follows;
    int fits;
    embed_u32 channel;
    unsigned int strips;
    int mixer_shown;
    int mixer_tall;
    int transport_shown;
    StudioPiano piano;
    StudioSteps steps;
    StudioHistory history;
    int warned;
    int recording;
    int counts;
    embed_u32 record_channel;
    embed_u64 locator[STUDIO_LOCATORS];
    int punches[STUDIO_LOCATORS];
    int cycles;
    unsigned int held;
    unsigned int held_at;
    int held_x;
    int held_y;
    int held_from;
    Rect held_rect;
    embed_u64 held_place;
    int cursor;
    embed_u32 tenths;
    StudioPlaces places;
    StudioSpots spots;
    char state[LABEL_MAX_LEN];
} Studio;

Studio *studio(void);

// The layout `which` read: its places into `layout_out`, and its menus and keys as the catalog of the window. 1, or 0
// with the reason on the status bar (studio_layout.c)
int studio_layout_read(unsigned int which, StudioLayout *layout_out);
// the message with the name of the layout `which`
const char *studio_layout_name(unsigned int which);

// the tracks and the notes of the project that the session read, for the view (studio_tracks.c). The answer
// is 0 where the pool has no room
int studio_tracks_read(Studio *at);
void studio_tracks_ended(Studio *at);
// The notes of each track with the MIDI file of `channel`, read again after a change of it. Then `edited` of these
// tracks set to `edited`
int studio_notes_read(Studio *at, embed_u32 channel);
void studio_notes_marked(Studio *at, embed_u32 channel, int edited);
// the quarter notes up to `frame` in 1/STUDIO_QUARTER, and the way back
embed_u64 studio_quarters(const Studio *at, embed_u64 frame);
embed_u64 studio_frame(const Studio *at, embed_u64 quarters);
// the place of `quarters` in the bars, the quarter notes before the bar `bar` from 0 on, and the time signature there
MusicPlace studio_place(const Studio *at, embed_u64 quarters);
embed_u64 studio_bar(const Studio *at, embed_u64 bar);
const MusicMeter *studio_meter(const Studio *at, embed_u64 quarters);
// the track of the view with the channel `channel`, or STUDIO_NONE
unsigned int studio_track_of(const Studio *at, embed_u32 channel);

// A level of the mixer as 1/100 dB, and the way back
int studio_level_read(embed_i32 level);
embed_i32 studio_level(int hundredths);

// The command `name` with its words: 1 where it ran, 0 for a refusal, or REACH_NONE for no such command
// (studio_command.c)
int studio_command_ran(const char *name, const char *const *words, unsigned int count, int asking);
// whether the command `name` has no use now, and whether the state that it changes is on
int studio_command_off(const char *name);
int studio_command_lit(const char *name);
// the message of the answer `answer` of a render or of the session, a RENDER_* or a PROJECT_*. Empty for a run with
// no refusal
const char *studio_refusal(embed_u32 answer);
// the answer of a PROJECT_*, 1 for PROJECT_READ, or 0 with its message on the status bar
int studio_answered(embed_u32 answer);
// 1 where the studio can close its project. Changes that no file has stop the first try
int studio_leaves(void);
// each project path of the command line, before the window opens
int studio_opened(const char *path);
// the file of the picker of the system opened, where a person chose one
void studio_picked(void);
// the keys of the instrument chosen go where the keyboard shows
void studio_keys_given(Studio *at);
// the zoom `zoom` around the pixel `x` of the events
void studio_zoomed(Studio *at, embed_u64 zoom, int x);

// The parts drawn in the rectangle of the work, and their spots put (studio_view.c)
void studio_drawn(const WorkCfg *args);
// the place among the spots of the one at x, y, or WORK_NOTHING
unsigned int studio_spot_index(int x, int y);
// the whole song in the width of the events
void studio_fitted(Studio *at);
// the last spot put at the place, or EMBED_NULL
const StudioSpot *studio_spot_at(const StudioSpots *spots, int x, int y);
void studio_spot_put(StudioSpots *spots, Rect rect, unsigned int kind, unsigned int which, const char *command);
// the 1/100 dB of a fader `rect` at the height `y`
int studio_fader_read(const Studio *at, Rect rect, int y);

// a button with its icon and its place, and the color of the track `track` of the view
void studio_button_drawn(Studio *at, Rect rect, const StudioButton *button);
Color studio_track_color(unsigned int track);

// The changes of the MIDI files (studio_song.c). The first gives the file of `channel` a new version and puts the old
// one into the history. `joins` is 1 for a change that goes back with the one before. The second is Undo, or Redo with
// `back` 0. The others write each changed file, say whether there is one, and give the history back
int studio_song_changed(Studio *at, embed_u32 channel, const void *bytes, embed_u32 length, int joins);
// The tempo or the time signature `mark` at the bar `bar` from 0 on, in each MIDI file of the project, as one change.
// The call gives the time of `mark`, and its other parts are those of midi_mark_put
int studio_mark_put(Studio *at, embed_u64 bar, const MidiEvent *mark);
int studio_song_stepped(Studio *at, int back);
int studio_songs_saved(Studio *at);
int studio_unsaved(const Studio *at);
void studio_history_ended(Studio *at);
// the shadows of the history and of the keys, with their names (file_paging.h). The studio goes on with no shadow, and
// then refuses a change and a record
void studio_shadows_begun(Studio *at);

// The record of keys (studio_record.c), on or off. At its end the notes go into the song of the track. The second one
// looks for a take that the session ended
int studio_recorded(Studio *at);
// the cycle of the session, as the locators and the switch have it. Each change of them comes before this call
int studio_cycled(Studio *at);
// the keys that came with no record (session_remembered) into the song of the selected track
int studio_remembered(Studio *at);
int studio_record_watched(Studio *at);

// the settings of the metronome, which each window keeps for the next one
#define STUDIO_CLICKS_KEY "music-metronome"
#define STUDIO_COUNTS_KEY "music-count-in"

// the name of the key `key` with its octave, as the layout counts them, into `out` of STUDIO_NAME bytes
// (studio_steps.c)
void studio_key_named(const Studio *at, embed_u32 key, char *out);

// The step sequencer with its draw, its pointer and its wheel (studio_steps.c).
//
// studio_steps_played takes the place of the
// song, and it is 1 where another step plays now
void studio_steps_drawn(Studio *at, Rect room);
void studio_steps_pressed(Studio *at, const WorkCfg *input);
void studio_steps_moved(Studio *at, const WorkCfg *input);
void studio_steps_released(Studio *at);
void studio_steps_wheeled(Studio *at, const WorkCfg *input);
int studio_steps_played(Studio *at);
void studio_steps_ended(Studio *at);
// The note of `key` at the step `column` of the song, from 0. An empty step gets a note, and a note goes away where
// `velocity` is 0. Where it is not, it is the velocity of the note
int studio_step_turned(Studio *at, embed_u32 key, embed_u32 column, embed_u32 velocity, int joins);
// The place of that step in the last draw, 0 where it does not show. STUDIO_NONE for the step gives the name of the key
int studio_step_rect(const Studio *at, embed_u32 key, embed_u32 column, Rect *rect_out);

// The keyboard shown or not, as `piano.shown` says. Then each key up that the keys of the computer hold, and with
// `pointed` 1 the one that the pointer holds too (studio_piano.c)
void studio_piano_shown(Studio *at);
void studio_keys_up(Studio *at, int pointed);
// The key `key` down or up, from the pointer or from a key of the computer
void studio_struck(Studio *at, embed_u32 key, int down);
// the note of the key of the computer `name`, or STUDIO_NONE
embed_u32 studio_piano_key(const Studio *at, const char *name);

// The window of the keyboard, which the events of the window of the studio open, draw and close (studio_piano.c).
//
// The first is a frame owed and the second the frame. The third closes it, and answers with 0 inside an event of it.
// The next gives the pointer over it with its system, or EMBED_NULL. Then an input of the door, 1 where the keyboard
// took it. Last, the top left corner from that of the studio: 1, or 0 with no window
void studio_piano_owed(void);
void studio_piano_framed(void);
int studio_piano_ended(void);
Pointer *studio_piano_pointed(const System **system_out);
int studio_piano_driven(const Input *input);
int studio_piano_place(int *x_out, int *y_out);

// ---- the window ----

// the border of a window that has the focus, on a system where the program draws it, as that of reddo
#define STUDIO_BORDER_ACTIVE FORMATS_RGB(0x6bu, 0x69u, 0xd6u)

// the tools of the strip: a button for each layout, and then one for each part (studio_work.c)
#define STUDIO_TOOLS 7u
extern const Tool g_studio_tools[STUDIO_TOOLS];

// The window by the parts of the window library. First the system window with its raster and its frame, and the chrome.
// Then the view that is open in the work, and the pointer with the picture of it that the surface has.
//
// `owed` is 1 where the window owes a frame, and `closes` is 1 where its next frame closes it. `clicks` counts the
// presses in a row. `step_due_ms` is the time of the next step of the song, or 0. `said` is the line of the status bar,
// and `said_failed` is 1 for a refusal. `ended` stops the wakes of other threads
typedef struct
{
    unsigned int monitor_width;
    unsigned int monitor_height;
    System *system;
    Raster *raster;
    WindowFrame frame;
    PaletteOwn palette_own;
    const Palette *palette;
    WindowChrome chrome;
    SidePanes panes;
    WindowMenubar menubar;
    Work work;
    ReddoKept kept;
    Pointer pointer;
    const Pointer *pointer_sent;
    unsigned int shape_sent;
    unsigned int bakes_sent;
    int scale_sent;
    int shown_sent;
    int owed;
    int closes;
    unsigned int clicks;
    unsigned int clicked_button;
    int clicked_x;
    int clicked_y;
    unsigned long long click_deadline_ms;
    unsigned long long step_due_ms;
    char said[ERR_MSG_MAX_LEN];
    int said_failed;
    int door;
    embed_atomic_word ended;
} StudioWindow;

// The window of the program. Its `system` is EMBED_NULL while none is open (studio_window.c)
StudioWindow *studio_window(void);
// the window open until it closes: 1, or 0 with the reason on the errors
int studio_window_ran(void);
// the window closed after the frame
void studio_window_closed(void);
// The parts laid out again after a change of the catalog. `row` is 1 for a toolbar under the titles
void studio_remade(int row);
// a wake of the window, from a thread of the studio too
void studio_woken(void);
// an input as the system gives it, and the picture of the pointer sent
void studio_input(const Input *input);
void studio_pointer_sent(void);
// the message `id` on the status bar, with `text` after it or EMBED_NULL. `failed` is 1 for a refusal
void studio_said(const char *id, const char *text, int failed);
// the number `number` with its sign on `line` (studio_draw.c)
void studio_number_put(VerbaLinea *line, embed_i64 number);
// whether `word` turns a switch on, 1, or off, 0. It is 1 or 0, or the word for on or off in the language of the
// program. The answer is -1 for another word (studio_draw.c)
int studio_switch_word(const char *word);

// The studio as a view in the work of the library (studio_work.c). The first two are the start of the studio before
// the window opens, 0 with no layout, and its end.
//
// Then comes the table of the view. studio_stepped takes the song and its macro on to `now_ms`. Its answer is the time
// of the next step, or 0. Then the shape of the pointer at x, y. Last, a key of the computer that goes down or up,
// and INPUT_BLUR
int studio_view_begun(void);
void studio_view_ended(void);
const WorkTable *studio_work_table(void);
unsigned long long studio_stepped(unsigned long long now_ms);
unsigned int studio_shape(int x, int y);
void studio_key_held(const Input *input);

// The menu bar (studio_menus.c). The first three are its start, its titles after a layout of the bar, and each menu
// closed. Then the frame, the rectangles of the titles and of the open menus with their count, and whether the pointer
// is on one of them.
//
// Then the inputs, 1 where the menus take one. With no menu open, a key runs the command that has it
void studio_menus_begun(void);
void studio_menus_laid(void);
void studio_menus_shut(void);
void studio_menus_ticked(void);
unsigned int studio_menus_clients(Rect *rects_out);
int studio_menus_holds(const Input *input);
int studio_menus_pressed(const Input *input);
int studio_menus_wheeled(const Input *input);
int studio_menus_keyed(const char *name);
void studio_menus_moved(const Input *input);

// `pixels` of the page at the scale of the window, whether a place is in `rect`, and the part that two rectangles
// share. Its sides are 0 or less where they share none (studio_draw.c)
int studio_paged(int pixels);
int studio_holds(Rect rect, int x, int y);
Rect studio_met(Rect one, Rect other);
// the draws of the parts, each inside `clip`. The size of a text is in pixels of the page
void studio_box(Rect rect, Rect clip, Color color);
void studio_round(Rect rect, int radius, Color color);
void studio_text(Rect line, unsigned int size, const char *text, Color color, Rect clip);
int studio_text_wide(unsigned int size, const char *text);
void studio_icon(Rect rect, const char *icon, Color color, Rect clip);

// The session as a macro, whose lines go into the shadow at `path` (studio_macro.c). It starts at the last open or save
// of the project, which `studio_session_noted` tells of
void studio_session_begun(const char *path);
void studio_session_noted(Studio *at, int saved);
void studio_session_ended(void);
// The command of a person that began at the time `ms`. Then what the pointer did, as a command with numbers. The level,
// the pan and a switch of a channel have calls of their own, and so has the place where the song goes on
void studio_command_noted(Studio *at, embed_u32 ms, const char *command, const char *const *words, unsigned int count);
void studio_noted(Studio *at, const char *command, const embed_i64 *numbers, unsigned int count);
void studio_level_noted(Studio *at, embed_u32 channel);
void studio_pan_noted(Studio *at, embed_u32 channel);
void studio_switch_noted(Studio *at, const char *command, embed_u32 channel, int on);
void studio_place_noted(Studio *at);
// the session up to now into the file at `path`
int studio_session_saved(Studio *at, const char *path);
// A play of the session up to now, or of the macro at `path`. studio_macro_stepped runs the lines that are due. Its
// answer is the time of the next one, or 0
int studio_session_played(Studio *at);
int studio_macro_played(const char *path);
unsigned long long studio_macro_stepped(Studio *at, unsigned long long now_ms);
int studio_macro_plays(void);
void studio_macro_ended(void);
// The whole number of `word` into `out`, up to `most`. The answer is 0 for another word
int studio_whole_read(const char *word, embed_u64 most, embed_u64 *out);

#endif
