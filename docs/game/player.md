# The player

`reddo_player` plays a `.game` in a window of its own, with no editor.

```sh
reddo_player demo.game
reddo_player demo.game --record fight.replay
reddo_player demo.game --replay fight.replay
reddo_player demo.game --replay fight.replay --speed 10
```

| Option | What it does |
|---|---|
| `--record <file>` | writes each input of the play, and a digest of the world for each step |
| `--replay <file>` | plays the inputs of the file, and stops at the first step whose digest differs |
| `--speed <steps>` | the steps of a second, from 1 to 240. A slow replay shows a fast move step by step |

The player reads the game again each time that you save it. A file that does not read gives its line and its reason.

## Give a game to a person

Put these files into one folder, with the same folders inside it:

- `reddo_player`
- the `.game` file
- each file that the game names: skeletons or atlases, their images, the maps, the sounds and the font.

`reddo bake game.game out` writes the atlas of each skeleton. A game can name the `.atlas` in place of the `.skeleton`, and
it then starts sooner. The skeleton draws at the scale of the window, and an atlas draws its pixels as they are.

[Licensing](../licensing.md) says what a game owes. A game for consumers can keep its own code closed.
