# The player

`reddo_player` plays a `.game` or a pack in a window of its own, with no editor.

```sh
reddo_player demo.game
reddo_player demo.pack
reddo_player demo.game --record fight.replay
reddo_player demo.game --replay fight.replay
reddo_player demo.game --replay fight.replay --speed 10
```

| Option | What it does |
|---|---|
| `--record <file>` | writes each input of the play, and a digest of the world for each step |
| `--replay <file>` | plays the inputs of the file, and stops at the first step whose digest differs |
| `--speed <steps>` | the steps of a second, from 1 to 240. A slow replay shows a fast move step by step |
| `--gpu` | gives each frame to the graphics device, which reads it from the memory of the player. With no `--gpu` the processor shows the frames, and a computer with no graphics device plays the game too |
| `--profile <file>` | writes the time of each part of each frame, as [a table](#the-times-of-the-frames) |
| `--door` | lets another program on your computer press the keys of the game, as [the commands of a game](#the-commands-of-a-game) say |

A replay is a line as wide as the window. Drag across the window to go to any step, back or forward. The left and right
arrows go one step, and Space stops the play or lets it go on. A bar at the foot then shows the step, and the window stays
open at the end.

The player reads the game again each time that you save it. A file that does not read gives its line and its reason.

## The times of the frames

`--profile times.tsv` writes a table as the game ends. Each line is one frame, and a tab is between two numbers:

| Column | What it is |
|---|---|
| `at` | the start of the frame, from the first frame |
| `steps` | the steps of the world in the frame |
| `width`, `height` | the box of the window that changed, in pixels |
| `physics` | the steps of the world |
| `gather` | the poses of the skeletons, and the list of what shows |
| `texts` | the layout of the texts |
| `compose` | the tiles that changed, drawn again |
| `picture` | the view at the size of the window, with the look of the screen |
| `framed` | the copy into the window, with the texts over it |
| `present` | the system shows the window |
| `total` | the whole frame |
| `tiles`, `commands` | the tiles drawn again, and the things that show |

Each time is in nanoseconds. A frame of 60 in a second has 16666667 of them.

## The commands of a game

With `--door`, the game takes commands from another program. `examples/door/reddo_door.py` sends them, as it does to
[a window of reddo](../window/door.md):

| Command | What it does |
|---|---|
| `player-key down <key>` | presses a key, such as `Left`, `A` or `Enter` |
| `player-key up <key>` | releases it |
| `player-state` | gives four numbers: the steps of the world, the width and the height of the window in pixels, and 1 where the files do not read |
| `player-close` | closes the game |

## Give a game to a person

`reddo package demo.game demo.exe` makes one program of the player, the game and each file that the game plays with. A
person starts it and needs no other file ([One file for a game](package.md)).

The game reads its files from the pack in the program. A save of your `.game` does not change that program, and you make
it again after an edit.

[Licensing](../licensing.md) says what a game owes. A game for consumers can keep its own code closed.
