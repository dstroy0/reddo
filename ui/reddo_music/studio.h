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
#include "../../includes/reddo/music/session.h"
#include "../../includes/reddo/window/shell.h"
#include "program/command_line/commands.h"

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
// its loudness in place of them, as the top 8 bits of its largest sample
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
} StudioTrack;

// A tempo from a frame on: the quarter notes before that frame in 1/STUDIO_QUARTER, and the microseconds of one
#define STUDIO_QUARTER 960u
#define STUDIO_TEMPOS 1024u
typedef struct
{
    embed_u64 frame;
    embed_u64 quarters;
    embed_u32 micros;
} StudioTempo;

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

// The studio: its session, the path of the project, and the view of its tracks.
//
// `zoom` is the frames of the song in a pixel, and `from` the frame at the left of the events. `down` is the pixels of
// the tracks above the first one on show. `follows` is 1 for a view that follows the song. `fits` is 1 where the next
// draw shows the whole song. `channel` is the channel chosen, and `strips` the first strip of the mixer on show.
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
    StudioTempo tempo[STUDIO_TEMPOS];
    unsigned int tempos;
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

// the tracks, the notes and the tempos of the project that the session read, for the view (studio_tracks.c). The answer
// is 0 where the pool has no room
int studio_tracks_read(Studio *at);
void studio_tracks_ended(Studio *at);
// the quarter notes up to `frame` in 1/STUDIO_QUARTER, and the way back
embed_u64 studio_quarters(const Studio *at, embed_u64 frame);
embed_u64 studio_frame(const Studio *at, embed_u64 quarters);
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
// each project path of the command line, before the window opens
int studio_opened(const char *path);
// the file of the picker of the system opened, where a person chose one
void studio_picked(void);
// the keys of the instrument chosen go where the keyboard shows
void studio_keys_given(Studio *at);
// the zoom `zoom` around the pixel `x` of the events
void studio_zoomed(Studio *at, embed_u64 zoom, int x);

// The parts drawn, and their spots put (studio_view.c)
void studio_drawn(ReddoShell *shell);
// the whole song in the width of the events
void studio_fitted(Studio *at);
// the last spot put at the place, or EMBED_NULL
const StudioSpot *studio_spot_at(const StudioSpots *spots, int x, int y);
void studio_spot_put(StudioSpots *spots, Rect rect, unsigned int kind, unsigned int which, const char *command);
// the 1/100 dB of a fader `rect` at the height `y`
int studio_fader_read(const Studio *at, Rect rect, int y);

// The keyboard shown or not, as `piano.shown` says. Then each key up that the keys of the computer hold, and with
// `pointed` 1 the one that the pointer holds too (studio_piano.c)
void studio_piano_shown(Studio *at);
void studio_keys_up(Studio *at, int pointed);
// The key `key` down or up, from the pointer or from a key of the computer
void studio_struck(Studio *at, embed_u32 key, int down);
// the note of the key of the computer `name`, or STUDIO_NONE
embed_u32 studio_piano_key(const Studio *at, const char *name);

// The window of the studio open until it closes (studio_window.c). 1, or 0 with the reason on the errors
int studio_window_ran(void);

#endif
