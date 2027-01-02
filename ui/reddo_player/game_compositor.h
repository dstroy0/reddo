// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_compositor.h: the game compositor, the program that runs a .game in a window of its own. The play makes the
// game ready once. Then the world runs on the thread of the window. The pacer of window/pace.h waits for each refresh
// of the display and wakes the window. Each wake steps the world on the fixed step of the game and draws the scene. It
// composes the scene into the raster of the view, copies that raster into the frame, and presents the frame.
//
// The raster of the view is the view of the game times the largest whole scale that the window holds. Its sprites and
// tiles draw at the pixels of that scale. A crop of the game that is open, or its upscale, shows the picture that the
// runner makes from that raster. In each other game the dirty tiles draw straight into the frame.
//
// A record puts the inputs and the digest of each step into a replay file as the game ends. A play again takes the
// inputs from a replay file in place of the window. It stops at the first step whose digest differs.
//
// A watch of the folder of the game sets a word at each save under that folder. The next wake makes the play again
// from the files and begins the world again in the same window, as a new run. A record begins again with it. A refusal
// of the files says its line, and the window keeps its last frame until the next save. A play again takes no watch, as
// its run must take the files that it began with.
//
// The sounds of each step go to a mixer. The device of the system plays the mixer on a thread of its own
// (main.c, game_frame.c)
#ifndef REDDO2D_GAME_COMPOSITOR_H
#define REDDO2D_GAME_COMPOSITOR_H
#include "../../includes/reddo/reddo2d/replay.h"
#include "../../includes/reddo/reddo2d/runner.h"
#include "window/system.h"

// what the game does with a replay file: nothing, a record, or a play again
#define GAME_REPLAY_NONE 0u
#define GAME_REPLAY_RECORD 1u
#define GAME_REPLAY_PLAY 2u

// the color of the bands round the scaled view
#define GAME_CLEAR REDDO2D_RUNNER_CLEAR

// The times of one frame, from the wake of the window. They hold the start of the wake on the clock of the platform,
// its steps, and the box of the window that it changed. Then come the times of the runner, of the copy into the frame
// with the texts, of the present, and of the whole wake
typedef struct
{
    unsigned long long at;
    unsigned long long steps;
    Rect part;
    Reddo2dProfile runner;
    unsigned long long framed;
    unsigned long long presented;
    unsigned long long total;
} GameTimes;

// A game in its window. It holds the path of its .game, the runner of the game, and the replay with what the game does
// with it. Then it holds the frame with the most pixels that its pages hold, and the size of the client of the window.
// The largest monitor and the steps of each second that `--speed` gives come next, 0 for the speed of the game. Then it
// holds the window, and the end of the game with the step whose digest differs.
//
// The frame lies in the pages `frame_span` of the system. Where `--gpu` sets `gpu`, the device of the graphics reads it
// there with no copy. Else the processor gives the frame to the system, and the game needs no such device. A row of the
// frame can be a whole count of 64 pixels, and thus wider than the client.
//
// The watch sets `changed` at a save, and `refused` is 1 while the files of the game refuse. `whole` is 1 where the
// next wake draws the whole frame: at the start of a run, and after the window changes its size. `marked` is 1 after
// the window has its icons.
//
// A reader can take hold of a play again. `held` is 1 from then on, and the window then stays at its last step.
// `paused` is 1 while the steps wait, and `dragged` while the button is down. `sought` is the step that a paused play
// goes to.
//
// `packed` is 1 for a game from a pack, whose files do not change. `door` is 1 where `--door` asks for the door, and
// `leaves` is 1 after a command of the door closes the game. `running` is 1 from the start of the loop of the window to
// the work after it, and `watched` is 1 where a watch of the folder runs.
//
// `times_path` is the file that `--profile` names, empty for none. `times` has the records of the frames and their
// count, and `timed` is the record of the wake that runs, EMBED_NULL for none
typedef struct
{
    const char *game_file;
    Reddo2dRunner runner;
    Reddo2dReplay replay;
    unsigned int replay_mode;
    char replay_path[REDDO2D_MAP_PATH_BYTES];
    Raster frame;
    unsigned long long frame_pixels;
    void *frame_span;
    unsigned long long frame_bytes;
    unsigned int gpu;
    unsigned int client_width;
    unsigned int client_height;
    unsigned int monitor_width;
    unsigned int monitor_height;
    unsigned int speed;
    System *system;
    unsigned int ended;
    unsigned int differs;
    unsigned long long differs_step;
    embed_atomic_u32 changed;
    unsigned int refused;
    unsigned int whole;
    unsigned int marked;
    unsigned int packed;
    unsigned int door;
    unsigned int leaves;
    unsigned int running;
    unsigned int watched;
    unsigned int held;
    unsigned int paused;
    unsigned int dragged;
    unsigned long long sought;
    char times_path[REDDO2D_MAP_PATH_BYTES];
    GameTimes *times;
    unsigned int times_count;
    GameTimes *timed;
} GameCompositor;

// the events of the window of `game`, which game_frame.c answers
const SystemEvents *game_events(void);

// The icons of reddo given to the system for the window of `game`, after its first frame (main.c). The system copies
// both, and the window goes on without them where the pool has no cell. The taskbar of Windows takes no icon from a
// window that is not in sight yet
void game_icon_given(const GameCompositor *game);
// the input `input` given to the world of `game`, as a key or a pad (game_frame.c)
void game_input_applied(void *context, const Input *input);
// The cells of the play of `game` given back, then the play made again from its files and the world begun again, as
// a new run. The call says a refusal, and the refusal sets `refused` (main.c)
void game_restarted(GameCompositor *game);
// The size of the window of `game` for the scale and the fit of its view, into `width` and `height`. It is the frame,
// no larger than the largest monitor. Before the window has a size it is 0 by 0, as the window then opens as a window
// box (main.c)
void game_window(const GameCompositor *game, unsigned int *width, unsigned int *height);
// The view of `game`, its compositor, the drawn set of its play and its texts made again. They take the whole scale
// `scale` and the size of the window. The world goes on. The call says a refusal, and the refusal sets `refused`
// (main.c)
void game_rescaled(GameCompositor *game, unsigned int scale);
// The door of the window of `game` opened. The answer is 1, or 0 with why given (game_door.c)
int game_door_opened(GameCompositor *game, VerbaLinea *why);
// The commands that wait at the door run, on the thread of the window. With no door, nothing waits
void game_door_taken(void);
// the door closed, where it opened
void game_door_closed(void);
// The cell of the times of the frames of `game` taken, where `--profile` names a file. The answer is 1, or 0 where the
// pool has no cell (game_times.c)
int game_times_begun(GameCompositor *game);
// The record of the next frame of `game`, which its runner fills too, or EMBED_NULL where the game keeps no times
GameTimes *game_times_next(GameCompositor *game);
// The times of `game` written to their file, and their cell given back. The answer is 1, or 0 where the file does not
// write
int game_times_written(GameCompositor *game);

#endif
