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

A replay is a line as wide as the window. Drag across the window to go to any step, back or forward. The left and right
arrows go one step, and Space stops the play or lets it go on. A bar at the foot then shows the step, and the window stays
open at the end.

The player reads the game again each time that you save it. A file that does not read gives its line and its reason.

## Give a game to a person

`reddo package demo.game demo.exe` makes one program of the player, the game and each file that the game plays with. A
person starts it and needs no other file ([One file for a game](package.md)).

The game reads its files from the pack in the program. A save of your `.game` does not change that program, and you make
it again after an edit.

[Licensing](../licensing.md) says what a game owes. A game for consumers can keep its own code closed.
